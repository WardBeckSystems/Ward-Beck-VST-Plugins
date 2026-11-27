#include "ClapGuiAdapter.hpp"
#include "ClapPluginAdapter.hpp"
#include "../M466_Compressor_Limiter/PluginProcessor.hpp"
#include "../M468_De_Esser/PluginProcessor.hpp"
#include "../XTM32_Matrix_Meter/PluginProcessor.hpp"
#include "../XTM64_Matrix_Meter/PluginProcessor.hpp"
#include <chrono>
#include <cstring>

namespace wbs::clap {

namespace {

bool gui_is_api_supported_cb(const clap_plugin_t* p, const char* api, bool is_floating) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->isApiSupported(api, is_floating) : false;
}

bool gui_get_preferred_api_cb(const clap_plugin_t* p, const char** api, bool* is_floating) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->getPreferredApi(api, is_floating) : false;
}

bool gui_create_cb(const clap_plugin_t* p, const char* api, bool is_floating) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->create(api, is_floating) : false;
}

void gui_destroy_cb(const clap_plugin_t* p) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    if (gui) gui->destroy();
}

bool gui_set_scale_cb(const clap_plugin_t* p, double scale) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->setScale(scale) : false;
}

bool gui_get_size_cb(const clap_plugin_t* p, uint32_t* width, uint32_t* height) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->getSize(width, height) : false;
}

bool gui_can_resize_cb(const clap_plugin_t* p) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->canResize() : false;
}

bool gui_get_resize_hints_cb(const clap_plugin_t* p, clap_gui_resize_hints_t* hints) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->getResizeHints(hints) : false;
}

bool gui_adjust_size_cb(const clap_plugin_t* p, uint32_t* width, uint32_t* height) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->adjustSize(width, height) : false;
}

bool gui_set_size_cb(const clap_plugin_t* p, uint32_t width, uint32_t height) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->setSize(width, height) : false;
}

bool gui_set_parent_cb(const clap_plugin_t* p, const clap_window_t* window) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->setParent(window) : false;
}

bool gui_set_transient_cb(const clap_plugin_t* p, const clap_window_t* window) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->setTransient(window) : false;
}

void gui_suggest_title_cb(const clap_plugin_t* p, const char* title) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    if (gui) gui->suggestTitle(title);
}

bool gui_show_cb(const clap_plugin_t* p) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->show() : false;
}

bool gui_hide_cb(const clap_plugin_t* p) {
    auto* inst = static_cast<ClapPluginInstance*>(p->plugin_data);
    auto* gui = inst ? inst->getGuiAdapter() : nullptr;
    return gui ? gui->hide() : false;
}

} // anonymous namespace

ClapGuiAdapter::ClapGuiAdapter(ClapPluginInstance* instance, uint32_t moduleIndex)
    : instance_(instance),
      moduleIndex_(moduleIndex),
      guiModel_(gui::createPluginGuiModel(moduleIndex))
{
    guiExt_.is_api_supported = gui_is_api_supported_cb;
    guiExt_.get_preferred_api = gui_get_preferred_api_cb;
    guiExt_.create = gui_create_cb;
    guiExt_.destroy = gui_destroy_cb;
    guiExt_.set_scale = gui_set_scale_cb;
    guiExt_.get_size = gui_get_size_cb;
    guiExt_.can_resize = gui_can_resize_cb;
    guiExt_.get_resize_hints = gui_get_resize_hints_cb;
    guiExt_.adjust_size = gui_adjust_size_cb;
    guiExt_.set_size = gui_set_size_cb;
    guiExt_.set_parent = gui_set_parent_cb;
    guiExt_.set_transient = gui_set_transient_cb;
    guiExt_.suggest_title = gui_suggest_title_cb;
    guiExt_.show = gui_show_cb;
    guiExt_.hide = gui_hide_cb;
}

ClapGuiAdapter::~ClapGuiAdapter() {
    destroy();
}

bool ClapGuiAdapter::isApiSupported(const char* api, bool is_floating) {
    if (!api) return false;
    // We support standard Linux X11 embedded window (and floating window)
    return (std::strcmp(api, CLAP_WINDOW_API_X11) == 0);
}

bool ClapGuiAdapter::getPreferredApi(const char** api, bool* is_floating) {
    if (api) *api = CLAP_WINDOW_API_X11;
    if (is_floating) *is_floating = false;
    return true;
}

bool ClapGuiAdapter::create(const char* api, bool /*is_floating*/) {
    if (api && std::strcmp(api, CLAP_WINDOW_API_X11) != 0) {
        return false;
    }
    return true;
}

void ClapGuiAdapter::destroy() {
    isRunning_ = false;
    if (eventThread_.joinable()) {
        eventThread_.join();
    }

    std::lock_guard<std::mutex> lock(renderMutex_);
    if (backbufferCr_) {
        cairo_destroy(backbufferCr_);
        backbufferCr_ = nullptr;
    }
    if (backbuffer_) {
        cairo_surface_destroy(backbuffer_);
        backbuffer_ = nullptr;
    }
    if (cr_) {
        cairo_destroy(cr_);
        cr_ = nullptr;
    }
    if (surface_) {
        cairo_surface_destroy(surface_);
        surface_ = nullptr;
    }
    if (display_) {
        if (window_) {
            XDestroyWindow(display_, window_);
            window_ = 0;
        }
        XCloseDisplay(display_);
        display_ = nullptr;
    }
}

bool ClapGuiAdapter::setScale(double /*scale*/) {
    return true;
}

