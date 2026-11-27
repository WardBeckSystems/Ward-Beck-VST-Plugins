#include "../core/SharedGraphicsCore.hpp"
#include "../core/ModuleGuiLayouts.hpp"
#include "../core/CircuitDiagramDefinitions.hpp"
#include "../core/SharedPluginFrame.hpp"
#include "../core/EmbeddedWebServer.hpp"
#include "../clap_wrapper/ClapModuleRegistry.hpp"
#include "../M466_Compressor_Limiter/PluginProcessor.hpp"
#include "../M468_De_Esser/PluginProcessor.hpp"
#include "../XTM32_Matrix_Meter/PluginProcessor.hpp"
#include "../XTM64_Matrix_Meter/PluginProcessor.hpp"
#include "../M405D_Extended_Range_Meter/PluginProcessor.hpp"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include <alsa/asoundlib.h>

#ifdef None
#undef None
#endif
#ifdef Success
#undef Success
#endif
#ifdef Status
#undef Status
#endif
#ifdef Always
#undef Always
#endif

#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <atomic>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstring>
#include <algorithm>

namespace {

struct AudioEngine {
    snd_pcm_t* pcmIn{ nullptr };
    snd_pcm_t* pcmOut{ nullptr };
    unsigned int sampleRate{ 48000 };
    snd_pcm_uframes_t bufferSize{ 256 };
    bool hasCapture{ false };
    bool hasPlayback{ false };
    std::atomic<bool> testGeneratorActive{ false };

    // Interactive Audio Input Settings
    // 0: Live Mic/Line In, 1: 1 kHz Sine Tone, 2: 440 Hz Tuning Sine, 3: 100 Hz Bass Sine, 4: Pink Noise, 5: Mute
    std::atomic<int> inputSource{ 0 };
    std::atomic<float> inputGainDb{ 0.0f };
    std::atomic<float> inputGainLinear{ 1.0f };
    // 0: Stereo L/R, 1: Mono Sum (L+R)/2, 2: Left Only, 3: Right Only, 4: Phase Invert Right
    std::atomic<int> channelRouting{ 0 };
    std::atomic<int> bufferOption{ 2 }; // 0: 64, 1: 128, 2: 256, 3: 512

    double genPhase{ 0.0 };
    // Pink noise filter state
    float pnB0{ 0.0f }, pnB1{ 0.0f }, pnB2{ 0.0f }, pnB3{ 0.0f }, pnB4{ 0.0f }, pnB5{ 0.0f }, pnB6{ 0.0f };
    uint32_t pnSeed{ 22222 };

    std::atomic<bool> isRunning{ false };
    std::thread audioThread;

    // Output Meters
    std::atomic<float> peakMeterL{ 0.0f };
    std::atomic<float> peakMeterR{ 0.0f };

    // Live Input Meters
    std::atomic<float> inPeakMeterL{ 0.0f };
    std::atomic<float> inPeakMeterR{ 0.0f };
    std::atomic<float> inRmsMeterL{ 0.0f };
    std::atomic<float> inRmsMeterR{ 0.0f };
};

} // anonymous namespace

class WbsStandaloneApp {
public:
    WbsStandaloneApp(uint32_t initialModule = 0, const std::string& alsaDevice = "default")
        : currentModuleIndex_(initialModule),
          alsaDeviceName_(alsaDevice)
    {
    }

    ~WbsStandaloneApp() {
        stopAudio();
        cleanupX11();
    }

    bool init() {
        if (!initX11()) {
            std::cerr << "❌ Failed to initialize X11 Window.\n";
            return false;
        }

        const uint32_t count = wbs::clap::getModuleCount();
        plugins_.resize(count);
        for (uint32_t i = 0; i < count; ++i) {
            plugins_[i].reset(wbs::clap::createPluginInstance(i, nullptr));
            if (plugins_[i]) {
                plugins_[i]->init();
                plugins_[i]->activate(48000.0, 64, 512);
            }
        }

        selectPlugin(currentModuleIndex_);
        initAudio();

        // Start Embedded Web Server for Browser Remote and Shared Geometry
        wbs::web::EmbeddedWebServer::getInstance().startIfMaster(8030, 8032);
        return true;
    }

