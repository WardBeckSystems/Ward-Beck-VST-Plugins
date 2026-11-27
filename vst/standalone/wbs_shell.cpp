#include "../core/SharedPluginFrame.hpp"
#include "../clap_wrapper/ClapPluginAdapter.hpp"
#include "../clap_wrapper/ClapModuleRegistry.hpp"

#include <alsa/asoundlib.h>

#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <string>
#include <memory>
#include <atomic>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <csignal>
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/ioctl.h>

namespace wbs::shell {

// ANSI Color Codes
namespace color {
    constexpr const char* Reset       = "\033[0m";
    constexpr const char* Bold        = "\033[1m";
    constexpr const char* Dim         = "\033[2m";
    constexpr const char* Red         = "\033[31m";
    constexpr const char* Green       = "\033[32m";
    constexpr const char* Yellow      = "\033[33m";
    constexpr const char* Blue        = "\033[34m";
    constexpr const char* Magenta     = "\033[35m";
    constexpr const char* Cyan        = "\033[36m";
    constexpr const char* White       = "\033[37m";
    constexpr const char* BrightGreen = "\033[92m";
    constexpr const char* BrightYellow= "\033[93m";
    constexpr const char* BrightRed   = "\033[91m";
    constexpr const char* BrightCyan  = "\033[96m";
    constexpr const char* BgBlue      = "\033[44m";
    constexpr const char* ClearScreen = "\033[2J\033[H";
}

enum class GeneratorType {
    Sine,
    PinkNoise,
    WhiteNoise
};

struct DeviceInfo {
    std::string name;
    std::string desc;
    std::string ioid; // "Input", "Output", or "Duplex"
};

// Enumerate available ALSA soundcard devices
inline std::vector<DeviceInfo> enumerateAlsaDevices() {
    std::vector<DeviceInfo> devices;
    void** hints = nullptr;
    if (snd_device_name_hint(-1, "pcm", &hints) == 0) {
        for (void** n = hints; *n; ++n) {
            char* name = snd_device_name_get_hint(*n, "NAME");
            char* desc = snd_device_name_get_hint(*n, "DESC");
            char* ioid = snd_device_name_get_hint(*n, "IOID");
            if (name) {
                DeviceInfo info;
                info.name = name;
                if (desc) {
                    std::string d = desc;
                    std::replace(d.begin(), d.end(), '\n', ' ');
                    info.desc = d;
                } else {
                    info.desc = "Standard PCM Device";
                }
                info.ioid = ioid ? ioid : "Duplex";
                devices.push_back(info);
                free(name);
            }
            if (desc) free(desc);
            if (ioid) free(ioid);
        }
        snd_device_name_free_hint(hints);
    }
    return devices;
}

// Terminal raw mode helper for non-blocking interactive metering
class TerminalRawMode {
public:
    TerminalRawMode() {
        if (isatty(STDIN_FILENO)) {
            tcgetattr(STDIN_FILENO, &origTermios_);
            termios raw = origTermios_;
            raw.c_lflag &= ~(ECHO | ICANON);
            raw.c_cc[VMIN] = 0;
            raw.c_cc[VTIME] = 0;
            tcsetattr(STDIN_FILENO, TCSANOW, &raw);
            active_ = true;
        }
    }

    ~TerminalRawMode() {
        restore();
    }

    void restore() {
        if (active_) {
            tcsetattr(STDIN_FILENO, TCSANOW, &origTermios_);
            active_ = false;
        }
    }

    static int readKey() {
        char ch = 0;
        if (read(STDIN_FILENO, &ch, 1) == 1) {
            return static_cast<unsigned char>(ch);
        }
        return -1;
    }

private:
    struct termios origTermios_{};
    bool active_{ false };
};

// Rack slot holding one Ward-Beck CLAP plugin instance
struct RackSlot {
    uint32_t index{ 0 };
    std::string id;
    std::string name;
    std::unique_ptr<wbs::clap::ClapPluginInstance> instance;
    std::atomic<bool> enabled{ true };
    std::atomic<float> peakOutL{ 0.0f };
    std::atomic<float> peakOutR{ 0.0f };

    RackSlot() = default;
    RackSlot(uint32_t idx, std::string i, std::string n, std::unique_ptr<wbs::clap::ClapPluginInstance> inst, bool en)
        : index(idx), id(std::move(i)), name(std::move(n)), instance(std::move(inst)), enabled(en) {}
};

class AudioEngine {
public:
    AudioEngine() = default;
    ~AudioEngine() { stop(); }

    bool configure(const std::string& captureDev, const std::string& playbackDev,
                   unsigned int sampleRate, size_t bufferSize) {
        captureDevName_ = captureDev;
        playbackDevName_ = playbackDev;
        sampleRate_ = sampleRate;
        bufferSize_ = bufferSize;
        return true;
    }

    bool initRack(bool startAllActive = true) {
        std::lock_guard<std::mutex> lock(rackMutex_);
        rack_.clear();

        const uint32_t moduleCount = wbs::clap::getModuleCount();
        rack_.reserve(moduleCount);

        for (uint32_t i = 0; i < moduleCount; ++i) {
            const auto* desc = wbs::clap::getDescriptor(i);
            if (!desc) continue;

            std::string id = desc->id ? desc->id : ("module_" + std::to_string(i));
            std::string name = desc->name ? desc->name : ("Module " + std::to_string(i));

            auto inst = std::unique_ptr<wbs::clap::ClapPluginInstance>(
                wbs::clap::createPluginInstance(i, nullptr)
            );
            if (inst) {
                inst->init();
                inst->activate(static_cast<double>(sampleRate_), 64, static_cast<uint32_t>(bufferSize_ * 2));
                auto slot = std::make_unique<RackSlot>(i, std::move(id), std::move(name), std::move(inst), startAllActive);
                rack_.push_back(std::move(slot));
            }
        }
        return !rack_.empty();
    }

    bool start() {
        if (isRunning_.load()) return true;

        if (rack_.empty()) {
            if (!initRack(true)) {
                std::cerr << "❌ Failed to initialize DSP Rack.\n";
                return false;
            }
        }

        // 1. Open ALSA Playback
        int err = snd_pcm_open(&pcmOut_, playbackDevName_.c_str(), SND_PCM_STREAM_PLAYBACK, 0);
        if (err < 0) {
            std::cerr << "  ⚠️ Warning: Could not open playback device '" << playbackDevName_
                      << "': " << snd_strerror(err) << ". Trying fallback 'default'...\n";
            err = snd_pcm_open(&pcmOut_, "default", SND_PCM_STREAM_PLAYBACK, 0);
            if (err >= 0) playbackDevName_ = "default";
        }
        if (err >= 0) {
            unsigned int r = sampleRate_;
            err = snd_pcm_set_params(pcmOut_, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                                     2, r, 1, 50000);
            if (err >= 0) {
                hasPlayback_ = true;
                sampleRate_ = r;
            } else {
                std::cerr << "  ❌ Failed to set ALSA playback parameters: " << snd_strerror(err) << "\n";
                snd_pcm_close(pcmOut_);
                pcmOut_ = nullptr;
            }
        } else {
            std::cerr << "  ❌ ALSA Playback unavailable: " << snd_strerror(err) << "\n";
        }

        // 2. Open ALSA Capture
        err = snd_pcm_open(&pcmIn_, captureDevName_.c_str(), SND_PCM_STREAM_CAPTURE, 0);
        if (err < 0) {
            err = snd_pcm_open(&pcmIn_, "default", SND_PCM_STREAM_CAPTURE, 0);
            if (err >= 0) captureDevName_ = "default";
        }
        if (err >= 0) {
            unsigned int r = sampleRate_;
            err = snd_pcm_set_params(pcmIn_, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                                     2, r, 1, 50000);
            if (err >= 0) {
                hasCapture_ = true;
            } else {
                snd_pcm_close(pcmIn_);
                pcmIn_ = nullptr;
                hasCapture_ = false;
            }
        } else {
            hasCapture_ = false;
        }

        if (!hasCapture_) {
            testGenActive_.store(true);
        }

        isRunning_.store(true);
        audioThread_ = std::thread(&AudioEngine::audioProcessLoop, this);
        return true;
    }