bool ClapGuiAdapter::getSize(uint32_t* width, uint32_t* height) {
    if (width) *width = static_cast<uint32_t>(guiModel_.width);
    if (height) *height = static_cast<uint32_t>(guiModel_.height);
    return true;
}

bool ClapGuiAdapter::canResize() {
    return false; // Fixed clean modular aspect ratio
}

bool ClapGuiAdapter::getResizeHints(clap_gui_resize_hints_t* hints) {
    if (!hints) return false;
    hints->can_resize_horizontally = false;
    hints->can_resize_vertically = false;
    hints->preserve_aspect_ratio = true;
    hints->aspect_ratio_width = static_cast<uint32_t>(guiModel_.width);
    hints->aspect_ratio_height = static_cast<uint32_t>(guiModel_.height);
    return true;
}

bool ClapGuiAdapter::adjustSize(uint32_t* width, uint32_t* height) {
    return getSize(width, height);
}

bool ClapGuiAdapter::setSize(uint32_t /*width*/, uint32_t /*height*/) {
    return true;
}

bool ClapGuiAdapter::setParent(const clap_window_t* window) {
    if (!window || std::strcmp(window->api, CLAP_WINDOW_API_X11) != 0) {
        return false;
    }

    parentWindow_ = window->x11;

    display_ = XOpenDisplay(nullptr);
    if (!display_) {
        return false;
    }

    const int screen = DefaultScreen(display_);
    const int w = static_cast<int>(guiModel_.width);
    const int h = static_cast<int>(guiModel_.height);

    XSetWindowAttributes attrs{};
    attrs.background_pixel = BlackPixel(display_, screen);
    attrs.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask |
                       PointerMotionMask | StructureNotifyMask;

    window_ = XCreateWindow(
        display_,
        parentWindow_ ? parentWindow_ : RootWindow(display_, screen),
        0, 0, w, h, 0,
        DefaultDepth(display_, screen),
        InputOutput,
        DefaultVisual(display_, screen),
        CWBackPixel | CWEventMask,
        &attrs
    );

    surface_ = cairo_xlib_surface_create(
        display_,
        window_,
        DefaultVisual(display_, screen),
        w, h
    );
    cr_ = cairo_create(surface_);

    return true;
}

bool ClapGuiAdapter::setTransient(const clap_window_t* /*window*/) {
    return true;
}

void ClapGuiAdapter::suggestTitle(const char* /*title*/) {
}

bool ClapGuiAdapter::show() {
    if (!display_ || !window_) return false;

    XMapWindow(display_, window_);
    XFlush(display_);

    if (!isRunning_) {
        isRunning_ = true;
        eventThread_ = std::thread(&ClapGuiAdapter::eventLoop, this);
    }

    return true;
}

bool ClapGuiAdapter::hide() {
    if (display_ && window_) {
        XUnmapWindow(display_, window_);
        XFlush(display_);
    }
    return true;
}

void ClapGuiAdapter::triggerRedraw() {
    std::lock_guard<std::mutex> lock(renderMutex_);
    renderFrame();
}

void ClapGuiAdapter::eventLoop() {
    while (isRunning_) {
        if (display_) {
            while (XPending(display_) > 0) {
                XEvent ev;
                XNextEvent(display_, &ev);
                switch (ev.type) {
                    case Expose:
                        triggerRedraw();
                        break;
                    case ButtonPress:
                        handleMouseDown(ev.xbutton.x, ev.xbutton.y, ev.xbutton.button);
                        break;
                    case ButtonRelease:
                        handleMouseUp(ev.xbutton.x, ev.xbutton.y, ev.xbutton.button);
                        break;
                    case MotionNotify:
                        handleMouseMove(ev.xmotion.x, ev.xmotion.y);
                        break;
                    case DestroyNotify:
                        isRunning_ = false;
                        return;
                    default:
                        break;
                }
            }
        }

        // Periodic animation pulse for circuit diagram signal flow and meter updates (~30 FPS)
        animPulse_ += 0.035f;
        if (animPulse_ > 100.0f) animPulse_ = 0.0f;
        triggerRedraw();

        std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }
}