    void run() {
        std::cout << "\n=================================================================\n";
        std::cout << "  Ward-Beck Systems: Standalone DSP Hardware Processor Live      \n";
        std::cout << "=================================================================\n";
        std::cout << "  Active Module: " << guiModel_.title << " [" << guiModel_.modelCode << "]\n";
        std::cout << "  ALSA Audio:    " << (audio_.hasCapture ? "Live Mic In -> DSP -> Playback" : "Internal Test Gen -> DSP -> Playback") << "\n";
        std::cout << "  Controls:      Click & Drag Knobs | Click Buttons to Toggle    \n";
        std::cout << "  Navigation:    Click Top Module Tabs [0-9] or press 0-9 keys   \n";
        std::cout << "  Exit:          Press ESC or close window                       \n";
        std::cout << "=================================================================\n\n";

        XEvent ev;
        while (isAppRunning_) {
            while (display_ && XPending(display_) > 0) {
                XNextEvent(display_, &ev);
                handleXEvent(ev);
            }

            // Animation tick & redraw
            animPulse_ += 0.035f;
            if (animPulse_ > 100.0f) animPulse_ = 0.0f;

            render();
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
    }

private:
    bool initX11() {
        display_ = XOpenDisplay(nullptr);
        if (!display_) return false;

        const int screen = DefaultScreen(display_);
        windowWidth_ = 980;
        windowHeight_ = 740;

        XSetWindowAttributes attrs{};
        attrs.background_pixel = BlackPixel(display_, screen);
        attrs.event_mask = ExposureMask | KeyPressMask | ButtonPressMask |
                           ButtonReleaseMask | PointerMotionMask | StructureNotifyMask;

        window_ = XCreateWindow(
            display_,
            RootWindow(display_, screen),
            100, 100, windowWidth_, windowHeight_, 0,
            DefaultDepth(display_, screen),
            InputOutput,
            DefaultVisual(display_, screen),
            CWBackPixel | CWEventMask,
            &attrs
        );

        // Window Title & Protocols
        char titleStr[128];
        std::snprintf(titleStr, sizeof(titleStr), "Ward-Beck Systems - Standalone Audio Processor");
        XStoreName(display_, window_, titleStr);

        wmDelete_ = XInternAtom(display_, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(display_, window_, &wmDelete_, 1);

        surface_ = cairo_xlib_surface_create(
            display_, window_,
            DefaultVisual(display_, screen),
            windowWidth_, windowHeight_
        );
        cr_ = cairo_create(surface_);
        ensureBackbuffer();

        XMapWindow(display_, window_);
        XFlush(display_);
        return true;
    }

    void cleanupX11() {
        if (backbufferCr_) { cairo_destroy(backbufferCr_); backbufferCr_ = nullptr; }
        if (backbuffer_) { cairo_surface_destroy(backbuffer_); backbuffer_ = nullptr; }
        if (cr_) { cairo_destroy(cr_); cr_ = nullptr; }
        if (surface_) { cairo_surface_destroy(surface_); surface_ = nullptr; }
        if (display_) {
            if (window_) { XDestroyWindow(display_, window_); window_ = 0; }
            XCloseDisplay(display_);
            display_ = nullptr;
        }
    }

    void selectPlugin(uint32_t moduleIndex) {
        std::lock_guard<std::mutex> lock(pluginMutex_);
        if (plugins_.empty()) return;
        currentModuleIndex_ = std::min(moduleIndex, static_cast<uint32_t>(plugins_.size() - 1));
        guiModel_ = wbs::gui::createPluginGuiModel(currentModuleIndex_);
        pluginInstance_ = plugins_[currentModuleIndex_].get();
    }

    void initPlugin(uint32_t moduleIndex) {
        selectPlugin(moduleIndex);
    }

    void initAudio() {
        audio_.pcmIn = nullptr;
        audio_.pcmOut = nullptr;
        audio_.sampleRate = 48000;
        audio_.bufferSize = 256;

        // 1. Open ALSA Playback
        int err = snd_pcm_open(&audio_.pcmOut, alsaDeviceName_.c_str(), SND_PCM_STREAM_PLAYBACK, 0);
        if (err < 0) {
            // Fallback to "default"
            err = snd_pcm_open(&audio_.pcmOut, "default", SND_PCM_STREAM_PLAYBACK, 0);
        }
        if (err >= 0) {
            snd_pcm_set_params(audio_.pcmOut, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                               2, audio_.sampleRate, 1, 50000);
            audio_.hasPlayback = true;
            std::cout << "  ✓ ALSA Playback stream initialized (" << audio_.sampleRate << " Hz, Stereo)\n";
        } else {
            std::cerr << "  ⚠️ ALSA Playback initialization warning: " << snd_strerror(err) << "\n";
        }

        // 2. Open ALSA Capture (Microphone / Line In)
        err = snd_pcm_open(&audio_.pcmIn, alsaDeviceName_.c_str(), SND_PCM_STREAM_CAPTURE, 0);
        if (err < 0) {
            err = snd_pcm_open(&audio_.pcmIn, "default", SND_PCM_STREAM_CAPTURE, 0);
        }
        if (err >= 0) {
            snd_pcm_set_params(audio_.pcmIn, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                               2, audio_.sampleRate, 1, 50000);
            audio_.hasCapture = true;
            audio_.inputSource.store(0); // Live mic
            std::cout << "  ✓ ALSA Capture stream initialized (Live Audio In -> Active)\n";
        } else {
            std::cout << "  ℹ️ Note: Audio capture hardware unavailable. Using Built-in Test Tone Generator.\n";
            audio_.inputSource.store(1); // 1 kHz Sine Tone fallback
        }

        audio_.isRunning = true;
        audio_.audioThread = std::thread(&WbsStandaloneApp::audioProcessLoop, this);
    }

    void stopAudio() {
        audio_.isRunning = false;
        if (audio_.audioThread.joinable()) {
            audio_.audioThread.join();
        }
        if (audio_.pcmIn) { snd_pcm_close(audio_.pcmIn); audio_.pcmIn = nullptr; }
        if (audio_.pcmOut) { snd_pcm_close(audio_.pcmOut); audio_.pcmOut = nullptr; }
    }

    void audioProcessLoop() {
        constexpr size_t kFrames = 256;
        std::vector<int16_t> inBuffer(kFrames * 2, 0);
        std::vector<int16_t> outBuffer(kFrames * 2, 0);
        std::vector<float> left(kFrames, 0.0f);
        std::vector<float> right(kFrames, 0.0f);

        while (audio_.isRunning) {
            const int src = audio_.inputSource.load(std::memory_order_relaxed);
            bool hasLiveAudio = false;

            if (src == 0 && audio_.hasCapture && audio_.pcmIn) {
                snd_pcm_sframes_t r = snd_pcm_readi(audio_.pcmIn, inBuffer.data(), kFrames);
                if (r < 0) {
                    snd_pcm_recover(audio_.pcmIn, static_cast<int>(r), 0);
                } else if (r > 0) {
                    hasLiveAudio = true;
                    for (size_t i = 0; i < static_cast<size_t>(r); ++i) {
                        left[i] = inBuffer[i * 2 + 0] / 32768.0f;
                        right[i] = inBuffer[i * 2 + 1] / 32768.0f;
                    }
                }
            }

            if (!hasLiveAudio) {
                if (src == 0 || src == 1) {
                    // 1 kHz Reference Sine Tone (-18 dBFS)
                    const double phaseInc = 2.0 * M_PI * 1000.0 / audio_.sampleRate;
                    for (size_t i = 0; i < kFrames; ++i) {
                        const float s = 0.125f * static_cast<float>(std::sin(audio_.genPhase));
                        audio_.genPhase += phaseInc;
                        if (audio_.genPhase > 2.0 * M_PI) audio_.genPhase -= 2.0 * M_PI;
                        left[i] = s;
                        right[i] = s;
                    }
                } else if (src == 2) {
                    // 440 Hz Reference A4 Tuning Tone (-18 dBFS)
                    const double phaseInc = 2.0 * M_PI * 440.0 / audio_.sampleRate;
                    for (size_t i = 0; i < kFrames; ++i) {
                        const float s = 0.125f * static_cast<float>(std::sin(audio_.genPhase));
                        audio_.genPhase += phaseInc;
                        if (audio_.genPhase > 2.0 * M_PI) audio_.genPhase -= 2.0 * M_PI;
                        left[i] = s;
                        right[i] = s;
                    }
                } else if (src == 3) {
                    // 100 Hz Bass Filter / Dynamic Test Tone (-18 dBFS)
                    const double phaseInc = 2.0 * M_PI * 100.0 / audio_.sampleRate;
                    for (size_t i = 0; i < kFrames; ++i) {
                        const float s = 0.125f * static_cast<float>(std::sin(audio_.genPhase));
                        audio_.genPhase += phaseInc;
                        if (audio_.genPhase > 2.0 * M_PI) audio_.genPhase -= 2.0 * M_PI;
                        left[i] = s;
                        right[i] = s;
                    }
                } else if (src == 4) {
                    // Pink Noise Generator (Paul Kellet's filter, calibrated to -18 dBFS RMS)
                    for (size_t i = 0; i < kFrames; ++i) {
                        audio_.pnSeed = audio_.pnSeed * 1664525u + 1013904223u;
                        const float white = (static_cast<float>(static_cast<int32_t>(audio_.pnSeed)) / 2147483648.0f) * 0.125f;
                        audio_.pnB0 = 0.99886f * audio_.pnB0 + white * 0.0555179f;
                        audio_.pnB1 = 0.99332f * audio_.pnB1 + white * 0.0750759f;
                        audio_.pnB2 = 0.96900f * audio_.pnB2 + white * 0.1538520f;
                        audio_.pnB3 = 0.86650f * audio_.pnB3 + white * 0.3104856f;
                        audio_.pnB4 = 0.55000f * audio_.pnB4 + white * 0.5329522f;
                        audio_.pnB5 = -0.7616f * audio_.pnB5 - white * 0.0168980f;
                        const float pink = (audio_.pnB0 + audio_.pnB1 + audio_.pnB2 + audio_.pnB3 + audio_.pnB4 + audio_.pnB5 + audio_.pnB6 + white * 0.5362f) * 0.11f;
                        audio_.pnB6 = white * 0.115926f;
                        left[i] = pink;
                        right[i] = pink;
                    }
                } else {
                    // 5: Mute / Silence
                    std::fill(left.begin(), left.end(), 0.0f);
                    std::fill(right.begin(), right.end(), 0.0f);
                }
            }

            // Input Gain / Trim
            const float inGain = audio_.inputGainLinear.load(std::memory_order_relaxed);
            if (std::abs(inGain - 1.0f) > 0.001f) {
                for (size_t i = 0; i < kFrames; ++i) {
                    left[i] *= inGain;
                    right[i] *= inGain;
                }
            }

            // Channel Routing
            const int routing = audio_.channelRouting.load(std::memory_order_relaxed);
            if (routing == 1) { // Mono sum
                for (size_t i = 0; i < kFrames; ++i) {
                    const float m = 0.5f * (left[i] + right[i]);
                    left[i] = m;
                    right[i] = m;
                }
            } else if (routing == 2) { // Left only
                for (size_t i = 0; i < kFrames; ++i) {
                    right[i] = left[i];
                }
            } else if (routing == 3) { // Right only
                for (size_t i = 0; i < kFrames; ++i) {
                    left[i] = right[i];
                }
            } else if (routing == 4) { // Phase invert Right
                for (size_t i = 0; i < kFrames; ++i) {
                    right[i] = -right[i];
                }
            }

            // Live Input Metering Detection
            float inPkL = 0.0f, inPkR = 0.0f, sumSqL = 0.0f, sumSqR = 0.0f;
            for (size_t i = 0; i < kFrames; ++i) {
                const float al = std::abs(left[i]);
                const float ar = std::abs(right[i]);
                if (al > inPkL) inPkL = al;
                if (ar > inPkR) inPkR = ar;
                sumSqL += left[i] * left[i];
                sumSqR += right[i] * right[i];
            }
            audio_.inPeakMeterL.store(inPkL, std::memory_order_relaxed);
            audio_.inPeakMeterR.store(inPkR, std::memory_order_relaxed);
            audio_.inRmsMeterL.store(std::sqrt(sumSqL / kFrames), std::memory_order_relaxed);
            audio_.inRmsMeterR.store(std::sqrt(sumSqR / kFrames), std::memory_order_relaxed);

            // Execute DSP Render through Active Ward-Beck Module or Full Rack Chain
            {
                std::lock_guard<std::mutex> lock(pluginMutex_);
                if (rackMode_) {
                    for (auto& p : plugins_) {
                        if (p) {
                            clap_audio_buffer_t audioIn{};
                            float* inPtrs[2] = { left.data(), right.data() };
                            audioIn.data32 = inPtrs;
                            audioIn.channel_count = 2;

                            clap_audio_buffer_t audioOut{};
                            float* outPtrs[2] = { left.data(), right.data() };
                            audioOut.data32 = outPtrs;
                            audioOut.channel_count = 2;

                            clap_process_t proc{};
                            proc.frames_count = kFrames;
                            proc.audio_inputs = &audioIn;
                            proc.audio_inputs_count = 1;
                            proc.audio_outputs = &audioOut;
                            proc.audio_outputs_count = 1;

                            p->process(&proc);
                        }
                    }
                } else if (pluginInstance_) {
                    clap_audio_buffer_t audioIn{};
                    float* inPtrs[2] = { left.data(), right.data() };
                    audioIn.data32 = inPtrs;
                    audioIn.channel_count = 2;

                    clap_audio_buffer_t audioOut{};
                    float* outPtrs[2] = { left.data(), right.data() };
                    audioOut.data32 = outPtrs;
                    audioOut.channel_count = 2;

                    clap_process_t proc{};
                    proc.frames_count = kFrames;
                    proc.audio_inputs = &audioIn;
                    proc.audio_inputs_count = 1;
                    proc.audio_outputs = &audioOut;
                    proc.audio_outputs_count = 1;

                    pluginInstance_->process(&proc);
                }
            }

            // Metering peak detection
            float pkL = 0.0f, pkR = 0.0f;
            for (size_t i = 0; i < kFrames; ++i) {
                pkL = std::max(pkL, std::abs(left[i]));
                pkR = std::max(pkR, std::abs(right[i]));

                const float sl = std::clamp(left[i], -1.0f, 1.0f);
                const float sr = std::clamp(right[i], -1.0f, 1.0f);
                outBuffer[i * 2 + 0] = static_cast<int16_t>(sl * 32767.0f);
                outBuffer[i * 2 + 1] = static_cast<int16_t>(sr * 32767.0f);
            }
            audio_.peakMeterL.store(pkL, std::memory_order_relaxed);
            audio_.peakMeterR.store(pkR, std::memory_order_relaxed);

            // Playback
            if (audio_.hasPlayback && audio_.pcmOut) {
                snd_pcm_sframes_t w = snd_pcm_writei(audio_.pcmOut, outBuffer.data(), kFrames);
                if (w < 0) {
                    snd_pcm_recover(audio_.pcmOut, static_cast<int>(w), 0);
                }
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        }
    }

    static constexpr int kHeaderH = 72;

    void toggleFullscreen() {
        if (!display_ || !window_) return;
        Atom wmState = XInternAtom(display_, "_NET_WM_STATE", False);
        Atom wmFullscreen = XInternAtom(display_, "_NET_WM_STATE_FULLSCREEN", False);

        XEvent xev{};
        xev.type = ClientMessage;
        xev.xclient.window = window_;
        xev.xclient.message_type = wmState;
        xev.xclient.format = 32;
        xev.xclient.data.l[0] = 2; // _NET_WM_STATE_TOGGLE
        xev.xclient.data.l[1] = wmFullscreen;
        xev.xclient.data.l[2] = 0;
        xev.xclient.data.l[3] = 1;

        XSendEvent(display_, DefaultRootWindow(display_), False,
                   SubstructureNotifyMask | SubstructureRedirectMask, &xev);
        XFlush(display_);
        isFullscreen_ = !isFullscreen_;
    }

    void handleXEvent(const XEvent& ev) {
        if (ev.type == ClientMessage) {
            if (static_cast<Atom>(ev.xclient.data.l[0]) == wmDelete_) {
                isAppRunning_ = false;
            }
        } else if (ev.type == ConfigureNotify) {
            if (ev.xconfigure.width != windowWidth_ || ev.xconfigure.height != windowHeight_) {
                windowWidth_ = ev.xconfigure.width;
                windowHeight_ = ev.xconfigure.height;
                if (surface_) {
                    cairo_xlib_surface_set_size(surface_, windowWidth_, windowHeight_);
                }
                ensureBackbuffer();
            }
        } else if (ev.type == KeyPress) {
            KeySym sym = XLookupKeysym(const_cast<XKeyEvent*>(&ev.xkey), 0);
            if (sym == XK_Escape) {
                if (showAudioSettings_) {
                    showAudioSettings_ = false;
                } else if (guiModel_.showSignalPath) {
                    guiModel_.showSignalPath = false;
                } else {
                    isAppRunning_ = false;
                }
            } else if (sym == XK_F11) {
                toggleFullscreen();
            } else if (sym == XK_a || sym == XK_A) {
                showAudioSettings_ = !showAudioSettings_;
            } else if (sym == XK_c || sym == XK_C) {
                if (guiModel_.moduleIndex == 8 || guiModel_.modelCode == "POD22A" || guiModel_.modelCode == "POD22") {
                    guiModel_.isConfigOpen = !guiModel_.isConfigOpen;
                }
            } else if (guiModel_.moduleIndex == 8 && (sym == XK_1 || sym == XK_2)) {
                guiModel_.podChannelMode = 0; // Stereo
                wbs::gui::updatePod22Layout(guiModel_);
            } else if (guiModel_.moduleIndex == 8 && sym == XK_5) {
                guiModel_.podChannelMode = 1; // 5.1
                wbs::gui::updatePod22Layout(guiModel_);
            } else if (guiModel_.moduleIndex == 8 && sym == XK_3) {
                guiModel_.podChannelMode = 2; // 32
                wbs::gui::updatePod22Layout(guiModel_);
            } else if (guiModel_.moduleIndex == 8 && (sym == XK_6 || sym == XK_4)) {
                guiModel_.podChannelMode = 3; // 64
                wbs::gui::updatePod22Layout(guiModel_);
            } else if (sym >= XK_0 && sym <= XK_9) {
                initPlugin(static_cast<uint32_t>(sym - XK_0));
            } else if (sym == XK_t || sym == XK_T) {
                const int cur = audio_.inputSource.load();
                audio_.inputSource.store(cur == 0 ? 1 : 0);
            } else if (sym == XK_r || sym == XK_R) {
                rackMode_ = !rackMode_;
            }
        } else if (ev.type == ButtonPress) {
            handleMouseDown(ev.xbutton.x, ev.xbutton.y, ev.xbutton.button);
        } else if (ev.type == ButtonRelease) {
            if (ev.xbutton.button == 1) {
                if (guiModel_.modelCode == "XTM32") {
                    auto* p = pluginInstance_ ? static_cast<wbs::xtm32::XTM32PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
                    if (p) p->getMatrixState().endDrag();
                } else if (guiModel_.modelCode == "XTM64") {
                    auto* p = pluginInstance_ ? static_cast<wbs::xtm64::XTM64PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
                    if (p) p->getMatrixState().endDrag();
                }
                activeKnob_ = -1;
                activeFader_ = -1;
                activeHudSlider_ = -1;
                guiModel_.isBottomScrewPushed = false;
            }
        } else if (ev.type == MotionNotify) {
            handleMouseMove(ev.xmotion.x, ev.xmotion.y);
        }
    }

    void handleMouseDown(int x, int y, int button) {
        if (button != 1) return;

        // If Audio Settings Modal is Open, route clicks to it
        if (showAudioSettings_) {
            const float hw = 580.0f;
            const float hh = 370.0f;
            const float hx = (windowWidth_ - hw) * 0.5f;
            const float hy = kHeaderH + ((windowHeight_ - kHeaderH) - hh) * 0.5f;

            // Close button [ ✕ ]
            if (x >= (hx + hw - 36.0f) && x <= (hx + hw - 10.0f) && y >= (hy + 8.0f) && y <= (hy + 34.0f)) {
                showAudioSettings_ = false;
                return;
            }

            // Outside modal click closes
            if (x < hx || x > (hx + hw) || y < hy || y > (hy + hh)) {
                showAudioSettings_ = false;
                return;
            }

            // Row 1: Source selection (6 pills)
            if (y >= (hy + 50.0f) && y <= (hy + 78.0f)) {
                const float btnW = (hw - 60.0f) / 6.0f;
                int clickedSrc = static_cast<int>((x - (hx + 30.0f)) / btnW);
                if (clickedSrc >= 0 && clickedSrc < 6) {
                    audio_.inputSource.store(clickedSrc);
                    return;
                }
            }

            // Row 2: Gain slider & Reset
            if (x >= (hx + 30.0f) && x <= (hx + 440.0f) && y >= (hy + 120.0f) && y <= (hy + 150.0f)) {
                const float norm = std::clamp((static_cast<float>(x) - (hx + 30.0f)) / 410.0f, 0.0f, 1.0f);
                const float db = -60.0f + norm * 84.0f; // -60 to +24 dB
                audio_.inputGainDb.store(db);
                audio_.inputGainLinear.store(std::pow(10.0f, db / 20.0f));
                activeHudSlider_ = 1;
                return;
            }
            if (x >= (hx + 455.0f) && x <= (hx + 550.0f) && y >= (hy + 125.0f) && y <= (hy + 151.0f)) {
                audio_.inputGainDb.store(0.0f);
                audio_.inputGainLinear.store(1.0f);
                return;
            }

            // Row 3: Channel Routing (5 buttons)
            if (y >= (hy + 195.0f) && y <= (hy + 223.0f)) {
                const float btnW = (hw - 60.0f) / 5.0f;
                int clickedR = static_cast<int>((x - (hx + 30.0f)) / btnW);
                if (clickedR >= 0 && clickedR < 5) {
                    audio_.channelRouting.store(clickedR);
                    return;
                }
            }

            // Row 4: Buffer Size (4 buttons)
            if (y >= (hy + 260.0f) && y <= (hy + 288.0f)) {
                const float btnW = (hw - 60.0f) / 4.0f;
                int clickedB = static_cast<int>((x - (hx + 30.0f)) / btnW);
                if (clickedB >= 0 && clickedB < 4) {
                    audio_.bufferOption.store(clickedB);
                    return;
                }
            }

            return; // Consume click inside modal
        }

        // Tier 1: Top Navigation Tab Bar (Y in [3..34])
        if (y >= 3 && y <= 34) {
            constexpr int kNumTabs = 19;
            const float tabW = static_cast<float>(windowWidth_ - 16) / static_cast<float>(kNumTabs);
            int clickedTab = static_cast<int>((x - 8) / tabW);
            if (clickedTab >= 0 && clickedTab < kNumTabs) {
                initPlugin(static_cast<uint32_t>(clickedTab));
                return;
            }
        }

        // Tier 2: Sub-header Control Bar (Y in [35..69])
        if (y >= 35 && y <= 69) {
            const int btnToneW = 105;
            const int btnToneX = windowWidth_ - btnToneW - 12;
            const int btnAudioW = 95;
            const int btnAudioX = btnToneX - btnAudioW - 8;
            const int btnFsW = 110;
            const int btnFsX = btnAudioX - btnFsW - 8;
            const int btnRackW = 115;
            const int btnRackX = btnFsX - btnRackW - 8;
            const int btnWebW = 185;
            const int btnWebX = btnRackX - btnWebW - 8;

            // 1. Web Console Button
            if (x >= btnWebX && x <= (btnWebX + btnWebW)) {
                char cmd[256];
                std::string slug = guiModel_.modelCode;
                std::transform(slug.begin(), slug.end(), slug.begin(), [](unsigned char c){ return std::tolower(c); });
                if (slug.rfind("wbs_", 0) == 0) slug = slug.substr(4);

                if (pluginInstance_) {
                    std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s?instance=%u&view=focus' &", slug.c_str(), pluginInstance_->getInstanceId());
                } else {
                    std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s' &", slug.c_str());
                }
                int ret = system(cmd);
                (void)ret;
                return;
            }
            // 2. Solo / Rack Mode Button
            if (x >= btnRackX && x <= (btnRackX + btnRackW)) {
                rackMode_ = !rackMode_;
                return;
            }
            // 3. Fullscreen Button
            if (x >= btnFsX && x <= (btnFsX + btnFsW)) {
                toggleFullscreen();
                return;
            }
            // 4. Audio Input Settings Button
            if (x >= btnAudioX && x <= (btnAudioX + btnAudioW)) {
                showAudioSettings_ = !showAudioSettings_;
                return;
            }
            // 5. Mic / Tone Toggle Button
            if (x >= btnToneX && x <= (btnToneX + btnToneW)) {
                const int cur = audio_.inputSource.load();
                audio_.inputSource.store(cur == 0 ? 1 : 0);
                return;
            }
        }

        // Faceplate Area (Offset Y by kHeaderH)
        if (y < kHeaderH) return;

        // Viewport Transform: Map screen coordinates to native module coordinates
        const float availW = static_cast<float>(windowWidth_);
        const float availH = static_cast<float>(windowHeight_ - kHeaderH);
        const float modW = guiModel_.width;
        const float modH = guiModel_.height;
        const float scale = std::min(availW / modW, availH / modH);
        const float offsetX = (availW - modW * scale) * 0.5f;
        const float offsetY = (availH - modH * scale) * 0.5f;

        const float localX = (static_cast<float>(x) - offsetX) / scale;
        const float localY = (static_cast<float>(y - kHeaderH) - offsetY) / scale;

        // Easter Egg: Bottom screw toggle signal path
        const float screwX = modW * 0.5f;
        const float screwY = modH - 14.0f;
        const float distSq = (localX - screwX) * (localX - screwX) + (localY - screwY) * (localY - screwY);
        if (distSq <= 24.0f * 24.0f || guiModel_.bottomScrewRect.contains(localX, localY)) {
            guiModel_.showSignalPath = !guiModel_.showSignalPath;
            guiModel_.isBottomScrewPushed = true;
            return;
        }

        // If Signal Path is active and clicked anywhere, dismiss it
        if (guiModel_.showSignalPath) {
            guiModel_.showSignalPath = false;
            return;
        }

        if (localX < 0.0f || localX > modW || localY < 0.0f || localY > modH) {
            return; // Click outside module faceplate
        }

        // POD22 Config Toggle, Mode Pills & Config Close
        const bool isPod22Click = (guiModel_.moduleIndex == 8 || guiModel_.modelCode == "POD22A" || guiModel_.modelCode == "POD22");
        if (isPod22Click) {
            // 1. Config Toggle button
            if (guiModel_.configToggleRect.contains(localX, localY)) {
                guiModel_.isConfigOpen = !guiModel_.isConfigOpen;
                return;
            }
            // 2. Config Close button
            if (guiModel_.isConfigOpen && guiModel_.configCloseRect.contains(localX, localY)) {
                guiModel_.isConfigOpen = false;
                return;
            }
            // 3. Mode Switcher Pills (2-CH, 5.1, 32, 64)
            for (int mIdx = 0; mIdx < 4; ++mIdx) {
                if (guiModel_.modePillRects[mIdx].contains(localX, localY)) {
                    guiModel_.podChannelMode = mIdx;
                    wbs::gui::updatePod22Layout(guiModel_);
                    return;
                }
            }
        }

        // Aesthetic theme toggle ([ REAL | CAD ])
        if (guiModel_.themeToggleRect.contains(localX, localY)) {
            guiModel_.theme = (guiModel_.theme == wbs::gui::AestheticTheme::PhotoRealisticHardware)
                ? wbs::gui::AestheticTheme::TechnicalManualDrawing
                : wbs::gui::AestheticTheme::PhotoRealisticHardware;
            return;
        }

        // Web Remote Console Badge hit on faceplate
        if (guiModel_.webRemoteRect.contains(localX, localY)) {
            char cmd[256];
            std::string slug = guiModel_.modelCode;
            std::transform(slug.begin(), slug.end(), slug.begin(), [](unsigned char c){ return std::tolower(c); });
            if (slug.rfind("wbs_", 0) == 0) slug = slug.substr(4);

            if (pluginInstance_) {
                std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s?instance=%u&view=focus' &", slug.c_str(), pluginInstance_->getInstanceId());
            } else {
                std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s' &", slug.c_str());
            }
            int ret = system(cmd);
            (void)ret;
            return;
        }

        // Intercom Key hit (M7880)
        if (guiModel_.isIntercomStation) {
            for (auto& key : guiModel_.intercomKeys) {
                if (key.bounds.contains(localX, localY)) {
                    const bool isLowerPaddle = (localY >= (key.bounds.y + 36.0f));
                    if (isLowerPaddle) {
                        key.talkActive = !key.talkActive;
                        key.redTally = key.talkActive;
                        if (pluginInstance_) {
                            pluginInstance_->applyParameterPublic(13 + key.keyIndex, key.talkActive ? 1.0 : 0.0);
                        }
                    } else {
                        key.listenActive = !key.listenActive;
                        key.greenTally = key.listenActive;
                        if (pluginInstance_) {
                            pluginInstance_->applyParameterPublic(23 + key.keyIndex, key.listenActive ? 1.0 : 0.0);
                        }
                    }
                    return;
                }
            }
        }

        // Penny & Giles Console Faders
        for (size_t i = 0; i < guiModel_.faders.size(); ++i) {
            auto& fader = guiModel_.faders[i];
            const auto& tb = fader.trackBounds;
            const double norm = std::clamp((fader.currentVal - fader.minVal) / (fader.maxVal - fader.minVal), 0.0, 1.0);
            const float thumbY = tb.y + tb.h - static_cast<float>(norm) * tb.h;
            const wbs::gui::Rect thumbHit{ tb.x - 12.0f, thumbY - 18.0f, tb.w + 24.0f, 36.0f };
            const wbs::gui::Rect trackHit{ tb.x - 15.0f, tb.y - 10.0f, tb.w + 30.0f, tb.h + 20.0f };

            if (thumbHit.contains(localX, localY) || trackHit.contains(localX, localY)) {
                activeFader_ = static_cast<int>(i);
                const float relY = std::clamp((tb.y + tb.h - localY) / tb.h, 0.0f, 1.0f);
                const double newVal = fader.minVal + relY * (fader.maxVal - fader.minVal);
                fader.currentVal = newVal;
                if (pluginInstance_) {
                    pluginInstance_->applyParameterPublic(fader.paramId, newVal);
                }
                return;
            }
        }

        // For POD22, rotary knobs & buttons are only active when config drawer is open
        if (isPod22Click && !guiModel_.isConfigOpen) {
            return;
        }

        // XTM32 / XTM64 meter selection and drag start
        if (guiModel_.modelCode == "XTM32") {
            auto* proc = pluginInstance_ ? static_cast<wbs::xtm32::XTM32PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            if (proc) {
                int meterIdx = proc->getMatrixState().findMeterAt(localX, localY);
                if (meterIdx >= 0) {
                    proc->getMatrixState().selectMeter(meterIdx, false);
                    proc->getMatrixState().startDrag(meterIdx, localX, localY);
                    return;
                }
            }
        } else if (guiModel_.modelCode == "XTM64") {
            auto* proc = pluginInstance_ ? static_cast<wbs::xtm64::XTM64PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            if (proc) {
                int meterIdx = proc->getMatrixState().findMeterAt(localX, localY);
                if (meterIdx >= 0) {
                    proc->getMatrixState().selectMeter(meterIdx, false);
                    proc->getMatrixState().startDrag(meterIdx, localX, localY);
                    return;
                }
            }
        }

        // Rotary Knobs
        for (size_t i = 0; i < guiModel_.knobs.size(); ++i) {
            const auto& k = guiModel_.knobs[i];
            const float dx = localX - k.centerX;
            const float dy = localY - k.centerY;
            if (std::sqrt(dx * dx + dy * dy) <= (k.radius + 6.0f)) {
                activeKnob_ = static_cast<int>(i);
                dragStartY_ = static_cast<float>(y);
                dragStartVal_ = k.currentVal;
                return;
            }
        }

        // Push Buttons
        for (auto& b : guiModel_.buttons) {
            if (b.bounds.contains(localX, localY)) {
                b.state = !b.state;
                if (pluginInstance_) {
                    pluginInstance_->applyParameterPublic(b.paramId, b.state ? 1.0 : 0.0);
                }

                if (guiModel_.modelCode == "XTM32" || guiModel_.modelCode == "XTM64") {
                    wbs::xtm_matrix::XtmMatrixState* st = nullptr;
                    if (guiModel_.modelCode == "XTM32") {
                        auto* p = pluginInstance_ ? static_cast<wbs::xtm32::XTM32PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
                        if (p) st = &p->getMatrixState();
                    } else {
                        auto* p = pluginInstance_ ? static_cast<wbs::xtm64::XTM64PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
                        if (p) st = &p->getMatrixState();
                    }
                    if (st) {
                        if (b.label == "ARRANGE") {
                            st->autoArrangeGrid(65.0f, 40.0f, guiModel_.width - 130.0f, guiModel_.height - 100.0f);
                        } else if (b.label == "SELECT ALL") {
                            if (st->getSelectedMeterIndex() >= 0) st->deselectAll();
                            else st->selectAll();
                        } else if (b.label == "SUM +") {
                            int sel = st->getSelectedMeterIndex();
                            if (sel >= 0 && sel < static_cast<int>(st->getMeterCount())) {
                                auto& m = st->getMeters()[sel];
                                uint32_t nextCh = m.assignedChannels.empty() ? 0 : (m.assignedChannels.back() + 1);
                                st->addChannelToMeter(sel, nextCh);
                            }
                        } else if (b.label == "CLEAR") {
                            int sel = st->getSelectedMeterIndex();
                            if (sel >= 0) st->clearMeterChannels(sel);
                        }
                    }
                }
                return;
            }
        }
    }

    void handleMouseMove(int x, int y) {
        if (showAudioSettings_ && activeHudSlider_ == 1) {
            const float hw = 580.0f;
            const float hx = (windowWidth_ - hw) * 0.5f;
            const float norm = std::clamp((static_cast<float>(x) - (hx + 30.0f)) / 410.0f, 0.0f, 1.0f);
            const float db = -60.0f + norm * 84.0f;
            audio_.inputGainDb.store(db);
            audio_.inputGainLinear.store(std::pow(10.0f, db / 20.0f));
            return;
        }

        const float availW = static_cast<float>(windowWidth_);
        const float availH = static_cast<float>(windowHeight_ - kHeaderH);
        const float modW = guiModel_.width;
        const float modH = guiModel_.height;
        const float scale = std::min(availW / modW, availH / modH);
        const float offsetX = (availW - modW * scale) * 0.5f;
        const float offsetY = (availH - modH * scale) * 0.5f;

        const float localX = (static_cast<float>(x) - offsetX) / scale;
        const float localY = (static_cast<float>(y - kHeaderH) - offsetY) / scale;

        if (guiModel_.modelCode == "XTM32") {
            auto* proc = pluginInstance_ ? static_cast<wbs::xtm32::XTM32PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            if (proc && proc->getMatrixState().getDraggingMeterIndex() >= 0) {
                proc->getMatrixState().updateDrag(localX, localY, guiModel_.width, guiModel_.height);
                return;
            }
        } else if (guiModel_.modelCode == "XTM64") {
            auto* proc = pluginInstance_ ? static_cast<wbs::xtm64::XTM64PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            if (proc && proc->getMatrixState().getDraggingMeterIndex() >= 0) {
                proc->getMatrixState().updateDrag(localX, localY, guiModel_.width, guiModel_.height);
                return;
            }
        }

        if (activeFader_ >= 0 && activeFader_ < static_cast<int>(guiModel_.faders.size())) {
            auto& fader = guiModel_.faders[activeFader_];
            const auto& tb = fader.trackBounds;
            const float localY = (static_cast<float>(y - kHeaderH) - offsetY) / scale;
            const float relY = std::clamp((tb.y + tb.h - localY) / tb.h, 0.0f, 1.0f);
            const double newVal = fader.minVal + relY * (fader.maxVal - fader.minVal);
            fader.currentVal = newVal;
            if (pluginInstance_) {
                pluginInstance_->applyParameterPublic(fader.paramId, newVal);
            }
            return;
        }

        if (activeKnob_ >= 0 && activeKnob_ < static_cast<int>(guiModel_.knobs.size())) {
            auto& k = guiModel_.knobs[activeKnob_];
            const float dy = (dragStartY_ - static_cast<float>(y)) / scale;
            const double range = k.maxVal - k.minVal;
            double targetVal = std::clamp(dragStartVal_ + (dy / 150.0) * range, k.minVal, k.maxVal);
            if (k.isStepped) targetVal = std::round(targetVal);
            k.currentVal = targetVal;
            if (pluginInstance_) {
                pluginInstance_->applyParameterPublic(k.paramId, targetVal);
            }
        }
    }

    void drawAudioSettingsHud(cairo_t* cr) {
        const float hw = 580.0f;
        const float hh = 370.0f;
        const float hx = (windowWidth_ - hw) * 0.5f;
        const float hy = kHeaderH + ((windowHeight_ - kHeaderH) - hh) * 0.5f;

        // 1. Semi-transparent dark blur backdrop
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.72);
        cairo_rectangle(cr, 0, kHeaderH, windowWidth_, windowHeight_ - kHeaderH);
        cairo_fill(cr);

        // 2. HUD Chassis Container
        cairo_pattern_t* hudBg = cairo_pattern_create_linear(hx, hy, hx, hy + hh);
        cairo_pattern_add_color_stop_rgba(hudBg, 0.0, 0.14, 0.16, 0.20, 0.98);
        cairo_pattern_add_color_stop_rgba(hudBg, 1.0, 0.08, 0.09, 0.12, 0.98);
        cairo_set_source(cr, hudBg);
        cairo_rectangle(cr, hx, hy, hw, hh);
        cairo_fill(cr);
        cairo_pattern_destroy(hudBg);

        // Gold border
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 0.85);
        cairo_rectangle(cr, hx + 0.5, hy + 0.5, hw - 1, hh - 1);
        cairo_stroke(cr);

        // HUD Header Bar
        cairo_set_source_rgba(cr, 0.07, 0.08, 0.10, 1.0);
        cairo_rectangle(cr, hx + 1, hy + 1, hw - 2, 34);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
        cairo_move_to(cr, hx + 16.0f, hy + 22.0f);
        cairo_show_text(cr, "AUDIO ENGINE & HARDWARE INPUT CONFIGURATION");

        // Close Button [ ✕ ]
        cairo_set_source_rgba(cr, 0.25, 0.10, 0.10, 1.0);
        cairo_rectangle(cr, hx + hw - 34.0f, hy + 7.0f, 22.0f, 20.0f);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.85, 0.35, 0.35, 1.0);
        cairo_rectangle(cr, hx + hw - 33.5f, hy + 7.5f, 21.0f, 19.0f);
        cairo_stroke(cr);
        cairo_move_to(cr, hx + hw - 27.0f, hy + 21.0f);
        cairo_show_text(cr, "✕");

        // -------------------------------------------------------------
        // SECTION 1: INPUT SOURCE SELECTION
        // -------------------------------------------------------------
        cairo_set_font_size(cr, 9.5);
        cairo_set_source_rgba(cr, 0.70, 0.73, 0.78, 1.0);
        cairo_move_to(cr, hx + 30.0f, hy + 46.0f);
        cairo_show_text(cr, "INPUT AUDIO SOURCE (CAPTURE / GENERATOR):");

        const char* const srcNames[6] = { "🎙 MIC/LINE", "1kHz SINE", "440Hz TUNE", "100Hz BASS", "PINK NOISE", "🔇 MUTE" };
        const int curSrc = audio_.inputSource.load(std::memory_order_relaxed);
        const float btnW = (hw - 60.0f) / 6.0f;

        for (int i = 0; i < 6; ++i) {
            const float bx = hx + 30.0f + i * btnW;
            const float by = hy + 52.0f;
            const bool isSel = (i == curSrc);

            if (isSel) {
                cairo_set_source_rgba(cr, 0.12, 0.48, 0.24, 1.0);
            } else {
                cairo_set_source_rgba(cr, 0.12, 0.14, 0.18, 1.0);
            }
            cairo_rectangle(cr, bx + 2.0f, by, btnW - 4.0f, 26.0f);
            cairo_fill(cr);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, isSel ? 0.30 : 0.25, isSel ? 0.90 : 0.28, isSel ? 0.45 : 0.32, 1.0);
            cairo_rectangle(cr, bx + 2.5f, by + 0.5f, btnW - 5.0f, 25.0f);
            cairo_stroke(cr);

            cairo_set_source_rgba(cr, isSel ? 1.0 : 0.75, isSel ? 1.0 : 0.78, isSel ? 1.0 : 0.82, 1.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, srcNames[i], &ext);
            cairo_move_to(cr, bx + (btnW - static_cast<float>(ext.width)) * 0.5f - static_cast<float>(ext.x_bearing), by + 17.0f);
            cairo_show_text(cr, srcNames[i]);
        }