    void stop() {
        if (!isRunning_.load()) return;
        isRunning_.store(false);

        if (audioThread_.joinable()) {
            audioThread_.join();
        }

        if (pcmIn_) {
            snd_pcm_drop(pcmIn_);
            snd_pcm_close(pcmIn_);
            pcmIn_ = nullptr;
        }
        if (pcmOut_) {
            snd_pcm_drop(pcmOut_);
            snd_pcm_close(pcmOut_);
            pcmOut_ = nullptr;
        }
        hasPlayback_ = false;
        hasCapture_ = false;
    }

    void restart() {
        stop();
        start();
    }

    // Rack controls
    size_t getRackSize() const { return rack_.size(); }

    bool isSlotEnabled(size_t index) const {
        if (index < rack_.size() && rack_[index]) {
            return rack_[index]->enabled.load(std::memory_order_relaxed);
        }
        return false;
    }

    void setSlotEnabled(size_t index, bool enabled) {
        if (index < rack_.size() && rack_[index]) {
            rack_[index]->enabled.store(enabled, std::memory_order_relaxed);
        }
    }

    void enableAll() {
        for (auto& slot : rack_) {
            if (slot) slot->enabled.store(true, std::memory_order_relaxed);
        }
    }

    void bypassAll() {
        for (auto& slot : rack_) {
            if (slot) slot->enabled.store(false, std::memory_order_relaxed);
        }
    }

    void soloSlot(size_t index) {
        for (size_t i = 0; i < rack_.size(); ++i) {
            if (rack_[i]) {
                rack_[i]->enabled.store(i == index, std::memory_order_relaxed);
            }
        }
    }