void ClapGuiAdapter::ensureBackbuffer() {
    const int w = static_cast<int>(guiModel_.width);
    const int h = static_cast<int>(guiModel_.height);
    if (backbuffer_ &&
        cairo_image_surface_get_width(backbuffer_) == w &&
        cairo_image_surface_get_height(backbuffer_) == h) {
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
    backbuffer_ = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
    if (backbuffer_) {
        backbufferCr_ = cairo_create(backbuffer_);
    }
}

void ClapGuiAdapter::renderFrame() {
    if (!cr_ || !surface_ || !display_ || !window_) return;
    ensureBackbuffer();
    if (!backbufferCr_ || !backbuffer_) return;

    cairo_t* origWinCr = cr_;
    cairo_t* cr_ = backbufferCr_;

    const auto currentTheme = guiModel_.theme;

    // Special Rackmount Unit: XTM-4 Quad Analog Extended Range Test Meter
    if (guiModel_.modelCode == "XTM4") {
        const float vuL = 0.70f + 0.12f * std::sin(animPulse_ * 1.5f);
        const float rangeL = 0.55f + 0.18f * std::cos(animPulse_ * 1.2f);
        const float vuR = 0.68f + 0.14f * std::sin(animPulse_ * 1.4f + 0.5f);
        const float rangeR = 0.52f + 0.15f * std::cos(animPulse_ * 1.1f + 0.3f);
        const float corr = 0.85f;
        gui::SharedGraphicsCore::drawXtm4Panel(
            cr_,
            guiModel_.width,
            guiModel_.height,
            vuL,
            rangeL,
            vuR,
            rangeR,
            corr,
            "A1   +4",
            currentTheme
        );
        gui::SharedGraphicsCore::drawThemeToggle(
            cr_,
            guiModel_.themeToggleRect,
            currentTheme
        );

        if (guiModel_.showSignalPath) {
            gui::SharedGraphicsCore::drawSignalPath(
                cr_,
                guiModel_.width,
                guiModel_.height,
                guiModel_.circuitDiagram,
                animPulse_,
                currentTheme
            );
        }

        cairo_surface_flush(backbuffer_);
        cairo_set_source_surface(origWinCr, backbuffer_, 0, 0);
        cairo_paint(origWinCr);
        cairo_surface_flush(surface_);
        XFlush(display_);
        return;
    }

    // Special Rackmount Unit: XTM 5.1 Precision Surround Test Meter (6 Analog Movements)
    if (guiModel_.modelCode == "XTM51") {
        const float vuL   = 0.72f + 0.10f * std::sin(animPulse_ * 1.5f);
        const float vuR   = 0.69f + 0.12f * std::sin(animPulse_ * 1.4f + 0.4f);
        const float vuC   = 0.76f + 0.08f * std::sin(animPulse_ * 1.6f + 0.2f);
        const float vuLfe = 0.64f + 0.15f * std::cos(animPulse_ * 0.9f);
        const float vuLs  = 0.58f + 0.11f * std::sin(animPulse_ * 1.3f + 0.7f);
        const float vuRs  = 0.55f + 0.13f * std::sin(animPulse_ * 1.2f + 0.9f);
        const float corr  = 0.92f;
        gui::SharedGraphicsCore::drawXtm51Panel(
            cr_,
            guiModel_.width,
            guiModel_.height,
            vuL,
            vuR,
            vuC,
            vuLfe,
            vuLs,
            vuRs,
            corr,
            "5.1  +4",
            currentTheme
        );
        gui::SharedGraphicsCore::drawThemeToggle(
            cr_,
            guiModel_.themeToggleRect,
            currentTheme
        );

        if (guiModel_.showSignalPath) {
            gui::SharedGraphicsCore::drawSignalPath(
                cr_,
                guiModel_.width,
                guiModel_.height,
                guiModel_.circuitDiagram,
                animPulse_,
                currentTheme
            );
        }

        cairo_surface_flush(backbuffer_);
        cairo_set_source_surface(origWinCr, backbuffer_, 0, 0);
        cairo_paint(origWinCr);
        cairo_surface_flush(surface_);
        XFlush(display_);
        return;
    }

    // Special Rackmount Unit: XTM-32 Precision Multichannel Matrix Meter Bridge
    if (guiModel_.modelCode == "XTM32") {
        auto* proc = instance_ ? static_cast<xtm32::XTM32PluginProcessor*>(instance_->getProcessor()) : nullptr;
        if (proc) {
            gui::SharedGraphicsCore::drawXtmMatrixPanel(
                cr_,
                guiModel_.width,
                guiModel_.height,
                proc->getMatrixState(),
                guiModel_.title.c_str(),
                guiModel_.modelCode.c_str(),
                currentTheme
            );
        } else {
            xtm_matrix::XtmMatrixState dummy(32);
            gui::SharedGraphicsCore::drawXtmMatrixPanel(
                cr_,
                guiModel_.width,
                guiModel_.height,
                dummy,
                guiModel_.title.c_str(),
                guiModel_.modelCode.c_str(),
                currentTheme
            );
        }
        gui::SharedGraphicsCore::drawThemeToggle(cr_, guiModel_.themeToggleRect, currentTheme);
        gui::SharedGraphicsCore::drawWebRemoteBadge(cr_, guiModel_.webRemoteRect, currentTheme, guiModel_.modelCode);

        // Buttons (Mode, Arrange, Select All, Sum+, Clear)
        for (const auto& btn : guiModel_.buttons) {
            gui::SharedGraphicsCore::drawButton(cr_, btn, false, currentTheme);
        }
        // Knobs (Trim)
        for (const auto& knob : guiModel_.knobs) {
            gui::SharedGraphicsCore::drawKnob(cr_, knob, false, false, currentTheme);
        }

        cairo_surface_flush(backbuffer_);
        cairo_set_source_surface(origWinCr, backbuffer_, 0, 0);
        cairo_paint(origWinCr);
        cairo_surface_flush(surface_);
        XFlush(display_);
        return;
    }

    // Special Rackmount Unit: XTM-64 High-Density Multichannel Matrix Meter Bridge
    if (guiModel_.modelCode == "XTM64") {
        auto* proc = instance_ ? static_cast<xtm64::XTM64PluginProcessor*>(instance_->getProcessor()) : nullptr;
        if (proc) {
            gui::SharedGraphicsCore::drawXtmMatrixPanel(
                cr_,
                guiModel_.width,
                guiModel_.height,
                proc->getMatrixState(),
                guiModel_.title.c_str(),
                guiModel_.modelCode.c_str(),
                currentTheme
            );
        } else {
            xtm_matrix::XtmMatrixState dummy(64);
            gui::SharedGraphicsCore::drawXtmMatrixPanel(
                cr_,
                guiModel_.width,
                guiModel_.height,
                dummy,
                guiModel_.title.c_str(),
                guiModel_.modelCode.c_str(),
                currentTheme
            );
        }
        gui::SharedGraphicsCore::drawThemeToggle(cr_, guiModel_.themeToggleRect, currentTheme);
        gui::SharedGraphicsCore::drawWebRemoteBadge(cr_, guiModel_.webRemoteRect, currentTheme, guiModel_.modelCode);

        // Buttons (Mode, Arrange, Select All, Sum+, Clear)
        for (const auto& btn : guiModel_.buttons) {
            gui::SharedGraphicsCore::drawButton(cr_, btn, false, currentTheme);
        }
        // Knobs (Trim)
        for (const auto& knob : guiModel_.knobs) {
            gui::SharedGraphicsCore::drawKnob(cr_, knob, false, false, currentTheme);
        }

        cairo_surface_flush(backbuffer_);
        cairo_set_source_surface(origWinCr, backbuffer_, 0, 0);
        cairo_paint(origWinCr);
        cairo_surface_flush(surface_);
        XFlush(display_);
        return;
    }

    // Photo-authentic M466 Compressor / Limiter
    if (guiModel_.modelCode == "M466") {
        auto* proc = instance_ ? static_cast<m466::M466PluginProcessor*>(instance_->getProcessor()) : nullptr;
        double limThld = 10.0, compThld = -10.0, sensDb = 0.0, limRls = 0.5, dsFreq = 3500.0, compSlope = 2.0, compRls = 1.0;
        double limIn = 1.0, dsIn = 0.0, grVuMode = 0.0, compIn = 1.0, insIn = 1.0;
        if (instance_) {
            instance_->paramsGetValue(0, &limThld);
            instance_->paramsGetValue(1, &compThld);
            instance_->paramsGetValue(2, &sensDb);
            instance_->paramsGetValue(3, &limRls);
            instance_->paramsGetValue(4, &dsFreq);
            instance_->paramsGetValue(5, &compSlope);
            instance_->paramsGetValue(6, &compRls);
            instance_->paramsGetValue(7, &limIn);
            instance_->paramsGetValue(8, &dsIn);
            instance_->paramsGetValue(9, &grVuMode);
            instance_->paramsGetValue(10, &compIn);
            instance_->paramsGetValue(11, &insIn);
        }
        gui::SharedGraphicsCore::drawM466Panel(
            cr_,
            guiModel_.width,
            guiModel_.height,
            static_cast<float>(limThld),
            static_cast<float>(sensDb),
            static_cast<float>(limRls),
            static_cast<float>(dsFreq),
            static_cast<float>(compThld),
            static_cast<float>(compSlope),
            static_cast<float>(compRls),
            limIn >= 0.5,
            dsIn >= 0.5,
            grVuMode >= 0.5,
            compIn >= 0.5,
            insIn >= 0.5,
            proc ? proc->getLed6Active() : false,
            proc ? proc->getLed12Active() : false,
            proc ? proc->getTotalGainReductionDb() : 0.0f,
            currentTheme
        );
        gui::SharedGraphicsCore::drawThemeToggle(cr_, guiModel_.themeToggleRect, currentTheme);
        gui::SharedGraphicsCore::drawWebRemoteBadge(cr_, guiModel_.webRemoteRect, currentTheme, guiModel_.modelCode);

        if (guiModel_.showSignalPath) {
            gui::SharedGraphicsCore::drawSignalPath(cr_, guiModel_.width, guiModel_.height, guiModel_.circuitDiagram, animPulse_, currentTheme);
        }

        cairo_surface_flush(backbuffer_);
        cairo_set_source_surface(origWinCr, backbuffer_, 0, 0);
        cairo_paint(origWinCr);
        cairo_surface_flush(surface_);
        XFlush(display_);
        return;
    }

    // Photo-authentic M468 De-Esser / Anti-Sibilance Controller
    if (guiModel_.modelCode == "M468") {
        auto* proc = instance_ ? static_cast<m468::M468PluginProcessor*>(instance_->getProcessor()) : nullptr;
        double dsFreq = 5000.0, filterQ = 1.5, thresholdDb = -12.0, depthDb = 8.0, releaseSec = 0.08;
        double dsIn = 1.0, listenMode = 0.0, isSplitBand = 0.0, insIn = 1.0;
        if (instance_) {
            instance_->paramsGetValue(0, &dsFreq);
            instance_->paramsGetValue(1, &filterQ);
            instance_->paramsGetValue(2, &thresholdDb);
            instance_->paramsGetValue(3, &depthDb);
            instance_->paramsGetValue(4, &releaseSec);
            instance_->paramsGetValue(5, &dsIn);
            instance_->paramsGetValue(6, &listenMode);
            instance_->paramsGetValue(7, &isSplitBand);
            instance_->paramsGetValue(8, &insIn);
        }
        gui::SharedGraphicsCore::drawM468Panel(
            cr_,
            guiModel_.width,
            guiModel_.height,
            static_cast<float>(dsFreq),
            static_cast<float>(thresholdDb),
            static_cast<float>(depthDb),
            static_cast<float>(filterQ),
            static_cast<float>(releaseSec),
            dsIn >= 0.5,
            listenMode >= 0.5,
            isSplitBand >= 0.5,
            insIn >= 0.5,
            proc ? proc->isSibilanceDetected() : false,
            proc ? proc->getGainReductionDb() : 0.0f,
            currentTheme
        );
        gui::SharedGraphicsCore::drawThemeToggle(cr_, guiModel_.themeToggleRect, currentTheme);
        gui::SharedGraphicsCore::drawWebRemoteBadge(cr_, guiModel_.webRemoteRect, currentTheme, guiModel_.modelCode);

        if (guiModel_.showSignalPath) {
            gui::SharedGraphicsCore::drawSignalPath(cr_, guiModel_.width, guiModel_.height, guiModel_.circuitDiagram, animPulse_, currentTheme);
        }

        cairo_surface_flush(backbuffer_);
        cairo_set_source_surface(origWinCr, backbuffer_, 0, 0);
        cairo_paint(origWinCr);
        cairo_surface_flush(surface_);
        XFlush(display_);
        return;
    }

    // 1. Draw Console Panel Chassis
    gui::SharedGraphicsCore::drawConsoleChassis(
        cr_,
        guiModel_.width,
        guiModel_.height,
        guiModel_.title.c_str(),
        guiModel_.subtitle.c_str(),
        guiModel_.modelCode.c_str(),
        currentTheme,
        guiModel_.isBottomScrewPushed,
        guiModel_.showSignalPath
    );

    // 1b. Draw Theme Toggle Badge ([ 📷 REAL | 📐 MANUAL ])
    gui::SharedGraphicsCore::drawThemeToggle(
        cr_,
        guiModel_.themeToggleRect,
        currentTheme
    );

    const bool isPod22 = (guiModel_.moduleIndex == 8 || guiModel_.modelCode == "POD22A" || guiModel_.modelCode == "POD22");

    if (!isPod22) {
        // 1c. Draw Web Remote Console URL Badge ([ 🟢 WEB: 127.0.0.1:8030/<slug> ])
        gui::SharedGraphicsCore::drawWebRemoteBadge(
            cr_,
            guiModel_.webRemoteRect,
            currentTheme,
            guiModel_.modelCode
        );
    }

    // 2. Draw Knobs (For POD22, knobs live inside the config drawer)
    if (!isPod22 || guiModel_.isConfigOpen) {
        for (size_t i = 0; i < guiModel_.knobs.size(); ++i) {
            auto& knob = guiModel_.knobs[i];
            if (instance_) {
                double curVal = 0.0;
                if (instance_->paramsGetValue(knob.paramId, &curVal)) {
                    knob.currentVal = curVal;
                }
            }
            const bool isDragging = (static_cast<int>(i) == activeKnobIndex_);
            gui::SharedGraphicsCore::drawKnob(cr_, knob, false, isDragging, currentTheme);
        }
    }

    // 3. Draw Buttons (For POD22, buttons live inside the config drawer)
    if (!isPod22 || guiModel_.isConfigOpen) {
        for (auto& btn : guiModel_.buttons) {
            if (instance_) {
                double curVal = 0.0;
                if (instance_->paramsGetValue(btn.paramId, &curVal)) {
                    btn.state = (curVal >= 0.5);
                }
            }
            gui::SharedGraphicsCore::drawButton(cr_, btn, false, currentTheme);
        }
    }

    // 3b. Draw Penny & Giles Console Faders
    for (size_t i = 0; i < guiModel_.faders.size(); ++i) {
        auto& fader = guiModel_.faders[i];
        if (instance_) {
            double curVal = 0.0;
            if (instance_->paramsGetValue(fader.paramId, &curVal)) {
                fader.currentVal = curVal;
            }
        }
        const bool isDragging = (static_cast<int>(i) == activeFaderIndex_);
        gui::SharedGraphicsCore::drawFader(cr_, fader, false, isDragging, currentTheme);
    }

    // 4. Draw Meters (POD22 57-segment bargraphs & Phase)
    if (guiModel_.hasMeters) {
        if (isPod22) {
            float vu64[64] = { 0 };
            float ppm64[64] = { 0 };
            float peak64[64] = { 0 };
            bool sticky64[64] = { false };
            vu64[0] = -14.2f; vu64[1] = -14.8f;
            ppm64[0] = -10.0f; ppm64[1] = -10.6f;
            peak64[0] = -3.0f; peak64[1] = -3.2f;
            vu64[2] = -12.0f; vu64[3] = -18.5f; vu64[4] = -16.0f; vu64[5] = -16.2f;
            for (int ch = 6; ch < 64; ++ch) {
                vu64[ch] = -24.0f + 14.0f * std::sin(ch * 0.45f);
                ppm64[ch] = vu64[ch] + 3.0f;
                peak64[ch] = vu64[ch] + 5.0f;
            }
            gui::SharedGraphicsCore::drawPod22Panel(
                cr_, guiModel_.width, guiModel_.height,
                guiModel_.podChannelMode, guiModel_.isConfigOpen,
                vu64, ppm64, peak64, sticky64, 0.92f, guiModel_, currentTheme
            );
        } else {
            int vuL = 36, ppmL = 42, peakL = 48;
            int vuR = 34, ppmR = 40, peakR = 47;
            gui::SharedGraphicsCore::drawMeter57(
                cr_,
                guiModel_.vuMeterRect.x, guiModel_.vuMeterRect.y,
                guiModel_.vuMeterRect.w, guiModel_.vuMeterRect.h,
                vuL, ppmL, peakL, false, currentTheme
            );
            gui::SharedGraphicsCore::drawMeter57(
                cr_,
                guiModel_.ppmMeterRect.x, guiModel_.ppmMeterRect.y,
                guiModel_.ppmMeterRect.w, guiModel_.ppmMeterRect.h,
                vuR, ppmR, peakR, false, currentTheme
            );
            gui::SharedGraphicsCore::drawCorrelationBar(
                cr_,
                guiModel_.correlationRect.x, guiModel_.correlationRect.y,
                guiModel_.correlationRect.w, guiModel_.correlationRect.h,
                2, currentTheme // +1 in-phase
            );
        }
    }

    // 4b. Draw Dual Vertical Edgewise Meters (Compressors, Limiters, Gates)
    if (guiModel_.hasEdgewiseMeters) {
        const float grNeedle = 1.0f - 0.12f * (0.5f + 0.5f * std::sin(animPulse_ * 2.2f));
        const float outNeedle = 0.65f + 0.15f * std::sin(animPulse_ * 1.7f);
        gui::SharedGraphicsCore::drawVerticalEdgewiseMeter(
            cr_,
            guiModel_.edgewiseMeter1Rect.x, guiModel_.edgewiseMeter1Rect.y,
            guiModel_.edgewiseMeter1Rect.w, guiModel_.edgewiseMeter1Rect.h,
            grNeedle,
            guiModel_.edgewiseMeter1Label.c_str(),
            currentTheme
        );
        gui::SharedGraphicsCore::drawVerticalEdgewiseMeter(
            cr_,
            guiModel_.edgewiseMeter2Rect.x, guiModel_.edgewiseMeter2Rect.y,
            guiModel_.edgewiseMeter2Rect.w, guiModel_.edgewiseMeter2Rect.h,
            outNeedle,
            guiModel_.edgewiseMeter2Label.c_str(),
            currentTheme
        );
    }

    // 4c. Draw Intercom Station Controls (M7880)
    if (guiModel_.isIntercomStation) {
        gui::SharedGraphicsCore::drawGooseneckConnector(
            cr_, guiModel_.gooseneckRect, false, currentTheme
        );
        gui::SharedGraphicsCore::drawSpeakerGrille(
            cr_, guiModel_.speakerGrilleRect, currentTheme
        );
        float duckDb = 0.0f;
        if (instance_) {
            double dd = 0.0;
            if (instance_->paramsGetValue(3, &dd)) {
                duckDb = static_cast<float>(dd);
            }
        }
        gui::SharedGraphicsCore::drawDuckingMeter(
            cr_, guiModel_.duckingMeterRect, duckDb, currentTheme
        );

        for (auto& key : guiModel_.intercomKeys) {
            if (instance_) {
                double talkVal = 0.0, listenVal = 0.0;
                if (instance_->paramsGetValue(13 + key.keyIndex, &talkVal)) {
                    key.talkActive = (talkVal >= 0.5);
                    key.redTally = key.talkActive;
                }
                if (instance_->paramsGetValue(23 + key.keyIndex, &listenVal)) {
                    key.listenActive = (listenVal >= 0.5);
                    key.greenTally = key.listenActive;
                }
            }
            gui::SharedGraphicsCore::drawIntercomKey(cr_, key, currentTheme);
        }
    }

    // 5. Draw Interactive Signal Path Architecture (Displayed when user pushes the bottom screw)
    if (guiModel_.showSignalPath) {
        gui::SharedGraphicsCore::drawSignalPath(
            cr_,
            guiModel_.width,
            guiModel_.height,
            guiModel_.circuitDiagram,
            animPulse_,
            currentTheme
        );
    }

    cairo_surface_flush(backbuffer_);
    cairo_set_source_surface(origWinCr, backbuffer_, 0, 0);
    cairo_paint(origWinCr);
    cairo_surface_flush(surface_);
    XFlush(display_);
}

void ClapGuiAdapter::handleMouseDown(int x, int y, int button) {
    if (button != 1) return; // Left click

    // 0. Check Bottom Screw Click (Easter Egg: push bottom screw to toggle Signal Path display)
    const float screwX = guiModel_.width * 0.5f;
    const float screwY = guiModel_.height - 14.0f;
    const float distSq = (x - screwX) * (x - screwX) + (y - screwY) * (y - screwY);
    if (distSq <= 24.0f * 24.0f || guiModel_.bottomScrewRect.contains(static_cast<float>(x), static_cast<float>(y))) {
        guiModel_.showSignalPath = !guiModel_.showSignalPath;
        guiModel_.isBottomScrewPushed = true;
        triggerRedraw();
        return;
    }

    // If Signal Path is active and user clicks anywhere inside the overlay / dismiss banner, close it
    if (guiModel_.showSignalPath) {
        guiModel_.showSignalPath = false;
        triggerRedraw();
        return;
    }

    const bool isPod22 = (guiModel_.moduleIndex == 8 || guiModel_.modelCode == "POD22A" || guiModel_.modelCode == "POD22");
    if (isPod22) {
        if (guiModel_.configToggleRect.contains(static_cast<float>(x), static_cast<float>(y))) {
            guiModel_.isConfigOpen = !guiModel_.isConfigOpen;
            triggerRedraw();
            return;
        }
        if (guiModel_.isConfigOpen && guiModel_.configCloseRect.contains(static_cast<float>(x), static_cast<float>(y))) {
            guiModel_.isConfigOpen = false;
            triggerRedraw();
            return;
        }
        for (int mIdx = 0; mIdx < 4; ++mIdx) {
            if (guiModel_.modePillRects[mIdx].contains(static_cast<float>(x), static_cast<float>(y))) {
                guiModel_.podChannelMode = mIdx;
                wbs::gui::updatePod22Layout(guiModel_);
                if (display_ && window_) {
                    XResizeWindow(display_, window_, static_cast<unsigned int>(guiModel_.width), static_cast<unsigned int>(guiModel_.height));
                }
                triggerRedraw();
                return;
            }
        }
        if (!guiModel_.isConfigOpen) {
            if (guiModel_.themeToggleRect.contains(static_cast<float>(x), static_cast<float>(y))) {
                guiModel_.theme = (guiModel_.theme == gui::AestheticTheme::PhotoRealisticHardware)
                    ? gui::AestheticTheme::TechnicalManualDrawing
                    : gui::AestheticTheme::PhotoRealisticHardware;
                triggerRedraw();
                return;
            }
            if (guiModel_.webRemoteRect.contains(static_cast<float>(x), static_cast<float>(y))) {
                char cmd[256];
                std::string slug = guiModel_.modelCode;
                std::transform(slug.begin(), slug.end(), slug.begin(), [](unsigned char c){ return std::tolower(c); });
                if (slug.rfind("wbs_", 0) == 0) slug = slug.substr(4);
                if (instance_) {
                    std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s?instance=%u&view=focus' &", slug.c_str(), instance_->getInstanceId());
                } else {
                    std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s' &", slug.c_str());
                }
                int ret = system(cmd);
                (void)ret;
                return;
            }
            return;
        }
    }

    // Check theme toggle hit ([ 📷 REAL | 📐 MANUAL ])
    if (guiModel_.themeToggleRect.contains(static_cast<float>(x), static_cast<float>(y))) {
        guiModel_.theme = (guiModel_.theme == gui::AestheticTheme::PhotoRealisticHardware)
            ? gui::AestheticTheme::TechnicalManualDrawing
            : gui::AestheticTheme::PhotoRealisticHardware;
        triggerRedraw();
        return;
    }

    // Check web console badge hit (click to open http://127.0.0.1:8030/<slug> in browser targeted to JUST this channel)
    if (guiModel_.webRemoteRect.contains(static_cast<float>(x), static_cast<float>(y))) {
        char cmd[256];
        std::string slug = guiModel_.modelCode;
        std::transform(slug.begin(), slug.end(), slug.begin(), [](unsigned char c){ return std::tolower(c); });
        if (slug.rfind("wbs_", 0) == 0) slug = slug.substr(4);

        if (instance_) {
            std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s?instance=%u&view=focus' &", slug.c_str(), instance_->getInstanceId());
        } else {
            std::snprintf(cmd, sizeof(cmd), "xdg-open 'http://127.0.0.1:8030/%s' &", slug.c_str());
        }
        int ret = system(cmd);
        (void)ret;
        return;
    }

    // Matrix Meters (XTM32 & XTM64): Check meter selection and free-form dragging
    if (guiModel_.modelCode == "XTM32") {
        auto* proc = instance_ ? static_cast<xtm32::XTM32PluginProcessor*>(instance_->getProcessor()) : nullptr;
        if (proc) {
            int meterIdx = proc->getMatrixState().findMeterAt(static_cast<float>(x), static_cast<float>(y));
            if (meterIdx >= 0) {
                proc->getMatrixState().selectMeter(meterIdx, false);
                proc->getMatrixState().startDrag(meterIdx, static_cast<float>(x), static_cast<float>(y));
                triggerRedraw();
                return;
            }
        }
    } else if (guiModel_.modelCode == "XTM64") {
        auto* proc = instance_ ? static_cast<xtm64::XTM64PluginProcessor*>(instance_->getProcessor()) : nullptr;
        if (proc) {
            int meterIdx = proc->getMatrixState().findMeterAt(static_cast<float>(x), static_cast<float>(y));
            if (meterIdx >= 0) {
                proc->getMatrixState().selectMeter(meterIdx, false);
                proc->getMatrixState().startDrag(meterIdx, static_cast<float>(x), static_cast<float>(y));
                triggerRedraw();
                return;
            }
        }
    }

    // Check knob hit (iterate in reverse to prioritize top/inner concentric knobs)
    for (int i = static_cast<int>(guiModel_.knobs.size()) - 1; i >= 0; --i) {
        const auto& knob = guiModel_.knobs[static_cast<size_t>(i)];
        const float dx = x - knob.centerX;
        const float dy = y - knob.centerY;
        if (std::sqrt(dx * dx + dy * dy) <= (knob.radius + 6.0f)) {
            activeKnobIndex_ = i;
            dragStartY_ = static_cast<float>(y);
            dragStartVal_ = knob.currentVal;
            triggerRedraw();
            return;
        }
    }

    // Check button hit
    for (auto& btn : guiModel_.buttons) {
        if (btn.bounds.contains(static_cast<float>(x), static_cast<float>(y))) {
            btn.state = !btn.state;
            const double newVal = btn.state ? 1.0 : 0.0;
            if (instance_) {
                instance_->applyParameterPublic(btn.paramId, newVal);
            }

            if (guiModel_.modelCode == "XTM32" || guiModel_.modelCode == "XTM64") {
                xtm_matrix::XtmMatrixState* st = nullptr;
                if (guiModel_.modelCode == "XTM32") {
                    auto* p = instance_ ? static_cast<xtm32::XTM32PluginProcessor*>(instance_->getProcessor()) : nullptr;
                    if (p) st = &p->getMatrixState();
                } else {
                    auto* p = instance_ ? static_cast<xtm64::XTM64PluginProcessor*>(instance_->getProcessor()) : nullptr;
                    if (p) st = &p->getMatrixState();
                }
                if (st) {
                    if (btn.label == "ARRANGE") {
                        st->autoArrangeGrid(65.0f, 40.0f, guiModel_.width - 130.0f, guiModel_.height - 100.0f);
                    } else if (btn.label == "SELECT ALL") {
                        if (st->getSelectedMeterIndex() >= 0) st->deselectAll();
                        else st->selectAll();
                    } else if (btn.label == "SUM +") {
                        int sel = st->getSelectedMeterIndex();
                        if (sel >= 0 && sel < static_cast<int>(st->getMeterCount())) {
                            auto& m = st->getMeters()[sel];
                            uint32_t nextCh = m.assignedChannels.empty() ? 0 : (m.assignedChannels.back() + 1);
                            st->addChannelToMeter(sel, nextCh);
                        }
                    } else if (btn.label == "CLEAR") {
                        int sel = st->getSelectedMeterIndex();
                        if (sel >= 0) st->clearMeterChannels(sel);
                    }
                }
            }

            triggerRedraw();
            return;
        }
    }

    // Check Intercom Key hit (M7880)
    if (guiModel_.isIntercomStation) {
        for (auto& key : guiModel_.intercomKeys) {
            if (key.bounds.contains(static_cast<float>(x), static_cast<float>(y))) {
                const bool isLowerPaddle = (static_cast<float>(y) >= (key.bounds.y + 36.0f));
                if (isLowerPaddle) {
                    key.talkActive = !key.talkActive;
                    key.redTally = key.talkActive;
                    if (instance_) {
                        instance_->applyParameterPublic(13 + key.keyIndex, key.talkActive ? 1.0 : 0.0);
                    }
                } else {
                    key.listenActive = !key.listenActive;
                    key.greenTally = key.listenActive;
                    if (instance_) {
                        instance_->applyParameterPublic(23 + key.keyIndex, key.listenActive ? 1.0 : 0.0);
                    }
                }
                triggerRedraw();
                return;
            }
        }
    }

    // Check fader hit (Penny & Giles console faders)
    for (size_t i = 0; i < guiModel_.faders.size(); ++i) {
        auto& fader = guiModel_.faders[i];
        const gui::Rect& tb = fader.trackBounds;
        const double norm = std::clamp((fader.currentVal - fader.minVal) / (fader.maxVal - fader.minVal), 0.0, 1.0);
        const float thumbY = tb.y + tb.h - static_cast<float>(norm) * tb.h;
        const gui::Rect thumbHit{ tb.x - 12.0f, thumbY - 18.0f, tb.w + 24.0f, 36.0f };
        const gui::Rect trackHit{ tb.x - 15.0f, tb.y - 10.0f, tb.w + 30.0f, tb.h + 20.0f };

        if (thumbHit.contains(static_cast<float>(x), static_cast<float>(y)) ||
            trackHit.contains(static_cast<float>(x), static_cast<float>(y))) {
            activeFaderIndex_ = static_cast<int>(i);
            const float relY = std::clamp((tb.y + tb.h - static_cast<float>(y)) / tb.h, 0.0f, 1.0f);
            const double newVal = fader.minVal + relY * (fader.maxVal - fader.minVal);
            fader.currentVal = newVal;
            if (instance_) {
                instance_->applyParameterPublic(fader.paramId, newVal);
            }
            triggerRedraw();
            return;
        }
    }
}

void ClapGuiAdapter::handleMouseUp(int /*x*/, int /*y*/, int button) {
    if (button == 1) {
        if (guiModel_.modelCode == "XTM32") {
            auto* proc = instance_ ? static_cast<xtm32::XTM32PluginProcessor*>(instance_->getProcessor()) : nullptr;
            if (proc) proc->getMatrixState().endDrag();
        } else if (guiModel_.modelCode == "XTM64") {
            auto* proc = instance_ ? static_cast<xtm64::XTM64PluginProcessor*>(instance_->getProcessor()) : nullptr;
            if (proc) proc->getMatrixState().endDrag();
        }

        activeKnobIndex_ = -1;
        activeFaderIndex_ = -1;
        if (guiModel_.isBottomScrewPushed) {
            guiModel_.isBottomScrewPushed = false;
        }
        triggerRedraw();
    }
}

void ClapGuiAdapter::handleMouseMove(int x, int y) {
    // Check Matrix Meters dragging
    if (guiModel_.modelCode == "XTM32") {
        auto* proc = instance_ ? static_cast<xtm32::XTM32PluginProcessor*>(instance_->getProcessor()) : nullptr;
        if (proc && proc->getMatrixState().getDraggingMeterIndex() >= 0) {
            proc->getMatrixState().updateDrag(static_cast<float>(x), static_cast<float>(y), guiModel_.width, guiModel_.height);
            triggerRedraw();
            return;
        }
    } else if (guiModel_.modelCode == "XTM64") {
        auto* proc = instance_ ? static_cast<xtm64::XTM64PluginProcessor*>(instance_->getProcessor()) : nullptr;
        if (proc && proc->getMatrixState().getDraggingMeterIndex() >= 0) {
            proc->getMatrixState().updateDrag(static_cast<float>(x), static_cast<float>(y), guiModel_.width, guiModel_.height);
            triggerRedraw();
            return;
        }
    }
    if (activeFaderIndex_ >= 0 && activeFaderIndex_ < static_cast<int>(guiModel_.faders.size())) {
        auto& fader = guiModel_.faders[activeFaderIndex_];
        const gui::Rect& tb = fader.trackBounds;
        const float relY = std::clamp((tb.y + tb.h - static_cast<float>(y)) / tb.h, 0.0f, 1.0f);
        const double newVal = fader.minVal + relY * (fader.maxVal - fader.minVal);
        fader.currentVal = newVal;
        if (instance_) {
            instance_->applyParameterPublic(fader.paramId, newVal);
        }
        triggerRedraw();
        return;
    }

    if (activeKnobIndex_ >= 0 && activeKnobIndex_ < static_cast<int>(guiModel_.knobs.size())) {
        auto& knob = guiModel_.knobs[activeKnobIndex_];
        const float dy = dragStartY_ - y;
        const double range = knob.maxVal - knob.minVal;
        const double delta = (dy / 150.0) * range;
        double targetVal = std::clamp(dragStartVal_ + delta, knob.minVal, knob.maxVal);
        if (knob.isStepped) {
            targetVal = std::round(targetVal);
        }
        knob.currentVal = targetVal;
        if (instance_) {
            instance_->applyParameterPublic(knob.paramId, targetVal);
        }
        triggerRedraw();
    }
}

} // namespace wbs::clap