        // -------------------------------------------------------------
        // SECTION 2: INPUT TRIM / GAIN SLIDER
        // -------------------------------------------------------------
        const float curDb = audio_.inputGainDb.load(std::memory_order_relaxed);
        char gainStr[64];
        std::snprintf(gainStr, sizeof(gainStr), "INPUT TRIM / PREAMP GAIN:  %+0.1f dB (%.2fx)", curDb, std::pow(10.0f, curDb / 20.0f));

        cairo_set_source_rgba(cr, 0.70, 0.73, 0.78, 1.0);
        cairo_move_to(cr, hx + 30.0f, hy + 105.0f);
        cairo_show_text(cr, gainStr);

        // Slider track
        const float trackX = hx + 30.0f;
        const float trackY = hy + 124.0f;
        const float trackW = 410.0f;
        const float trackH = 14.0f;

        cairo_set_source_rgba(cr, 0.08, 0.09, 0.12, 1.0);
        cairo_rectangle(cr, trackX, trackY, trackW, trackH);
        cairo_fill(cr);

        // Center detent (0 dB tick: 60/84 along the track)
        const float center0x = trackX + (60.0f / 84.0f) * trackW;
        cairo_set_source_rgba(cr, 0.45, 0.48, 0.54, 1.0);
        cairo_move_to(cr, center0x, trackY - 3.0f);
        cairo_line_to(cr, center0x, trackY + trackH + 3.0f);
        cairo_stroke(cr);