    int findSlotIndex(const std::string& query) const {
        try {
            size_t idx = std::stoul(query);
            if (idx < rack_.size()) return static_cast<int>(idx);
        } catch (...) {}

        std::string q = query;
        std::transform(q.begin(), q.end(), q.begin(), ::tolower);

        for (size_t i = 0; i < rack_.size(); ++i) {
            if (!rack_[i]) continue;
            std::string id = rack_[i]->id;
            std::transform(id.begin(), id.end(), id.begin(), ::tolower);
            std::string name = rack_[i]->name;
            std::transform(name.begin(), name.end(), name.begin(), ::tolower);

            if (id.find(q) != std::string::npos || name.find(q) != std::string::npos) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    const RackSlot* getSlot(size_t index) const {
        return (index < rack_.size()) ? rack_[index].get() : nullptr;
    }

    RackSlot* getSlot(size_t index) {
        return (index < rack_.size()) ? rack_[index].get() : nullptr;
    }

    // Audio Engine Getters & Setters
    bool hasCapture() const { return hasCapture_; }
    bool hasPlayback() const { return hasPlayback_; }
    unsigned int getSampleRate() const { return sampleRate_; }
    size_t getBufferSize() const { return bufferSize_; }
    std::string getCaptureDevice() const { return captureDevName_; }
    std::string getPlaybackDevice() const { return playbackDevName_; }
    uint64_t getXruns() const { return xrunCount_.load(std::memory_order_relaxed); }
    float getCpuUsagePercent() const { return cpuUsagePct_.load(std::memory_order_relaxed); }

    void setCaptureDevice(const std::string& dev) { captureDevName_ = dev; }
    void setPlaybackDevice(const std::string& dev) { playbackDevName_ = dev; }
    void setSampleRate(unsigned int rate) { sampleRate_ = rate; }
    void setBufferSize(size_t buf) { bufferSize_ = buf; }

    // Test tone generator
    bool isTestGenActive() const { return testGenActive_.load(); }
    void setTestGenActive(bool active) { testGenActive_.store(active); }
    GeneratorType getGenType() const { return genType_; }
    void setGenType(GeneratorType t) { genType_ = t; }
    float getGenFreq() const { return genFreq_; }
    void setGenFreq(float freq) { genFreq_ = std::clamp(freq, 20.0f, 20000.0f); }
    float getGenLevelDb() const { return genLevelDb_; }
    void setGenLevelDb(float db) { genLevelDb_ = std::clamp(db, -60.0f, 0.0f); }

    // Metering
    float getInPeakL() const { return peakInL_.load(std::memory_order_relaxed); }
    float getInPeakR() const { return peakInR_.load(std::memory_order_relaxed); }
    float getOutPeakL() const { return peakOutL_.load(std::memory_order_relaxed); }
    float getOutPeakR() const { return peakOutR_.load(std::memory_order_relaxed); }

    void setPreGainDb(float db) { preGainLin_.store(std::pow(10.0f, db / 20.0f)); }
    void setPostGainDb(float db) { postGainLin_.store(std::pow(10.0f, db / 20.0f)); }

private:
    void audioProcessLoop() {
        const size_t frames = bufferSize_;
        std::vector<int16_t> inInterleaved(frames * 2, 0);
        std::vector<int16_t> outInterleaved(frames * 2, 0);
        std::vector<float> left(frames, 0.0f);
        std::vector<float> right(frames, 0.0f);

        // Pink noise generator states (Paul Kellet's filter method)
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f, b3 = 0.0f, b4 = 0.0f, b5 = 0.0f, b6 = 0.0f;

        while (isRunning_.load(std::memory_order_relaxed)) {
            const auto tStart = std::chrono::steady_clock::now();
            bool gotLiveSamples = false;

            // 1. Capture live sound card audio
            if (hasCapture_ && pcmIn_ && !testGenActive_.load(std::memory_order_relaxed)) {
                snd_pcm_sframes_t r = snd_pcm_readi(pcmIn_, inInterleaved.data(), frames);
                if (r < 0) {
                    snd_pcm_recover(pcmIn_, static_cast<int>(r), 0);
                    xrunCount_.fetch_add(1, std::memory_order_relaxed);
                } else if (r > 0) {
                    gotLiveSamples = true;
                    for (size_t i = 0; i < static_cast<size_t>(r); ++i) {
                        left[i] = inInterleaved[i * 2 + 0] / 32768.0f;
                        right[i] = inInterleaved[i * 2 + 1] / 32768.0f;
                    }
                    for (size_t i = static_cast<size_t>(r); i < frames; ++i) {
                        left[i] = 0.0f;
                        right[i] = 0.0f;
                    }
                }
            }

            // 2. Fallback to Generator if live audio not captured or generator forced
            if (!gotLiveSamples) {
                const float amp = std::pow(10.0f, genLevelDb_ / 20.0f);
                if (genType_ == GeneratorType::Sine) {
                    const double phaseInc = 2.0 * M_PI * genFreq_ / static_cast<double>(sampleRate_);
                    for (size_t i = 0; i < frames; ++i) {
                        const float s = amp * static_cast<float>(std::sin(genPhase_));
                        genPhase_ += phaseInc;
                        if (genPhase_ > 2.0 * M_PI) genPhase_ -= 2.0 * M_PI;
                        left[i] = s;
                        right[i] = s;
                    }
                } else if (genType_ == GeneratorType::WhiteNoise) {
                    for (size_t i = 0; i < frames; ++i) {
                        float s = amp * (static_cast<float>(std::rand()) / (RAND_MAX * 0.5f) - 1.0f);
                        left[i] = s;
                        right[i] = s;
                    }
                } else if (genType_ == GeneratorType::PinkNoise) {
                    for (size_t i = 0; i < frames; ++i) {
                        float white = static_cast<float>(std::rand()) / (RAND_MAX * 0.5f) - 1.0f;
                        b0 = 0.99886f * b0 + white * 0.0555179f;
                        b1 = 0.99332f * b1 + white * 0.0750759f;
                        b2 = 0.96900f * b2 + white * 0.1538520f;
                        b3 = 0.86650f * b3 + white * 0.3104856f;
                        b4 = 0.55000f * b4 + white * 0.5329522f;
                        b5 = -0.7616f * b5 - white * 0.0168980f;
                        float pink = (b0 + b1 + b2 + b3 + b4 + b5 + b6 + white * 0.5362f) * 0.11f;
                        b6 = white * 0.115926f;
                        float s = amp * pink;
                        left[i] = s;
                        right[i] = s;
                    }
                }
            }

            // Apply Pre-Gain
            const float preGain = preGainLin_.load(std::memory_order_relaxed);
            float inPkL = 0.0f, inPkR = 0.0f;
            for (size_t i = 0; i < frames; ++i) {
                left[i] *= preGain;
                right[i] *= preGain;
                inPkL = std::max(inPkL, std::abs(left[i]));
                inPkR = std::max(inPkR, std::abs(right[i]));
            }
            peakInL_.store(inPkL, std::memory_order_relaxed);
            peakInR_.store(inPkR, std::memory_order_relaxed);

            // 3. Process sequentially through all enabled rack plugins
            {
                std::lock_guard<std::mutex> lock(rackMutex_);
                for (auto& slot : rack_) {
                    if (!slot) continue;
                    if (slot->enabled.load(std::memory_order_relaxed) && slot->instance) {
                        clap_audio_buffer_t audioIn{};
                        float* inPtrs[2] = { left.data(), right.data() };
                        audioIn.data32 = inPtrs;
                        audioIn.channel_count = 2;

                        clap_audio_buffer_t audioOut{};
                        float* outPtrs[2] = { left.data(), right.data() };
                        audioOut.data32 = outPtrs;
                        audioOut.channel_count = 2;

                        clap_process_t proc{};
                        proc.frames_count = static_cast<uint32_t>(frames);
                        proc.audio_inputs = &audioIn;
                        proc.audio_inputs_count = 1;
                        proc.audio_outputs = &audioOut;
                        proc.audio_outputs_count = 1;

                        slot->instance->process(&proc);
                    }

                    // Compute per-slot output peak
                    float sPkL = 0.0f, sPkR = 0.0f;
                    for (size_t i = 0; i < frames; ++i) {
                        sPkL = std::max(sPkL, std::abs(left[i]));
                        sPkR = std::max(sPkR, std::abs(right[i]));
                    }
                    slot->peakOutL.store(sPkL, std::memory_order_relaxed);
                    slot->peakOutR.store(sPkR, std::memory_order_relaxed);
                }
            }

            // Apply Post-Gain & Measure Output Peaks
            const float postGain = postGainLin_.load(std::memory_order_relaxed);
            float outPkL = 0.0f, outPkR = 0.0f;
            for (size_t i = 0; i < frames; ++i) {
                left[i] *= postGain;
                right[i] *= postGain;

                outPkL = std::max(outPkL, std::abs(left[i]));
                outPkR = std::max(outPkR, std::abs(right[i]));

                const float sl = std::clamp(left[i], -1.0f, 1.0f);
                const float sr = std::clamp(right[i], -1.0f, 1.0f);
                outInterleaved[i * 2 + 0] = static_cast<int16_t>(sl * 32767.0f);
                outInterleaved[i * 2 + 1] = static_cast<int16_t>(sr * 32767.0f);
            }
            peakOutL_.store(outPkL, std::memory_order_relaxed);
            peakOutR_.store(outPkR, std::memory_order_relaxed);

            // 4. Playback to ALSA Sound Card
            if (hasPlayback_ && pcmOut_) {
                snd_pcm_sframes_t w = snd_pcm_writei(pcmOut_, outInterleaved.data(), frames);
                if (w < 0) {
                    snd_pcm_recover(pcmOut_, static_cast<int>(w), 0);
                    xrunCount_.fetch_add(1, std::memory_order_relaxed);
                }
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }

            // Compute DSP load %
            const auto tEnd = std::chrono::steady_clock::now();
            const double blockDurationSec = static_cast<double>(frames) / static_cast<double>(sampleRate_);
            const double elapsedSec = std::chrono::duration<double>(tEnd - tStart).count();
            const float cpuUsage = static_cast<float>((elapsedSec / blockDurationSec) * 100.0);
            cpuUsagePct_.store(cpuUsage, std::memory_order_relaxed);
        }
    }

    std::string captureDevName_{ "default" };
    std::string playbackDevName_{ "default" };
    unsigned int sampleRate_{ 48000 };
    size_t bufferSize_{ 256 };

    snd_pcm_t* pcmIn_{ nullptr };
    snd_pcm_t* pcmOut_{ nullptr };
    bool hasCapture_{ false };
    bool hasPlayback_{ false };

    std::atomic<bool> isRunning_{ false };
    std::thread audioThread_;

    std::vector<std::unique_ptr<RackSlot>> rack_;
    mutable std::mutex rackMutex_;

    std::atomic<bool> testGenActive_{ false };
    GeneratorType genType_{ GeneratorType::Sine };
    float genFreq_{ 1000.0f };
    float genLevelDb_{ -18.0f };
    double genPhase_{ 0.0 };

    std::atomic<float> preGainLin_{ 1.0f };
    std::atomic<float> postGainLin_{ 1.0f };

    std::atomic<float> peakInL_{ 0.0f };
    std::atomic<float> peakInR_{ 0.0f };
    std::atomic<float> peakOutL_{ 0.0f };
    std::atomic<float> peakOutR_{ 0.0f };

    std::atomic<uint64_t> xrunCount_{ 0 };
    std::atomic<float> cpuUsagePct_{ 0.0f };
};

// Interactive Terminal Shell Runner
class WbsShellApp {
public:
    WbsShellApp() = default;

    bool init(const std::string& captureDev, const std::string& playbackDev,
              unsigned int sampleRate, size_t bufferSize, bool startAll, bool startGenerator) {
        engine_.configure(captureDev, playbackDev, sampleRate, bufferSize);
        if (!engine_.initRack(startAll)) {
            std::cerr << "❌ Could not initialize Ward-Beck DSP modules.\n";
            return false;
        }
        if (startGenerator) {
            engine_.setTestGenActive(true);
        }
        return engine_.start();
    }

    void runInteractive() {
        printBanner();
        std::cout << color::BrightGreen << "✓ Audio Engine Online.\n" << color::Reset;
        std::cout << "  Type " << color::Bold << "help" << color::Reset 
                  << " for a list of commands, or " << color::Bold << "meter" << color::Reset 
                  << " for real-time live console view.\n\n";

        std::string line;
        while (keepRunning_) {
            std::cout << color::BrightCyan << "wbs-shell> " << color::Reset;
            if (!std::getline(std::cin, line)) {
                break;
            }

            // Trim leading/trailing whitespace
            size_t start = line.find_first_not_of(" \t\r\n");
            if (start == std::string::npos) continue;
            size_t end = line.find_last_not_of(" \t\r\n");
            line = line.substr(start, end - start + 1);

            if (line.empty()) continue;
            executeCommand(line);
        }
        engine_.stop();
        std::cout << "\nWard-Beck Audio Engine stopped. Goodbye.\n";
    }

    void executeCommand(const std::string& cmdLine) {
        std::istringstream iss(cmdLine);
        std::string cmd;
        iss >> cmd;
        std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);

        if (cmd == "help" || cmd == "?") {
            printHelp();
        } else if (cmd == "list" || cmd == "plugins" || cmd == "ls") {
            listPlugins();
        } else if (cmd == "rack" || cmd == "chain") {
            showRackChain();
        } else if (cmd == "status" || cmd == "info") {
            showStatus();
        } else if (cmd == "cards" || cmd == "devices") {
            listDevices();
        } else if (cmd == "all" || cmd == "enable-all") {
            engine_.enableAll();
            std::cout << color::BrightGreen << "✓ All 10 Ward-Beck DSP plugins enabled in audio chain.\n" << color::Reset;
        } else if (cmd == "bypass-all" || cmd == "dry") {
            engine_.bypassAll();
            std::cout << color::Yellow << "⚠️ All plugins bypassed. Clean direct sound card passthrough.\n" << color::Reset;
        } else if (cmd == "enable" || cmd == "on") {
            std::string target;
            iss >> target;
            if (target.empty() || target == "all") {
                engine_.enableAll();
                std::cout << color::BrightGreen << "✓ All plugins enabled.\n" << color::Reset;
            } else {
                int idx = engine_.findSlotIndex(target);
                if (idx >= 0) {
                    engine_.setSlotEnabled(static_cast<size_t>(idx), true);
                    std::cout << color::BrightGreen << "✓ Enabled [" << idx << "] " 
                              << engine_.getSlot(idx)->name << "\n" << color::Reset;
                } else {
                    std::cout << color::BrightRed << "❌ Plugin not found: " << target << color::Reset << "\n";
                }
            }
        } else if (cmd == "bypass" || cmd == "off" || cmd == "disable") {
            std::string target;
            iss >> target;
            if (target.empty() || target == "all") {
                engine_.bypassAll();
                std::cout << color::Yellow << "⚠️ All plugins bypassed.\n" << color::Reset;
            } else {
                int idx = engine_.findSlotIndex(target);
                if (idx >= 0) {
                    engine_.setSlotEnabled(static_cast<size_t>(idx), false);
                    std::cout << color::Yellow << "⚠️ Bypassed [" << idx << "] " 
                              << engine_.getSlot(idx)->name << "\n" << color::Reset;
                } else {
                    std::cout << color::BrightRed << "❌ Plugin not found: " << target << color::Reset << "\n";
                }
            }
        } else if (cmd == "solo") {
            std::string target;
            iss >> target;
            int idx = engine_.findSlotIndex(target);
            if (idx >= 0) {
                engine_.soloSlot(static_cast<size_t>(idx));
                std::cout << color::BrightGreen << "✓ Soloed [" << idx << "] " 
                          << engine_.getSlot(idx)->name << " (all other modules bypassed)\n" << color::Reset;
            } else {
                std::cout << color::BrightRed << "❌ Plugin not found: " << target << color::Reset << "\n";
            }
        } else if (cmd == "select" || cmd == "sel") {
            std::string target;
            iss >> target;
            int idx = engine_.findSlotIndex(target);
            if (idx >= 0) {
                selectedPlugin_ = static_cast<size_t>(idx);
                std::cout << color::BrightCyan << "✓ Selected active plugin: [" << idx << "] " 
                          << engine_.getSlot(idx)->name << color::Reset << "\n";
            } else {
                std::cout << color::BrightRed << "❌ Plugin not found: " << target << color::Reset << "\n";
            }
        } else if (cmd == "params" || cmd == "param") {
            std::string target;
            iss >> target;
            size_t idx = selectedPlugin_;
            if (!target.empty()) {
                int found = engine_.findSlotIndex(target);
                if (found >= 0) idx = static_cast<size_t>(found);
            }
            showParams(idx);
        } else if (cmd == "set") {
            std::string paramTarget;
            double val = 0.0;
            if (iss >> paramTarget >> val) {
                setParamValue(selectedPlugin_, paramTarget, val);
            } else {
                std::cout << "Usage: set <param_id|name> <value>\n";
            }
        } else if (cmd == "get") {
            std::string paramTarget;
            if (iss >> paramTarget) {
                getParamValue(selectedPlugin_, paramTarget);
            } else {
                std::cout << "Usage: get <param_id|name>\n";
            }
        } else if (cmd == "generator" || cmd == "gen" || cmd == "tone") {
            handleGeneratorCommand(iss);
        } else if (cmd == "gain") {
            std::string direction;
            float db = 0.0f;
            if (iss >> direction >> db) {
                if (direction == "in" || direction == "pre") {
                    engine_.setPreGainDb(db);
                    std::cout << "✓ Input Pre-Gain set to " << db << " dB\n";
                } else if (direction == "out" || direction == "post") {
                    engine_.setPostGainDb(db);
                    std::cout << "✓ Output Post-Gain set to " << db << " dB\n";
                } else {
                    std::cout << "Usage: gain <in|out> <dB>\n";
                }
            } else {
                std::cout << "Usage: gain <in|out> <dB>\n";
            }
        } else if (cmd == "device" || cmd == "dev") {
            handleDeviceCommand(iss);
        } else if (cmd == "rate") {
            unsigned int r = 0;
            if (iss >> r && (r == 44100 || r == 48000 || r == 88200 || r == 96000 || r == 192000)) {
                engine_.setSampleRate(r);
                std::cout << "Restarting audio engine at " << r << " Hz...\n";
                engine_.restart();
                std::cout << "✓ Audio Engine restarted at " << r << " Hz.\n";
            } else {
                std::cout << "Usage: rate <44100|48000|88200|96000|192000>\n";
            }
        } else if (cmd == "buffer") {
            size_t b = 0;
            if (iss >> b && (b == 64 || b == 128 || b == 256 || b == 512 || b == 1024)) {
                engine_.setBufferSize(b);
                std::cout << "Restarting audio engine with buffer " << b << " frames...\n";
                engine_.restart();
                std::cout << "✓ Audio Engine restarted with buffer size " << b << ".\n";
            } else {
                std::cout << "Usage: buffer <64|128|256|512|1024>\n";
            }
        } else if (cmd == "sleep" || cmd == "wait") {
            int ms = 100;
            if (iss >> ms) {
                std::this_thread::sleep_for(std::chrono::milliseconds(ms));
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        } else if (cmd == "levels") {
            showSlotLevels();
        } else if (cmd == "meter" || cmd == "meters" || cmd == "monitor") {
            runLiveMeterDashboard();
        } else if (cmd == "quit" || cmd == "exit" || cmd == "q") {
            keepRunning_ = false;
        } else {
            std::cout << color::BrightRed << "Unknown command: '" << cmd << "'. Type 'help' for options.\n" << color::Reset;
        }
    }

private:
    void printBanner() {
        std::cout << color::Bold << color::BrightCyan;
        std::cout << R"(
========================================================================================
   __          __           _       ____             _       _____           _                     
   \ \        / /          | |     |  _ \           | |     / ____|         | |                    
    \ \  /\  / /_ _ _ __ __| |_____| |_) | ___  ___| | __ | (___  _   _ ___| |_ ___ _ __ ___  ___ 
     \ \/  \/ / _` | '__/ _` |_____|  _ < / _ \/ __| |/ /  \___ \| | | / __| __/ _ \ '_ ` _ \/ __|
      \  /\  / (_| | | | (_| |     | |_) |  __/ (__|   <   ____) | |_| \__ \ ||  __/ | | | | \__ \
       \/  \/ \__,_|_|  \__,_|     |____/ \___|\___|_|\_\ |_____/ \__, |___/\__\___|_| |_| |_|___/
                                                                   __/ |                           
       WARDE-BECK SYSTEMS: REAL-TIME DSP AUDIO SHELL              |___/    v1.0.0 (Linux ALSA)    
========================================================================================
)" << color::Reset;
        std::cout << "  Live Sound Card DSP Host & Modular Multi-Plugin Processing Rack\n";
        std::cout << "  Active Capture:  " << color::Yellow << engine_.getCaptureDevice() 
                  << (engine_.hasCapture() ? " [ALSA Live Input]" : " [Test Tone Generator Fallback]") << color::Reset << "\n";
        std::cout << "  Active Playback: " << color::Yellow << engine_.getPlaybackDevice() 
                  << (engine_.hasPlayback() ? " [ALSA Live Output]" : " [Audio Device Busy/Offline]") << color::Reset << "\n";
        std::cout << "  Sample Rate:     " << engine_.getSampleRate() << " Hz | Buffer: " << engine_.getBufferSize() << " frames ("
                  << std::fixed << std::setprecision(1) << (1000.0 * engine_.getBufferSize() / engine_.getSampleRate()) << " ms latency)\n";
        std::cout << "========================================================================================\n\n";
    }

    void printHelp() {
        std::cout << "\n" << color::Bold << "=== AVAILABLE WBS SHELL COMMANDS ===" << color::Reset << "\n\n";
        std::cout << "  " << color::BrightCyan << "list / plugins" << color::Reset 
                  << "          List all 10 Ward-Beck plugins with bypass state and info\n";
        std::cout << "  " << color::BrightCyan << "rack / chain" << color::Reset 
                  << "            Show ASCII graphical signal flow of the processing chain\n";
        std::cout << "  " << color::BrightCyan << "all" << color::Reset 
                  << "                     Enable ALL plugins in series (full Ward-Beck rack)\n";
        std::cout << "  " << color::BrightCyan << "bypass-all / dry" << color::Reset 
                  << "        Bypass all plugins (dry audio passthrough)\n";
        std::cout << "  " << color::BrightCyan << "enable <idx|name>" << color::Reset 
                  << "       Enable a specific plugin in the chain\n";
        std::cout << "  " << color::BrightCyan << "bypass <idx|name>" << color::Reset 
                  << "       Bypass a specific plugin\n";
        std::cout << "  " << color::BrightCyan << "solo <idx|name>" << color::Reset 
                  << "         Solo one plugin (bypasses all other 9 plugins)\n";
        std::cout << "  " << color::BrightCyan << "select <idx|name>" << color::Reset 
                  << "       Select active plugin target for inspection and editing\n";
        std::cout << "  " << color::BrightCyan << "params [idx|name]" << color::Reset 
                  << "       Inspect parameters, values, and units for a plugin\n";
        std::cout << "  " << color::BrightCyan << "set <param> <value>" << color::Reset 
                  << "     Real-time parameter adjustment (e.g. 'set 0 80', 'set ratio 4')\n";
        std::cout << "  " << color::BrightCyan << "get <param>" << color::Reset 
                  << "             Query current parameter value\n";
        std::cout << "  " << color::BrightCyan << "meter / monitor" << color::Reset 
                  << "         Launch live full-screen ANSI stereo VU meter dashboard\n";
        std::cout << "  " << color::BrightCyan << "cards / devices" << color::Reset 
                  << "         List all ALSA sound card capture and playback hardware\n";
        std::cout << "  " << color::BrightCyan << "device in|out <name>" << color::Reset 
                  << "   Switch audio capture or playback soundcard device\n";
        std::cout << "  " << color::BrightCyan << "tone [on|off|sine|pink|freq <hz>|level <dB>]" << color::Reset 
                  << "\n                             Control built-in test tone signal generator\n";
        std::cout << "  " << color::BrightCyan << "gain in|out <dB>" << color::Reset 
                  << "        Adjust pre-DSP or post-DSP digital trim\n";
        std::cout << "  " << color::BrightCyan << "rate <hz>" << color::Reset 
                  << "                 Switch sample rate (44100, 48000, 96000)\n";
        std::cout << "  " << color::BrightCyan << "buffer <samples>" << color::Reset 
                  << "         Switch buffer size (64, 128, 256, 512, 1024)\n";
        std::cout << "  " << color::BrightCyan << "status" << color::Reset 
                  << "                   Show audio engine performance, latency & XRuns\n";
        std::cout << "  " << color::BrightCyan << "quit / exit" << color::Reset 
                  << "            Stop audio engine and exit\n\n";
    }

    void listPlugins() {
        std::cout << "\n" << color::Bold << "=== WARD-BECK SYSTEMS: MULTI-MODULE DSP RACK ===" << color::Reset << "\n";
        std::cout << "--------------------------------------------------------------------------------------\n";
        std::cout << " IDX | STATE    | MODEL  | MODULE NAME                        | PARAMS | LATENCY \n";
        std::cout << "--------------------------------------------------------------------------------------\n";

        for (size_t i = 0; i < engine_.getRackSize(); ++i) {
            const auto* slot = engine_.getSlot(i);
            if (!slot) continue;

            const bool en = slot->enabled.load(std::memory_order_relaxed);
            const bool isSel = (i == selectedPlugin_);

            std::cout << (isSel ? color::BrightCyan : "")
                      << "  " << std::setw(2) << i << " | "
                      << (en ? (color::BrightGreen + std::string("ACTIVE  ") + color::Reset) 
                             : (color::Dim + std::string("BYPASS  ") + color::Reset))
                      << " | " << std::setw(6) << getModuleShortCode(i)
                      << " | " << std::setw(34) << std::left << slot->name << std::right
                      << " | " << std::setw(6) << (slot->instance ? slot->instance->paramsCount() : 0)
                      << " | " << std::setw(5) << (slot->instance ? slot->instance->latencyGet() : 0) << " smp"
                      << (isSel ? " *" : "")
                      << (isSel ? color::Reset : "") << "\n";
        }
        std::cout << "--------------------------------------------------------------------------------------\n";
        std::cout << " * = Selected target module for 'params' and 'set' commands\n\n";
    }

    void showRackChain() {
        std::cout << "\n" << color::Bold << "=== REAL-TIME DSP SIGNAL CHAIN FLOW ===" << color::Reset << "\n\n";
        std::cout << "  [ALSA MIC / LINE IN: " << engine_.getCaptureDevice() << "]\n";
        std::cout << "         │\n";
        if (engine_.isTestGenActive()) {
            std::cout << "  [+ TEST GENERATOR: " << (engine_.getGenType() == GeneratorType::Sine ? "Sine" : "Pink Noise")
                      << " @" << engine_.getGenFreq() << "Hz " << engine_.getGenLevelDb() << "dBFS]\n";
            std::cout << "         │\n";
        }

        for (size_t i = 0; i < engine_.getRackSize(); ++i) {
            const auto* slot = engine_.getSlot(i);
            const bool en = slot->enabled.load(std::memory_order_relaxed);

            std::cout << "         ▼\n";
            std::cout << "  ┌────────────────────────────────────────────────────────┐\n";
            std::cout << "  │ [" << i << "] " << std::left << std::setw(38) << slot->name << std::right << " │ "
                      << (en ? (color::BrightGreen + std::string("[ACTIVE]") + color::Reset)
                             : (color::Dim + std::string("[BYPASS]") + color::Reset)) << "\n";
            std::cout << "  └────────────────────────────────────────────────────────┘\n";
        }

        std::cout << "         │\n";
        std::cout << "         ▼\n";
        std::cout << "  [ALSA PLAYBACK OUT: " << engine_.getPlaybackDevice() << "]\n\n";
    }

    void showStatus() {
        std::cout << "\n" << color::Bold << "=== WARD-BECK AUDIO ENGINE STATUS ===" << color::Reset << "\n";
        std::cout << "  ALSA Capture:    " << engine_.getCaptureDevice() << " ("
                  << (engine_.hasCapture() ? color::BrightGreen + std::string("Connected") : color::Yellow + std::string("Offline/Fallback"))
                  << color::Reset << ")\n";
        std::cout << "  ALSA Playback:   " << engine_.getPlaybackDevice() << " ("
                  << (engine_.hasPlayback() ? color::BrightGreen + std::string("Connected") : color::BrightRed + std::string("Offline"))
                  << color::Reset << ")\n";
        std::cout << "  Sample Rate:     " << engine_.getSampleRate() << " Hz\n";
        std::cout << "  Buffer Size:     " << engine_.getBufferSize() << " samples ("
                  << std::fixed << std::setprecision(2) << (1000.0 * engine_.getBufferSize() / engine_.getSampleRate()) << " ms)\n";
        std::cout << "  DSP CPU Load:    " << std::fixed << std::setprecision(1) << engine_.getCpuUsagePercent() << " %\n";
        std::cout << "  Buffer XRuns:    " << engine_.getXruns() << "\n";
        std::cout << "  Test Generator:  " << (engine_.isTestGenActive() ? "ACTIVE" : "OFF") << "\n";

        size_t activeCount = 0;
        for (size_t i = 0; i < engine_.getRackSize(); ++i) {
            if (engine_.isSlotEnabled(i)) activeCount++;
        }
        std::cout << "  Active Rack:     " << activeCount << " / " << engine_.getRackSize() << " modules processing\n";

        const float inDbL = 20.0f * std::log10(std::max(engine_.getInPeakL(), 1e-5f));
        const float outDbL = 20.0f * std::log10(std::max(engine_.getOutPeakL(), 1e-5f));
        std::cout << "  Peak In Level:   " << std::fixed << std::setprecision(1) << inDbL << " dBFS\n";
        std::cout << "  Peak Out Level:  " << std::fixed << std::setprecision(1) << outDbL << " dBFS\n\n";
    }

    void showSlotLevels() {
        std::cout << "\n" << color::Bold << "=== REAL-TIME DSP RACK LEVEL METERS ===" << color::Reset << "\n";
        std::cout << "--------------------------------------------------------------------------------\n";
        std::cout << " IDX | MODULE NAME                        | STATE    | PEAK OUT L | PEAK OUT R \n";
        std::cout << "--------------------------------------------------------------------------------\n";

        for (size_t i = 0; i < engine_.getRackSize(); ++i) {
            const auto* slot = engine_.getSlot(i);
            if (!slot) continue;

            const bool en = slot->enabled.load(std::memory_order_relaxed);
            const float pkL = slot->peakOutL.load(std::memory_order_relaxed);
            const float pkR = slot->peakOutR.load(std::memory_order_relaxed);
            const float dbL = 20.0f * std::log10(std::max(pkL, 1e-4f));
            const float dbR = 20.0f * std::log10(std::max(pkR, 1e-4f));

            std::cout << "  " << std::setw(2) << i << " | "
                      << std::left << std::setw(34) << slot->name.substr(0, 34) << std::right << " | "
                      << (en ? (color::BrightGreen + std::string("ACTIVE  ") + color::Reset) : (color::Dim + std::string("BYPASS  ") + color::Reset)) << " | "
                      << std::setw(8) << std::fixed << std::setprecision(1) << dbL << " dB | "
                      << std::setw(8) << std::fixed << std::setprecision(1) << dbR << " dB\n";
        }
        std::cout << "--------------------------------------------------------------------------------\n\n";
    }

    void listDevices() {
        std::cout << "\n" << color::Bold << "=== DETECTED SOUND CARD HARDWARE & PCM DEVICES ===" << color::Reset << "\n";
        auto devs = enumerateAlsaDevices();
        if (devs.empty()) {
            std::cout << "  No devices found via ALSA hint.\n";
            return;
        }

        std::cout << "--------------------------------------------------------------------------------\n";
        std::cout << " DEVICE NAME          | I/O TYPE | DESCRIPTION\n";
        std::cout << "--------------------------------------------------------------------------------\n";
        for (const auto& d : devs) {
            std::cout << " " << std::left << std::setw(20) << d.name.substr(0, 20)
                      << " | " << std::setw(8) << d.ioid
                      << " | " << d.desc.substr(0, 45) << "\n";
        }
        std::cout << "--------------------------------------------------------------------------------\n";
        std::cout << " To use a device: 'device in <name>' or 'device out <name>'\n\n";
    }

    void showParams(size_t slotIdx) {
        const auto* slot = engine_.getSlot(slotIdx);
        if (!slot || !slot->instance) {
            std::cout << color::BrightRed << "Invalid plugin index: " << slotIdx << color::Reset << "\n";
            return;
        }

        std::cout << "\n" << color::Bold << "=== PARAMETERS FOR [" << slotIdx << "] " << slot->name << " ===" << color::Reset << "\n";
        std::cout << "------------------------------------------------------------------------------------\n";
        std::cout << " ID | PARAMETER NAME              | CURRENT VALUE       | RANGE [MIN .. MAX]\n";
        std::cout << "------------------------------------------------------------------------------------\n";

        const uint32_t count = slot->instance->paramsCount();
        for (uint32_t p = 0; p < count; ++p) {
            clap_param_info_t info{};
            if (!slot->instance->paramsGetInfo(p, &info)) continue;

            double val = 0.0;
            slot->instance->paramsGetValue(info.id, &val);

            char valBuf[64] = { 0 };
            slot->instance->paramsValueToText(info.id, val, valBuf, sizeof(valBuf));

            std::cout << " " << std::setw(2) << info.id << " | "
                      << std::left << std::setw(27) << info.name << std::right << " | "
                      << std::setw(19) << (valBuf[0] ? valBuf : std::to_string(val)) << " | "
                      << "[" << info.min_value << " .. " << info.max_value << "]\n";
        }
        std::cout << "------------------------------------------------------------------------------------\n";
        std::cout << " Use 'set <id> <value>' to adjust (e.g. 'set 0 80')\n\n";
    }

    void setParamValue(size_t slotIdx, const std::string& paramTarget, double value) {
        auto* slot = engine_.getSlot(slotIdx);
        if (!slot || !slot->instance) {
            std::cout << color::BrightRed << "No active plugin selected.\n" << color::Reset;
            return;
        }

        clap_id targetId = CLAP_INVALID_ID;
        try {
            targetId = static_cast<clap_id>(std::stoul(paramTarget));
        } catch (...) {
            // Find by name
            std::string q = paramTarget;
            std::transform(q.begin(), q.end(), q.begin(), ::tolower);
            for (uint32_t p = 0; p < slot->instance->paramsCount(); ++p) {
                clap_param_info_t info{};
                if (slot->instance->paramsGetInfo(p, &info)) {
                    std::string pName = info.name;
                    std::transform(pName.begin(), pName.end(), pName.begin(), ::tolower);
                    if (pName.find(q) != std::string::npos) {
                        targetId = info.id;
                        break;
                    }
                }
            }
        }

        if (targetId == CLAP_INVALID_ID) {
            std::cout << color::BrightRed << "Parameter not found: " << paramTarget << color::Reset << "\n";
            return;
        }

        slot->instance->applyParameterPublic(targetId, value);

        char textBuf[64] = { 0 };
        slot->instance->paramsValueToText(targetId, value, textBuf, sizeof(textBuf));

        std::cout << color::BrightGreen << "✓ Set [" << slot->name << "] param #" << targetId 
                  << " = " << (textBuf[0] ? textBuf : std::to_string(value)) << color::Reset << "\n";
    }

    void getParamValue(size_t slotIdx, const std::string& paramTarget) {
        const auto* slot = engine_.getSlot(slotIdx);
        if (!slot || !slot->instance) return;

        try {
            clap_id targetId = static_cast<clap_id>(std::stoul(paramTarget));
            double val = 0.0;
            if (slot->instance->paramsGetValue(targetId, &val)) {
                char textBuf[64] = { 0 };
                slot->instance->paramsValueToText(targetId, val, textBuf, sizeof(textBuf));
                std::cout << "Param " << targetId << " = " << (textBuf[0] ? textBuf : std::to_string(val)) << "\n";
            }
        } catch (...) {}
    }

    void handleGeneratorCommand(std::istringstream& iss) {
        std::string sub;
        if (!(iss >> sub)) {
            std::cout << "Generator is currently " << (engine_.isTestGenActive() ? "ON" : "OFF") 
                      << " (" << (engine_.getGenType() == GeneratorType::Sine ? "Sine" : "Pink Noise")
                      << " @" << engine_.getGenFreq() << "Hz " << engine_.getGenLevelDb() << "dBFS)\n";
            return;
        }

        if (sub == "on" || sub == "1") {
            engine_.setTestGenActive(true);
            std::cout << color::BrightGreen << "✓ Test Generator active.\n" << color::Reset;
        } else if (sub == "off" || sub == "0") {
            engine_.setTestGenActive(false);
            std::cout << color::Yellow << "✓ Test Generator stopped. Audio passing from sound card input.\n" << color::Reset;
        } else if (sub == "sine") {
            engine_.setGenType(GeneratorType::Sine);
            std::cout << "✓ Generator mode: Sine Wave\n";
        } else if (sub == "pink") {
            engine_.setGenType(GeneratorType::PinkNoise);
            std::cout << "✓ Generator mode: Pink Noise\n";
        } else if (sub == "white") {
            engine_.setGenType(GeneratorType::WhiteNoise);
            std::cout << "✓ Generator mode: White Noise\n";
        } else if (sub == "freq") {
            float f = 0.0f;
            if (iss >> f) {
                engine_.setGenFreq(f);
                std::cout << "✓ Generator Frequency: " << f << " Hz\n";
            }
        } else if (sub == "level") {
            float l = 0.0f;
            if (iss >> l) {
                engine_.setGenLevelDb(l);
                std::cout << "✓ Generator Level: " << l << " dBFS\n";
            }
        } else {
            // Check if argument is a number (frequency)
            try {
                float f = std::stof(sub);
                engine_.setGenFreq(f);
                engine_.setTestGenActive(true);
                std::cout << "✓ Generator set to " << f << " Hz (ON)\n";
            } catch (...) {
                std::cout << "Usage: tone [on|off|sine|pink|white|freq <hz>|level <dBFS>]\n";
            }
        }
    }

    void handleDeviceCommand(std::istringstream& iss) {
        std::string dir, dev;
        if (iss >> dir >> dev) {
            if (dir == "in" || dir == "capture") {
                engine_.setCaptureDevice(dev);
                std::cout << "Restarting ALSA capture on '" << dev << "'...\n";
                engine_.restart();
                std::cout << "✓ Input device set to " << dev << "\n";
            } else if (dir == "out" || dir == "playback") {
                engine_.setPlaybackDevice(dev);
                std::cout << "Restarting ALSA playback on '" << dev << "'...\n";
                engine_.restart();
                std::cout << "✓ Output device set to " << dev << "\n";
            } else {
                std::cout << "Usage: device in <name> | device out <name>\n";
            }
        } else {
            std::cout << "Usage: device in <name> | device out <name>\n";
        }
    }

    // Live Full-Screen ANSI Stereo Meter Console Dashboard
    void runLiveMeterDashboard() {
        TerminalRawMode rawMode;

        std::cout << color::ClearScreen;
        std::cout << "\033[?25l"; // Hide cursor

        bool inDashboard = true;
        while (inDashboard && keepRunning_) {
            // Check keyboard input
            int key = TerminalRawMode::readKey();
            if (key == 'q' || key == 'Q' || key == 27 || key == '\n' || key == '\r') {
                inDashboard = false;
                break;
            } else if (key >= '0' && key <= '9') {
                size_t idx = static_cast<size_t>(key - '0');
                if (idx < engine_.getRackSize()) {
                    bool en = engine_.isSlotEnabled(idx);
                    engine_.setSlotEnabled(idx, !en);
                }
            } else if (key == 'a' || key == 'A') {
                engine_.enableAll();
            } else if (key == 'b' || key == 'B') {
                engine_.bypassAll();
            } else if (key == ' ') {
                engine_.setTestGenActive(!engine_.isTestGenActive());
            }

            // Draw Dashboard Header
            std::cout << "\033[H"; // Cursor to top-left
            std::cout << color::BgBlue << color::Bold << color::White
                      << "  WARD-BECK SYSTEMS: MASTER BROADCAST CONSOLE LIVE SHELL              " 
                      << color::Reset << "\n";

            std::cout << color::Dim << "──────────────────────────────────────────────────────────────────────────────\n" << color::Reset;
            std::cout << " IN:  " << std::left << std::setw(18) << engine_.getCaptureDevice()
                      << " OUT: " << std::setw(18) << engine_.getPlaybackDevice()
                      << " RATE: " << engine_.getSampleRate() << " Hz\n";
            std::cout << " GEN: " << (engine_.isTestGenActive() ? (color::BrightYellow + std::string("1kHz TONE ON ") + color::Reset) 
                                                                : (color::BrightGreen + std::string("MIC AUDIO IN ") + color::Reset))
                      << " DSP LOAD: " << std::setw(4) << std::fixed << std::setprecision(1) << engine_.getCpuUsagePercent() << " %"
                      << "      XRUNS: " << engine_.getXruns() << "\n";
            std::cout << color::Dim << " WEB CONSOLE: " << color::Reset 
                      << color::BrightYellow << "http://127.0.0.1:8030" << color::Reset 
                      << color::Dim << "   REMOTE TCP: " << color::Reset 
                      << color::BrightGreen << "tcp://127.0.0.1:8032" << color::Reset << "\n";
            std::cout << color::Dim << "──────────────────────────────────────────────────────────────────────────────\n" << color::Reset;

            // Draw Stereo Bargraph Meters
            const float inL = engine_.getInPeakL();
            const float inR = engine_.getInPeakR();
            const float outL = engine_.getOutPeakL();
            const float outR = engine_.getOutPeakR();

            renderMeterBar("IN  LEFT ", inL);
            renderMeterBar("IN  RIGHT", inR);
            std::cout << "\n";
            renderMeterBar("OUT LEFT ", outL);
            renderMeterBar("OUT RIGHT", outR);

            std::cout << color::Dim << "──────────────────────────────────────────────────────────────────────────────\n" << color::Reset;
            std::cout << color::Bold << " RACK PROCESSING CHAIN (Press [0-9] to toggle bypass | [a] All | [b] Bypass):\n" << color::Reset;

            // Two-column module status display
            for (size_t i = 0; i < 5; ++i) {
                const auto* slotL = engine_.getSlot(i);
                const auto* slotR = engine_.getSlot(i + 5);

                const bool enL = slotL ? slotL->enabled.load(std::memory_order_relaxed) : false;
                const bool enR = slotR ? slotR->enabled.load(std::memory_order_relaxed) : false;

                std::cout << " [" << i << "] " 
                          << (enL ? color::BrightGreen : color::Dim)
                          << std::left << std::setw(24) << (slotL ? slotL->name.substr(0, 24) : "")
                          << (enL ? " [ON ] " : " [BYP] ") << color::Reset
                          << " │ "
                          << " [" << (i + 5) << "] "
                          << (enR ? color::BrightGreen : color::Dim)
                          << std::left << std::setw(24) << (slotR ? slotR->name.substr(0, 24) : "")
                          << (enR ? " [ON ]" : " [BYP]") << color::Reset << "\n";
            }

            std::cout << color::Dim << "──────────────────────────────────────────────────────────────────────────────\n" << color::Reset;
            std::cout << " Controls: " << color::Bold << "[0-9]" << color::Reset << " Bypass Module | "
                      << color::Bold << "[Space]" << color::Reset << " Toggle Tone | "
                      << color::Bold << "[q/Enter]" << color::Reset << " Return to Shell Prompt\n";

            std::cout << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(40)); // ~25 FPS
        }

        std::cout << "\033[?25h"; // Restore cursor
        std::cout << color::ClearScreen;
    }

    void renderMeterBar(const std::string& label, float linearLevel) {
        float db = 20.0f * std::log10(std::max(linearLevel, 1e-4f));
        db = std::clamp(db, -48.0f, 0.0f);

        constexpr int kBarWidth = 38;
        // Range -48 dBFS to 0 dBFS => 48 dB total range
        int filled = static_cast<int>(((db + 48.0f) / 48.0f) * kBarWidth);
        filled = std::clamp(filled, 0, kBarWidth);

        std::cout << " " << label << " " << std::setw(6) << std::fixed << std::setprecision(1) << db << " dB [";

        for (int i = 0; i < kBarWidth; ++i) {
            if (i < filled) {
                if (i >= (kBarWidth * 5 / 6)) {
                    std::cout << color::BrightRed << "█";
                } else if (i >= (kBarWidth * 3 / 4)) {
                    std::cout << color::BrightYellow << "█";
                } else {
                    std::cout << color::BrightGreen << "█";
                }
            } else {
                std::cout << color::Dim << "░";
            }
        }
        std::cout << color::Reset << "] " << (linearLevel > 0.99f ? (color::BrightRed + std::string("CLIP") + color::Reset) : "    ") << "\n";
    }

    static std::string getModuleShortCode(size_t index) {
        switch (index) {
            case 0: return "M404";
            case 1: return "M402";
            case 2: return "M462A";
            case 3: return "M462B";
            case 4: return "M522B";
            case 5: return "M406";
            case 6: return "M480";
            case 7: return "4-141";
            case 8: return "POD22";
            case 9: return "STRIP";
            default: return "MOD";
        }
    }

    AudioEngine engine_;
    size_t selectedPlugin_{ 0 };
    bool keepRunning_{ true };
};

} // namespace wbs::shell

int main(int argc, char* argv[]) {
    std::string captureDev = "default";
    std::string playbackDev = "default";
    unsigned int sampleRate = 48000;
    size_t bufferSize = 256;
    bool startAll = true;
    bool startGen = false;
    bool startMeter = false;
    std::string execCommand;
    int soloPlugin = -1;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            std::cout << "Ward-Beck Systems: Standalone Audio DSP Shell\n";
            std::cout << "Usage: ./wbs_shell [options]\n\n";
            std::cout << "Options:\n";
            std::cout << "  -a, --all               Run all 10 plugins in processing chain (default: ON)\n";
            std::cout << "  -p, --plugin <0-9|id>   Solo a specific plugin on startup\n";
            std::cout << "  -i, --in-device <dev>   ALSA Capture device (default: 'default')\n";
            std::cout << "  -o, --out-device <dev>  ALSA Playback device (default: 'default')\n";
            std::cout << "  -d, --device <dev>      Set both Capture and Playback ALSA device\n";
            std::cout << "  -r, --rate <hz>         Sample rate in Hz (default: 48000)\n";
            std::cout << "  -b, --buffer <frames>   Buffer size in samples (default: 256)\n";
            std::cout << "  -g, --test-generator    Start with test tone generator active\n";
            std::cout << "  -m, --meter             Start immediately in full-screen VU meter monitor mode\n";
            std::cout << "  -l, --list-devices      List all detected ALSA soundcard devices and exit\n";
            std::cout << "  -c, --exec <commands>   Execute shell command(s) and exit\n";
            return 0;
        } else if (arg == "--list-devices" || arg == "-l") {
            auto devs = wbs::shell::enumerateAlsaDevices();
            std::cout << "Detected ALSA PCM Audio Devices:\n";
            for (const auto& d : devs) {
                std::cout << "  " << std::left << std::setw(22) << d.name 
                          << " [" << d.ioid << "] " << d.desc << "\n";
            }
            return 0;
        } else if ((arg == "--in-device" || arg == "-i") && i + 1 < argc) {
            captureDev = argv[++i];
        } else if ((arg == "--out-device" || arg == "-o") && i + 1 < argc) {
            playbackDev = argv[++i];
        } else if ((arg == "--device" || arg == "-d") && i + 1 < argc) {
            captureDev = argv[++i];
            playbackDev = captureDev;
        } else if ((arg == "--rate" || arg == "-r") && i + 1 < argc) {
            sampleRate = static_cast<unsigned int>(std::stoul(argv[++i]));
        } else if ((arg == "--buffer" || arg == "-b") && i + 1 < argc) {
            bufferSize = static_cast<size_t>(std::stoul(argv[++i]));
        } else if (arg == "--test-generator" || arg == "-g") {
            startGen = true;
        } else if (arg == "--meter" || arg == "-m") {
            startMeter = true;
        } else if (arg == "--all" || arg == "-a") {
            startAll = true;
        } else if ((arg == "--plugin" || arg == "-p") && i + 1 < argc) {
            std::string p = argv[++i];
            try { soloPlugin = std::stoi(p); } catch (...) {}
        } else if ((arg == "--exec" || arg == "-c") && i + 1 < argc) {
            execCommand = argv[++i];
        }
    }

    wbs::shell::WbsShellApp app;
    if (!app.init(captureDev, playbackDev, sampleRate, bufferSize, startAll, startGen)) {
        return 1;
    }

    if (soloPlugin >= 0) {
        app.executeCommand("solo " + std::to_string(soloPlugin));
    }

    if (!execCommand.empty()) {
        std::stringstream ss(execCommand);
        std::string cmd;
        while (std::getline(ss, cmd, ';')) {
            app.executeCommand(cmd);
        }
        return 0;
    }

    if (startMeter) {
        app.runInteractive();
    } else {
        app.runInteractive();
    }

    return 0;
}
