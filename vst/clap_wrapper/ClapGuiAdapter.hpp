#pragma once

#include <clap/clap.h>
#include "../core/GuiTypes.hpp"
#include "../core/ModuleGuiLayouts.hpp"
#include "../core/SharedGraphicsCore.hpp"

#include <X11/Xlib.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>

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
#include <thread>
#include <atomic>
#include <mutex>

namespace wbs::clap {

class ClapPluginInstance;

class ClapGuiAdapter {
public:
    explicit ClapGuiAdapter(ClapPluginInstance* instance, uint32_t moduleIndex);
    ~ClapGuiAdapter();

    const clap_plugin_gui_t* getGuiExtension() const { return &guiExt_; }

    bool isApiSupported(const char* api, bool is_floating);
    bool getPreferredApi(const char** api, bool* is_floating);
    bool create(const char* api, bool is_floating);
    void destroy();
    bool setScale(double scale);
    bool getSize(uint32_t* width, uint32_t* height);
    bool canResize();
    bool getResizeHints(clap_gui_resize_hints_t* hints);
    bool adjustSize(uint32_t* width, uint32_t* height);
    bool setSize(uint32_t width, uint32_t height);
    bool setParent(const clap_window_t* window);
    bool setTransient(const clap_window_t* window);
    void suggestTitle(const char* title);
    bool show();
    bool hide();

    void triggerRedraw();

private:
    void eventLoop();
    void renderFrame();
    void handleMouseDown(int x, int y, int button);
    void handleMouseUp(int x, int y, int button);
    void handleMouseMove(int x, int y);

    ClapPluginInstance* instance_;
    uint32_t moduleIndex_;
    gui::PluginGuiModel guiModel_;

    clap_plugin_gui_t guiExt_{};

    Display* display_{ nullptr };
    Window parentWindow_{ 0 };
    Window window_{ 0 };
    cairo_surface_t* surface_{ nullptr };
    cairo_t* cr_{ nullptr };
    cairo_surface_t* backbuffer_{ nullptr };
    cairo_t* backbufferCr_{ nullptr };
    void ensureBackbuffer();

    std::thread eventThread_;
    std::atomic<bool> isRunning_{ false };
    std::mutex renderMutex_;

    int activeKnobIndex_{ -1 };
    int activeFaderIndex_{ -1 };
    float dragStartY_{ 0.0f };
    double dragStartVal_{ 0.0 };
    float animPulse_{ 0.0f };
};

} // namespace wbs::clap