        // Active fill from center
        const float curNorm = std::clamp((curDb + 60.0f) / 84.0f, 0.0f, 1.0f);
        const float thumbX = trackX + curNorm * trackW;

        if (thumbX >= center0x) {
            cairo_set_source_rgba(cr, 0.20, 0.65, 0.35, 0.85);
            cairo_rectangle(cr, center0x, trackY + 2.0f, thumbX - center0x, trackH - 4.0f);
            cairo_fill(cr);
        } else {
            cairo_set_source_rgba(cr, 0.75, 0.45, 0.15, 0.85);
            cairo_rectangle(cr, thumbX, trackY + 2.0f, center0x - thumbX, trackH - 4.0f);
            cairo_fill(cr);
        }

        // Thumb handle
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
        cairo_rectangle(cr, thumbX - 4.0f, trackY - 3.0f, 8.0f, trackH + 6.0f);
        cairo_fill(cr);

        // Reset button [ 0 dB ]
        cairo_set_source_rgba(cr, 0.16, 0.18, 0.22, 1.0);
        cairo_rectangle(cr, hx + 455.0f, hy + 120.0f, 95.0f, 22.0f);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 0.8);
        cairo_rectangle(cr, hx + 455.5f, hy + 120.5f, 94.0f, 21.0f);
        cairo_stroke(cr);
        cairo_move_to(cr, hx + 472.0f, hy + 135.0f);
        cairo_show_text(cr, "RESET 0 dB");

        // -------------------------------------------------------------
        // SECTION 3: CHANNEL ROUTING & MONO MATRIX
        // -------------------------------------------------------------
        cairo_set_source_rgba(cr, 0.70, 0.73, 0.78, 1.0);
        cairo_move_to(cr, hx + 30.0f, hy + 172.0f);
        cairo_show_text(cr, "CHANNEL ROUTING & PHASE MATRIX:");

        const char* const routeNames[5] = { "STEREO L/R", "MONO SUM (L+R)", "LEFT -> BOTH", "RIGHT -> BOTH", "PHASE INV R (Ø)" };
        const int curRoute = audio_.channelRouting.load(std::memory_order_relaxed);
        const float routeW = (hw - 60.0f) / 5.0f;

        for (int i = 0; i < 5; ++i) {
            const float rx = hx + 30.0f + i * routeW;
            const float ry = hy + 180.0f;
            const bool isSel = (i == curRoute);

            if (isSel) {
                cairo_set_source_rgba(cr, 0.18, 0.40, 0.60, 1.0);
            } else {
                cairo_set_source_rgba(cr, 0.12, 0.14, 0.18, 1.0);
            }
            cairo_rectangle(cr, rx + 2.0f, ry, routeW - 4.0f, 26.0f);
            cairo_fill(cr);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, isSel ? 0.35 : 0.25, isSel ? 0.70 : 0.28, isSel ? 0.95 : 0.32, 1.0);
            cairo_rectangle(cr, rx + 2.5f, ry + 0.5f, routeW - 5.0f, 25.0f);
            cairo_stroke(cr);

            cairo_set_source_rgba(cr, isSel ? 1.0 : 0.75, isSel ? 1.0 : 0.78, isSel ? 1.0 : 0.82, 1.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, routeNames[i], &ext);
            cairo_move_to(cr, rx + (routeW - static_cast<float>(ext.width)) * 0.5f - static_cast<float>(ext.x_bearing), ry + 17.0f);
            cairo_show_text(cr, routeNames[i]);
        }

        // -------------------------------------------------------------
        // SECTION 4: HARDWARE BUFFER / LATENCY
        // -------------------------------------------------------------
        cairo_set_source_rgba(cr, 0.70, 0.73, 0.78, 1.0);
        cairo_move_to(cr, hx + 30.0f, hy + 235.0f);
        cairo_show_text(cr, "HARDWARE BUFFER SIZE / DSP ENGINE LATENCY:");

        const char* const bufNames[4] = { "64 smp (1.3 ms)", "128 smp (2.7 ms)", "256 smp (5.3 ms)", "512 smp (10.7 ms)" };
        const int curBuf = audio_.bufferOption.load(std::memory_order_relaxed);
        const float bufW = (hw - 60.0f) / 4.0f;

        for (int i = 0; i < 4; ++i) {
            const float bx = hx + 30.0f + i * bufW;
            const float by = hy + 242.0f;
            const bool isSel = (i == curBuf);

            if (isSel) {
                cairo_set_source_rgba(cr, 0.45, 0.35, 0.12, 1.0);
            } else {
                cairo_set_source_rgba(cr, 0.12, 0.14, 0.18, 1.0);
            }
            cairo_rectangle(cr, bx + 2.0f, by, bufW - 4.0f, 26.0f);
            cairo_fill(cr);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, isSel ? 0.95 : 0.25, isSel ? 0.78 : 0.28, isSel ? 0.45 : 0.32, 1.0);
            cairo_rectangle(cr, bx + 2.5f, by + 0.5f, bufW - 5.0f, 25.0f);
            cairo_stroke(cr);

            cairo_set_source_rgba(cr, isSel ? 1.0 : 0.75, isSel ? 1.0 : 0.78, isSel ? 1.0 : 0.82, 1.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, bufNames[i], &ext);
            cairo_move_to(cr, bx + (bufW - static_cast<float>(ext.width)) * 0.5f - static_cast<float>(ext.x_bearing), by + 17.0f);
            cairo_show_text(cr, bufNames[i]);
        }

        // -------------------------------------------------------------
        // SECTION 5: REAL-TIME INPUT METERS (PEAK & RMS)
        // -------------------------------------------------------------
        const float inPkL = audio_.inPeakMeterL.load(std::memory_order_relaxed);
        const float inPkR = audio_.inPeakMeterR.load(std::memory_order_relaxed);
        const float inRmsL = audio_.inRmsMeterL.load(std::memory_order_relaxed);
        const float inRmsR = audio_.inRmsMeterR.load(std::memory_order_relaxed);

        cairo_set_source_rgba(cr, 0.70, 0.73, 0.78, 1.0);
        cairo_move_to(cr, hx + 30.0f, hy + 298.0f);
        cairo_show_text(cr, "LIVE HARDWARE INPUT METERS (PEAK & RMS dBFS):");

        const float mBarW = 460.0f;
        const float mBarH = 10.0f;

        // Meter Left
        cairo_move_to(cr, hx + 30.0f, hy + 322.0f);
        cairo_set_source_rgba(cr, 0.65, 0.68, 0.72, 1.0);
        cairo_show_text(cr, "L");

        cairo_set_source_rgba(cr, 0.08, 0.09, 0.12, 1.0);
        cairo_rectangle(cr, hx + 50.0f, hy + 314.0f, mBarW, mBarH);
        cairo_fill(cr);

        const float normPkL = std::clamp((inPkL > 0.0001f) ? (20.0f * std::log10(inPkL) + 60.0f) / 60.0f : 0.0f, 0.0f, 1.0f);
        const float normRmsL = std::clamp((inRmsL > 0.0001f) ? (20.0f * std::log10(inRmsL) + 60.0f) / 60.0f : 0.0f, 0.0f, 1.0f);
        cairo_set_source_rgba(cr, 0.0, 0.85, 0.40, 0.7);
        cairo_rectangle(cr, hx + 50.0f, hy + 314.0f, mBarW * normRmsL, mBarH);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
        cairo_rectangle(cr, hx + 50.0f + mBarW * normPkL - 2.0f, hy + 313.0f, 3.0f, mBarH + 2.0f);
        cairo_fill(cr);

        // Meter Right
        cairo_move_to(cr, hx + 30.0f, hy + 342.0f);
        cairo_set_source_rgba(cr, 0.65, 0.68, 0.72, 1.0);
        cairo_show_text(cr, "R");

        cairo_set_source_rgba(cr, 0.08, 0.09, 0.12, 1.0);
        cairo_rectangle(cr, hx + 50.0f, hy + 334.0f, mBarW, mBarH);
        cairo_fill(cr);

        const float normPkR = std::clamp((inPkR > 0.0001f) ? (20.0f * std::log10(inPkR) + 60.0f) / 60.0f : 0.0f, 0.0f, 1.0f);
        const float normRmsR = std::clamp((inRmsR > 0.0001f) ? (20.0f * std::log10(inRmsR) + 60.0f) / 60.0f : 0.0f, 0.0f, 1.0f);
        cairo_set_source_rgba(cr, 0.0, 0.85, 0.40, 0.7);
        cairo_rectangle(cr, hx + 50.0f, hy + 334.0f, mBarW * normRmsR, mBarH);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
        cairo_rectangle(cr, hx + 50.0f + mBarW * normPkR - 2.0f, hy + 333.0f, 3.0f, mBarH + 2.0f);
        cairo_fill(cr);
    }

    void ensureBackbuffer() {
        if (backbuffer_ &&
            cairo_image_surface_get_width(backbuffer_) == windowWidth_ &&
            cairo_image_surface_get_height(backbuffer_) == windowHeight_) {
            return;
        }

        if (backbufferCr_) {
            cairo_destroy(backbufferCr_);
            backbufferCr_ = nullptr;
        }
        if (backbuffer_) {
            cairo_surface_destroy(backbuffer_);
            backbuffer_ = nullptr;
        }

        backbuffer_ = cairo_image_surface_create(CAIRO_FORMAT_RGB24, windowWidth_, windowHeight_);
        if (backbuffer_) {
            backbufferCr_ = cairo_create(backbuffer_);
        }
    }

    void render() {
        if (!cr_ || !surface_) return;
        ensureBackbuffer();
        if (!backbufferCr_ || !backbuffer_) return;

        cairo_t* cr = backbufferCr_;

        // -------------------------------------------------------------
        // TIER 1: Module Selector Tabs (Y: 0..34)
        // -------------------------------------------------------------
        cairo_set_source_rgba(cr, 0.07, 0.08, 0.10, 1.0);
        cairo_rectangle(cr, 0, 0, windowWidth_, 34);
        cairo_fill(cr);

        const char* tabNames[] = {
            "M404", "M402", "M462A", "M462B", "M522B", "M406", "M480", "4-141", "POD22", "STRIP", "M7880", "M467", "XTM4", "XTM5.1", "R6400", "M466", "M468", "XTM32", "XTM64"
        };
        constexpr int kNumTabs = 19;
        const float tabW = static_cast<float>(windowWidth_ - 16) / static_cast<float>(kNumTabs);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);

        for (int i = 0; i < kNumTabs; ++i) {
            const float tx = 8.0f + i * tabW;
            const bool isSelected = (static_cast<uint32_t>(i) == currentModuleIndex_);

            if (isSelected) {
                cairo_set_source_rgba(cr, 0.20, 0.23, 0.28, 1.0);
                cairo_rectangle(cr, tx + 1.0f, 4.0f, tabW - 2.0f, 28.0f);
                cairo_fill(cr);

                cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
                cairo_rectangle(cr, tx + 1.0f, 4.0f, tabW - 2.0f, 3.0f);
                cairo_fill(cr);

                cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
            } else {
                cairo_set_source_rgba(cr, 0.11, 0.12, 0.15, 1.0);
                cairo_rectangle(cr, tx + 1.0f, 4.0f, tabW - 2.0f, 28.0f);
                cairo_fill(cr);

                cairo_set_source_rgba(cr, 0.18, 0.20, 0.24, 0.7);
                cairo_set_line_width(cr, 1.0);
                cairo_rectangle(cr, tx + 1.5f, 4.5f, tabW - 3.0f, 27.0f);
                cairo_stroke(cr);

                cairo_set_source_rgba(cr, 0.65, 0.68, 0.72, 1.0);
            }

            cairo_text_extents_t ext;
            cairo_text_extents(cr, tabNames[i], &ext);
            const float textX = tx + (tabW - static_cast<float>(ext.width)) * 0.5f - static_cast<float>(ext.x_bearing);
            cairo_move_to(cr, textX, 22.0f);
            cairo_show_text(cr, tabNames[i]);
        }

        // -------------------------------------------------------------
        // TIER 2: Sub-header Control Bar (Y: 34..72)
        // -------------------------------------------------------------
        cairo_set_source_rgba(cr, 0.09, 0.10, 0.12, 1.0);
        cairo_rectangle(cr, 0, 34, windowWidth_, 38);
        cairo_fill(cr);

        cairo_set_source_rgba(cr, 0.18, 0.20, 0.24, 1.0);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, 0, 34.5);
        cairo_line_to(cr, windowWidth_, 34.5);
        cairo_stroke(cr);

        cairo_move_to(cr, 0, 71.5);
        cairo_line_to(cr, windowWidth_, 71.5);
        cairo_stroke(cr);

        // Tier 2 Left: WBS Identity & Current Module Title
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 13.5);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
        cairo_move_to(cr, 16.0f, 57.0f);
        cairo_show_text(cr, "WARD-BECK SYSTEMS");

        cairo_set_source_rgba(cr, 0.40, 0.42, 0.46, 1.0);
        cairo_move_to(cr, 168.0f, 57.0f);
        cairo_show_text(cr, "|");

        cairo_set_source_rgba(cr, 0.88, 0.90, 0.94, 1.0);
        cairo_move_to(cr, 180.0f, 57.0f);
        std::string modLabel = guiModel_.modelCode + "  -  " + guiModel_.title;
        cairo_show_text(cr, modLabel.c_str());

        // Tier 2 Right Buttons Layout (Right-aligned)
        const int btnToneW = 105;
        const int btnToneX = windowWidth_ - btnToneW - 12;
        const int btnAudioW = 95;
        const int btnAudioX = btnToneX - btnAudioW - 8;
        const int btnFsW = 110;
        const int btnFsX = btnAudioX - btnFsW - 8;
        const int btnRackW = 115;
        const int btnRackX = btnFsX - btnRackW - 8;
        const int btnWebW = 185;
        const int btnWebX = btnRackX - btnWebW - 8;

        // 1. Web Console URL Button
        cairo_set_source_rgba(cr, 0.08, 0.10, 0.12, 1.0);
        cairo_rectangle(cr, btnWebX, 41, btnWebW, 24);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 0.75);
        cairo_rectangle(cr, btnWebX + 0.5, 41.5, btnWebW - 1, 23);
        cairo_stroke(cr);

        cairo_arc(cr, btnWebX + 10.0f, 53.0f, 3.2, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.0, 0.95, 0.45, 1.0);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.5);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0);
        cairo_move_to(cr, btnWebX + 18.0f, 56.5f);
        std::string topWebTxt = "WEB: 127.0.0.1:8030";
        std::string slug = guiModel_.modelCode;
        std::transform(slug.begin(), slug.end(), slug.begin(), [](unsigned char c){ return std::tolower(c); });
        if (slug.rfind("wbs_", 0) == 0) slug = slug.substr(4);
        if (!slug.empty()) topWebTxt += "/" + slug;
        cairo_show_text(cr, topWebTxt.c_str());

        // 2. Solo / Rack Mode Button
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);
        if (rackMode_) {
            cairo_set_source_rgba(cr, 0.14, 0.45, 0.22, 1.0);
        } else {
            cairo_set_source_rgba(cr, 0.22, 0.20, 0.20, 1.0);
        }
        cairo_rectangle(cr, btnRackX, 41, btnRackW, 24);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, rackMode_ ? 0.30 : 0.40, rackMode_ ? 0.80 : 0.35, rackMode_ ? 0.45 : 0.35, 1.0);
        cairo_rectangle(cr, btnRackX + 0.5, 41.5, btnRackW - 1, 23);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        const char* rackTxt = rackMode_ ? "RACK: ALL ON" : "SOLO ACTIVE";
        cairo_text_extents_t rackExt;
        cairo_text_extents(cr, rackTxt, &rackExt);
        cairo_move_to(cr, btnRackX + (btnRackW - static_cast<float>(rackExt.width)) * 0.5f - static_cast<float>(rackExt.x_bearing), 57.0f);
        cairo_show_text(cr, rackTxt);

        // 3. Fullscreen Button [ ⛶ FULLSCREEN ]
        if (isFullscreen_) {
            cairo_set_source_rgba(cr, 0.20, 0.32, 0.48, 1.0);
        } else {
            cairo_set_source_rgba(cr, 0.14, 0.16, 0.20, 1.0);
        }
        cairo_rectangle(cr, btnFsX, 41, btnFsW, 24);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.40, 0.60, 0.85, 0.8);
        cairo_rectangle(cr, btnFsX + 0.5, 41.5, btnFsW - 1, 23);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.90, 0.92, 0.96, 1.0);
        const char* fsTxt = isFullscreen_ ? "⛶ WINDOWED" : "⛶ FULLSCREEN";
        cairo_text_extents_t fsExt;
        cairo_text_extents(cr, fsTxt, &fsExt);
        cairo_move_to(cr, btnFsX + (btnFsW - static_cast<float>(fsExt.width)) * 0.5f - static_cast<float>(fsExt.x_bearing), 57.0f);
        cairo_show_text(cr, fsTxt);

        // 4. Audio Input Settings Button [ ⚙ AUDIO ]
        if (showAudioSettings_) {
            cairo_set_source_rgba(cr, 0.60, 0.45, 0.12, 1.0);
        } else {
            cairo_set_source_rgba(cr, 0.16, 0.18, 0.22, 1.0);
        }
        cairo_rectangle(cr, btnAudioX, 41, btnAudioW, 24);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 0.85);
        cairo_rectangle(cr, btnAudioX + 0.5, 41.5, btnAudioW - 1, 23);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        const char* audioTxt = "⚙ AUDIO";
        cairo_text_extents_t audioExt;
        cairo_text_extents(cr, audioTxt, &audioExt);
        cairo_move_to(cr, btnAudioX + (btnAudioW - static_cast<float>(audioExt.width)) * 0.5f - static_cast<float>(audioExt.x_bearing), 57.0f);
        cairo_show_text(cr, audioTxt);

        // 5. Test Tone / Mic Source Button
        const int curSrc = audio_.inputSource.load(std::memory_order_relaxed);
        const bool toneActive = (curSrc != 0);
        if (toneActive) {
            cairo_set_source_rgba(cr, 0.78, 0.38, 0.10, 1.0);
        } else {
            cairo_set_source_rgba(cr, 0.18, 0.22, 0.18, 1.0);
        }
        cairo_rectangle(cr, btnToneX, 41, btnToneW, 24);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, toneActive ? 0.95 : 0.30, toneActive ? 0.55 : 0.38, toneActive ? 0.20 : 0.30, 1.0);
        cairo_rectangle(cr, btnToneX + 0.5, 41.5, btnToneW - 1, 23);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        const char* toneTxt = (curSrc == 0) ? "🎙 MIC IN" : (curSrc == 4 ? "PINK NOISE" : "TEST TONE");
        cairo_text_extents_t toneExt;
        cairo_text_extents(cr, toneTxt, &toneExt);
        cairo_move_to(cr, btnToneX + (btnToneW - static_cast<float>(toneExt.width)) * 0.5f - static_cast<float>(toneExt.x_bearing), 57.0f);
        cairo_show_text(cr, toneTxt);

        // -------------------------------------------------------------
        // VIEWPORT SCALING & CHASSIS RENDERING (Offset Y by kHeaderH)
        // -------------------------------------------------------------
        const float availW = static_cast<float>(windowWidth_);
        const float availH = static_cast<float>(windowHeight_ - kHeaderH);
        const float modW = guiModel_.width;
        const float modH = guiModel_.height;
        const float scale = std::min(availW / modW, availH / modH);
        const float renderW = modW * scale;
        const float renderH = modH * scale;
        const float offsetX = (availW - renderW) * 0.5f;
        const float offsetY = (availH - renderH) * 0.5f;

        // Viewport Background: Studio Matte Black/Charcoal with subtle rack guides
        cairo_set_source_rgba(cr, 0.06, 0.07, 0.08, 1.0);
        cairo_rectangle(cr, 0, kHeaderH, windowWidth_, windowHeight_ - kHeaderH);
        cairo_fill(cr);

        if (offsetX > 20.0f) {
            cairo_set_source_rgba(cr, 0.12, 0.13, 0.16, 1.0);
            cairo_rectangle(cr, offsetX - 18.0f, kHeaderH, 16.0f, windowHeight_ - kHeaderH);
            cairo_rectangle(cr, offsetX + renderW + 2.0f, kHeaderH, 16.0f, windowHeight_ - kHeaderH);
            cairo_fill(cr);
        }

        // Transformed Cairo Context: Module space [0..modW, 0..modH]
        cairo_save(cr);
        cairo_translate(cr, offsetX, kHeaderH + offsetY);
        cairo_scale(cr, scale, scale);

        wbs::gui::SharedGraphicsCore::drawConsoleChassis(
            cr,
            modW,
            modH,
            guiModel_.title.c_str(),
            guiModel_.subtitle.c_str(),
            guiModel_.modelCode.c_str(),
            guiModel_.theme,
            guiModel_.isBottomScrewPushed,
            guiModel_.showSignalPath
        );

        const bool isPod22Render = (guiModel_.moduleIndex == 8 || guiModel_.modelCode == "POD22A" || guiModel_.modelCode == "POD22");
        const bool isCustomFullPanel = isPod22Render || (guiModel_.modelCode == "M405D") || (guiModel_.modelCode == "R257");

        // Knobs (Custom full panels draw their own authentic knobs)
        if (!isCustomFullPanel || guiModel_.isConfigOpen) {
            for (size_t i = 0; i < guiModel_.knobs.size(); ++i) {
                auto& k = guiModel_.knobs[i];
                if (pluginInstance_) {
                    double v = 0.0;
                    if (pluginInstance_->paramsGetValue(k.paramId, &v)) k.currentVal = v;
                }
                wbs::gui::SharedGraphicsCore::drawKnob(cr, k, false, static_cast<int>(i) == activeKnob_, guiModel_.theme);
            }
        }

        // Buttons (Custom full panels draw their own authentic buttons)
        if (!isCustomFullPanel || guiModel_.isConfigOpen) {
            for (auto& b : guiModel_.buttons) {
                if (pluginInstance_) {
                    double v = 0.0;
                    if (pluginInstance_->paramsGetValue(b.paramId, &v)) b.state = (v >= 0.5);
                }
                wbs::gui::SharedGraphicsCore::drawButton(cr, b, false, guiModel_.theme);
            }
        }

        // Penny & Giles Console Faders
        for (size_t i = 0; i < guiModel_.faders.size(); ++i) {
            auto& fader = guiModel_.faders[i];
            if (pluginInstance_) {
                double curVal = 0.0;
                if (pluginInstance_->paramsGetValue(fader.paramId, &curVal)) {
                    fader.currentVal = curVal;
                }
            }
            const bool isDragging = (static_cast<int>(i) == activeFader_);
            wbs::gui::SharedGraphicsCore::drawFader(cr, fader, false, isDragging, guiModel_.theme);
        }

        // Live Audio Meters (POD22 Bargraphs)
        const float pkL = audio_.peakMeterL.load(std::memory_order_relaxed);
        const float pkR = audio_.peakMeterR.load(std::memory_order_relaxed);
        const float dbL = (pkL > 0.0001f) ? (20.0f * std::log10(pkL)) : -60.0f;
        const float dbR = (pkR > 0.0001f) ? (20.0f * std::log10(pkR)) : -60.0f;

        if (guiModel_.hasMeters) {
            if (isPod22Render) {
                float vu64[64] = { 0 };
                float ppm64[64] = { 0 };
                float peak64[64] = { 0 };
                bool sticky64[64] = { false };

                vu64[0] = dbL;
                vu64[1] = dbR;
                ppm64[0] = dbL + 3.0f;
                ppm64[1] = dbR + 3.0f;
                peak64[0] = dbL + 5.0f;
                peak64[1] = dbR + 5.0f;
                sticky64[0] = (pkL > 0.98f);
                sticky64[1] = (pkR > 0.98f);

                vu64[2] = 0.5f * (dbL + dbR) - 1.5f; // C
                vu64[3] = std::max(dbL, dbR) - 4.0f;  // LFE
                vu64[4] = dbL - 2.5f;                 // Ls
                vu64[5] = dbR - 2.5f;                 // Rs
                for (int ch = 2; ch < 6; ++ch) {
                    ppm64[ch] = vu64[ch] + 3.0f;
                    peak64[ch] = vu64[ch] + 5.0f;
                }

                for (int ch = 6; ch < 64; ++ch) {
                    const float spread = std::sin(static_cast<float>(ch) * 0.42f);
                    const float baseDb = 0.5f * (dbL + dbR) + spread * 8.0f - (ch % 7) * 2.5f;
                    vu64[ch] = std::clamp(baseDb, -54.0f, 4.0f);
                    ppm64[ch] = vu64[ch] + 3.0f;
                    peak64[ch] = vu64[ch] + 5.0f;
                    sticky64[ch] = (vu64[ch] >= 0.0f);
                }

                wbs::gui::SharedGraphicsCore::drawPod22Panel(
                    cr, modW, modH, guiModel_.podChannelMode, guiModel_.isConfigOpen,
                    vu64, ppm64, peak64, sticky64, 0.92f, guiModel_, guiModel_.theme
                );
            } else {
                int vuL = std::clamp(static_cast<int>(pkL * 56.0f), 0, 56);
                int vuR = std::clamp(static_cast<int>(pkR * 56.0f), 0, 56);
                wbs::gui::SharedGraphicsCore::drawMeter57(
                    cr, guiModel_.vuMeterRect.x, guiModel_.vuMeterRect.y,
                    guiModel_.vuMeterRect.w, guiModel_.vuMeterRect.h,
                    vuL, vuL + 2, vuL + 5, pkL > 0.98f,
                    guiModel_.theme
                );
                wbs::gui::SharedGraphicsCore::drawMeter57(
                    cr, guiModel_.ppmMeterRect.x, guiModel_.ppmMeterRect.y,
                    guiModel_.ppmMeterRect.w, guiModel_.ppmMeterRect.h,
                    vuR, vuR + 2, vuR + 5, pkR > 0.98f,
                    guiModel_.theme
                );
                wbs::gui::SharedGraphicsCore::drawCorrelationBar(
                    cr, guiModel_.correlationRect.x, guiModel_.correlationRect.y,
                    guiModel_.correlationRect.w, guiModel_.correlationRect.h,
                    3,
                    guiModel_.theme
                );
            }
        }

        // Dual Vertical Edgewise Meters (Compressors, Limiters, Gates)
        if (guiModel_.hasEdgewiseMeters) {
            const float pkMax = std::max(pkL, pkR);
            const float compDip = std::clamp(pkMax * 0.35f, 0.0f, 0.8f);
            const float grNeedle = 1.0f - compDip;
            const float outNeedle = std::clamp((pkMax > 0.001f) ? ((20.0f * std::log10(pkMax) + 20.0f) / 23.0f) : 0.0f, 0.0f, 1.0f);

            wbs::gui::SharedGraphicsCore::drawVerticalEdgewiseMeter(
                cr,
                guiModel_.edgewiseMeter1Rect.x, guiModel_.edgewiseMeter1Rect.y,
                guiModel_.edgewiseMeter1Rect.w, guiModel_.edgewiseMeter1Rect.h,
                grNeedle,
                guiModel_.edgewiseMeter1Label.c_str(),
                guiModel_.theme
            );
            wbs::gui::SharedGraphicsCore::drawVerticalEdgewiseMeter(
                cr,
                guiModel_.edgewiseMeter2Rect.x, guiModel_.edgewiseMeter2Rect.y,
                guiModel_.edgewiseMeter2Rect.w, guiModel_.edgewiseMeter2Rect.h,
                outNeedle,
                guiModel_.edgewiseMeter2Label.c_str(),
                guiModel_.theme
            );
        }

        // XTM-4 Extended Range Test Meter Panel
        if (guiModel_.modelCode == "XTM4") {
            const float vuL_norm = std::clamp((pkL > 0.001f) ? ((20.0f * std::log10(pkL) + 20.0f) / 23.0f) : 0.0f, 0.0f, 1.0f);
            const float vuR_norm = std::clamp((pkR > 0.001f) ? ((20.0f * std::log10(pkR) + 20.0f) / 23.0f) : 0.0f, 0.0f, 1.0f);
            const float rangeL = std::clamp(0.5f + (vuL_norm - 0.5f) * 0.8f, 0.0f, 1.0f);
            const float rangeR = std::clamp(0.5f + (vuR_norm - 0.5f) * 0.8f, 0.0f, 1.0f);
            const float corr = 0.90f;

            wbs::gui::SharedGraphicsCore::drawXtm4Panel(
                cr,
                guiModel_.width,
                guiModel_.height,
                vuL_norm,
                rangeL,
                vuR_norm,
                rangeR,
                corr,
                "A1   +4",
                guiModel_.theme
            );
        }

        // XTM 5.1 Precision Surround Test Meter Panel (6 Discrete Needles)
        if (guiModel_.modelCode == "XTM51") {
            const float vuL_norm   = std::clamp((pkL > 0.001f) ? ((20.0f * std::log10(pkL) + 20.0f) / 23.0f) : 0.0f, 0.0f, 1.0f);
            const float vuR_norm   = std::clamp((pkR > 0.001f) ? ((20.0f * std::log10(pkR) + 20.0f) / 23.0f) : 0.0f, 0.0f, 1.0f);
            const float vuC_norm   = std::clamp(vuL_norm * 0.96f + 0.04f, 0.0f, 1.0f);
            const float vuLfe_norm = std::clamp(vuL_norm * 0.84f + 0.06f, 0.0f, 1.0f);
            const float vuLs_norm  = std::clamp(vuL_norm * 0.72f + 0.03f, 0.0f, 1.0f);
            const float vuRs_norm  = std::clamp(vuR_norm * 0.70f + 0.02f, 0.0f, 1.0f);
            const float corr = 0.92f;

            wbs::gui::SharedGraphicsCore::drawXtm51Panel(
                cr,
                guiModel_.width,
                guiModel_.height,
                vuL_norm,
                vuR_norm,
                vuC_norm,
                vuLfe_norm,
                vuLs_norm,
                vuRs_norm,
                corr,
                "5.1  +4",
                guiModel_.theme
            );
        }

        // XTM-32 Precision Matrix Meter Bridge
        if (guiModel_.modelCode == "XTM32") {
            auto* proc = pluginInstance_ ? static_cast<wbs::xtm32::XTM32PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            if (proc) {
                wbs::gui::SharedGraphicsCore::drawXtmMatrixPanel(
                    cr, guiModel_.width, guiModel_.height, proc->getMatrixState(),
                    guiModel_.title.c_str(), guiModel_.modelCode.c_str(), guiModel_.theme
                );
            } else {
                wbs::xtm_matrix::XtmMatrixState dummy(32);
                wbs::gui::SharedGraphicsCore::drawXtmMatrixPanel(
                    cr, guiModel_.width, guiModel_.height, dummy,
                    guiModel_.title.c_str(), guiModel_.modelCode.c_str(), guiModel_.theme
                );
            }
        }

        // XTM-64 High-Density Matrix Meter Bridge
        if (guiModel_.modelCode == "XTM64") {
            auto* proc = pluginInstance_ ? static_cast<wbs::xtm64::XTM64PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            if (proc) {
                wbs::gui::SharedGraphicsCore::drawXtmMatrixPanel(
                    cr, guiModel_.width, guiModel_.height, proc->getMatrixState(),
                    guiModel_.title.c_str(), guiModel_.modelCode.c_str(), guiModel_.theme
                );
            } else {
                wbs::xtm_matrix::XtmMatrixState dummy(64);
                wbs::gui::SharedGraphicsCore::drawXtmMatrixPanel(
                    cr, guiModel_.width, guiModel_.height, dummy,
                    guiModel_.title.c_str(), guiModel_.modelCode.c_str(), guiModel_.theme
                );
            }
        }

        // M466 Broadcast Compressor / Limiter (matching R002 - M466.jpg)
        if (guiModel_.modelCode == "M466") {
            auto* proc = pluginInstance_ ? static_cast<wbs::m466::M466PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            double limThld = 10.0, compThld = -10.0, sensDb = 0.0, limRls = 0.5, dsFreq = 3500.0, compSlope = 2.0, compRls = 1.0;
            double limIn = 1.0, dsIn = 0.0, grVuMode = 0.0, compIn = 1.0, insIn = 1.0;
            if (pluginInstance_) {
                pluginInstance_->paramsGetValue(0, &limThld);
                pluginInstance_->paramsGetValue(1, &compThld);
                pluginInstance_->paramsGetValue(2, &sensDb);
                pluginInstance_->paramsGetValue(3, &limRls);
                pluginInstance_->paramsGetValue(4, &dsFreq);
                pluginInstance_->paramsGetValue(5, &compSlope);
                pluginInstance_->paramsGetValue(6, &compRls);
                pluginInstance_->paramsGetValue(7, &limIn);
                pluginInstance_->paramsGetValue(8, &dsIn);
                pluginInstance_->paramsGetValue(9, &grVuMode);
                pluginInstance_->paramsGetValue(10, &compIn);
                pluginInstance_->paramsGetValue(11, &insIn);
            }
            wbs::gui::SharedGraphicsCore::drawM466Panel(
                cr, guiModel_.width, guiModel_.height,
                static_cast<float>(limThld), static_cast<float>(sensDb), static_cast<float>(limRls),
                static_cast<float>(dsFreq), static_cast<float>(compThld), static_cast<float>(compSlope), static_cast<float>(compRls),
                limIn >= 0.5, dsIn >= 0.5, grVuMode >= 0.5, compIn >= 0.5, insIn >= 0.5,
                proc ? proc->getLed6Active() : false,
                proc ? proc->getLed12Active() : false,
                proc ? proc->getTotalGainReductionDb() : 0.0f,
                guiModel_.theme
            );
        }

        // M468 Precision De-Esser
        if (guiModel_.modelCode == "M468") {
            auto* proc = pluginInstance_ ? static_cast<wbs::m468::M468PluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            double dsFreq = 5000.0, filterQ = 1.5, thresholdDb = -12.0, depthDb = 8.0, releaseSec = 0.08;
            double dsIn = 1.0, listenMode = 0.0, isSplitBand = 0.0, insIn = 1.0;
            if (pluginInstance_) {
                pluginInstance_->paramsGetValue(0, &dsFreq);
                pluginInstance_->paramsGetValue(1, &filterQ);
                pluginInstance_->paramsGetValue(2, &thresholdDb);
                pluginInstance_->paramsGetValue(3, &depthDb);
                pluginInstance_->paramsGetValue(4, &releaseSec);
                pluginInstance_->paramsGetValue(5, &dsIn);
                pluginInstance_->paramsGetValue(6, &listenMode);
                pluginInstance_->paramsGetValue(7, &isSplitBand);
                pluginInstance_->paramsGetValue(8, &insIn);
            }
            wbs::gui::SharedGraphicsCore::drawM468Panel(
                cr, guiModel_.width, guiModel_.height,
                static_cast<float>(dsFreq), static_cast<float>(thresholdDb), static_cast<float>(depthDb),
                static_cast<float>(filterQ), static_cast<float>(releaseSec),
                dsIn >= 0.5, listenMode >= 0.5, isSplitBand >= 0.5, insIn >= 0.5,
                proc ? proc->isSibilanceDetected() : false,
                proc ? proc->getGainReductionDb() : 0.0f,
                guiModel_.theme
            );
        }

        // M405D Extended Range VU & PPM Meter
        if (guiModel_.modelCode == "M405D") {
            auto* proc = pluginInstance_ ? static_cast<wbs::m405d::M405DPluginProcessor*>(pluginInstance_->getProcessor()) : nullptr;
            float vuNorm = proc ? proc->getVuNorm() : std::clamp((pkL > 0.0001f) ? ((20.0f * std::log10(pkL) + 20.0f) / 23.0f) : 0.0f, 0.0f, 1.0f);
            float ppmNorm = proc ? proc->getPpmNorm() : std::clamp((pkR > 0.0001f) ? ((20.0f * std::log10(pkR) + 12.0f) / 24.0f) : 0.5f, 0.0f, 1.0f);
            float rangeDbm = proc ? proc->getRangeDbm() : 0.0f;
            int inputSel = proc ? static_cast<int>(proc->getInputSource()) : 0;
            int inputZ = proc ? static_cast<int>(proc->getImpedance()) : 0;
            bool hpFilter = proc ? proc->getHpFilter() : false;
            float hdstVol = proc ? proc->getHeadsetGainDb() : 0.0f;

            if (pluginInstance_) {
                double rVal = 0.0, sVal = 0.0, zVal = 0.0, hpVal = 0.0, hVol = 0.0;
                if (pluginInstance_->paramsGetValue(0, &rVal)) rangeDbm = static_cast<float>(rVal);
                if (pluginInstance_->paramsGetValue(1, &sVal)) inputSel = static_cast<int>(std::round(sVal));
                if (pluginInstance_->paramsGetValue(2, &zVal)) inputZ = static_cast<int>(std::round(zVal));
                if (pluginInstance_->paramsGetValue(3, &hpVal)) hpFilter = (hpVal >= 0.5);
                if (pluginInstance_->paramsGetValue(4, &hVol)) hdstVol = static_cast<float>(hVol);
            }

            wbs::gui::SharedGraphicsCore::drawM405DPanel(
                cr, guiModel_.width, guiModel_.height,
                vuNorm, ppmNorm, rangeDbm, inputSel, inputZ, hpFilter, hdstVol,
                guiModel_.theme
            );
        }

        // Intercom Controls (M7880)
        if (guiModel_.isIntercomStation) {
            wbs::gui::SharedGraphicsCore::drawGooseneckConnector(
                cr, guiModel_.gooseneckRect, false, guiModel_.theme
            );
            wbs::gui::SharedGraphicsCore::drawSpeakerGrille(
                cr, guiModel_.speakerGrilleRect, guiModel_.theme
            );
            float duckDb = 0.0f;
            if (pluginInstance_) {
                double dd = 0.0;
                if (pluginInstance_->paramsGetValue(3, &dd)) duckDb = static_cast<float>(dd);
            }
            wbs::gui::SharedGraphicsCore::drawDuckingMeter(
                cr, guiModel_.duckingMeterRect, duckDb, guiModel_.theme
            );

            for (auto& key : guiModel_.intercomKeys) {
                if (pluginInstance_) {
                    double talkVal = 0.0, listenVal = 0.0;
                    if (pluginInstance_->paramsGetValue(13 + key.keyIndex, &talkVal)) {
                        key.talkActive = (talkVal >= 0.5);
                        key.redTally = key.talkActive;
                    }
                    if (pluginInstance_->paramsGetValue(23 + key.keyIndex, &listenVal)) {
                        key.listenActive = (listenVal >= 0.5);
                        key.greenTally = key.listenActive;
                    }
                }
                wbs::gui::SharedGraphicsCore::drawIntercomKey(cr, key, guiModel_.theme);
            }
        }

        // Aesthetic Theme Toggle and Web Badge for standard modules (custom panels draw their own)
        if (!isCustomFullPanel) {
            // Aesthetic Theme Toggle ([ 📷 REAL | 📐 CAD ])
            wbs::gui::SharedGraphicsCore::drawThemeToggle(
                cr,
                guiModel_.themeToggleRect,
                guiModel_.theme
            );

            // Web Remote Console URL Badge ([ 🟢 WEB: 127.0.0.1:8030/<slug> ])
            wbs::gui::SharedGraphicsCore::drawWebRemoteBadge(
                cr,
                guiModel_.webRemoteRect,
                guiModel_.theme,
                guiModel_.modelCode
            );
        }

        // Interactive Signal Path Architecture (Displayed when user pushes the bottom screw)
        if (guiModel_.showSignalPath) {
            wbs::gui::SharedGraphicsCore::drawSignalPath(
                cr,
                modW,
                modH,
                guiModel_.circuitDiagram,
                animPulse_,
                guiModel_.theme
            );
        }

        cairo_restore(cr);

        // Draw Interactive Audio Settings HUD Modal on top if open
        if (showAudioSettings_) {
            drawAudioSettingsHud(cr);
        }

        // Flush backbuffer drawing
        cairo_surface_flush(backbuffer_);

        // Double-buffer presentation: atomically blit complete backbuffer to window surface
        cairo_set_source_surface(cr_, backbuffer_, 0, 0);
        cairo_paint(cr_);
        cairo_surface_flush(surface_);
        XFlush(display_);
    }

    uint32_t currentModuleIndex_{ 0 };
    std::string alsaDeviceName_{ "default" };

    Display* display_{ nullptr };
    Window window_{ 0 };
    Atom wmDelete_{ 0 };
    cairo_surface_t* surface_{ nullptr };
    cairo_t* cr_{ nullptr };
    cairo_surface_t* backbuffer_{ nullptr };
    cairo_t* backbufferCr_{ nullptr };

    int windowWidth_{ 980 };
    int windowHeight_{ 740 };
    bool isAppRunning_{ true };
    bool isFullscreen_{ false };
    bool showAudioSettings_{ false };
    int activeHudSlider_{ -1 };

    wbs::gui::PluginGuiModel guiModel_;
    std::vector<std::unique_ptr<wbs::clap::ClapPluginInstance>> plugins_;
    wbs::clap::ClapPluginInstance* pluginInstance_{ nullptr };
    bool rackMode_{ true };
    std::mutex pluginMutex_;

    AudioEngine audio_;

    int activeKnob_{ -1 };
    int activeFader_{ -1 };
    float dragStartY_{ 0.0f };
    double dragStartVal_{ 0.0 };
    float animPulse_{ 0.0f };
};

int main(int argc, char* argv[]) {
    uint32_t initialMod = 0;
    std::string alsaDev = "default";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--module" && i + 1 < argc) {
            std::string modStr = argv[++i];
            int idx = wbs::clap::findModuleIndexById(modStr.c_str());
            if (idx >= 0) {
                initialMod = static_cast<uint32_t>(idx);
            } else {
                try { initialMod = std::stoi(modStr); } catch (...) {}
            }
        } else if (arg == "--device" && i + 1 < argc) {
            alsaDev = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Ward-Beck Systems: Standalone Audio Processor\n";
            std::cout << "Usage: ./wbs_standalone [--module <0-9|id>] [--device <alsa_pcm_device>]\n";
            std::cout << "Modules:\n";
            for (uint32_t m = 0; m < wbs::clap::getModuleCount(); ++m) {
                const auto* d = wbs::clap::getDescriptor(m);
                std::cout << "  " << m << ": " << d->name << " (" << d->id << ")\n";
            }
            return 0;
        }
    }

    WbsStandaloneApp app(initialMod, alsaDev);
    if (!app.init()) {
        return 1;
    }
    app.run();
    return 0;
}
