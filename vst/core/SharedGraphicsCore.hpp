#pragma once

#include "GuiTypes.hpp"
#include "BallisticsCore.hpp"
#include "XtmMatrixCore.hpp"
#include <cairo/cairo.h>

namespace wbs::gui {

struct PluginGuiModel;

class SharedGraphicsCore {
public:
    static void drawConsoleChassis(
        cairo_t* cr,
        float width,
        float height,
        const char* title,
        const char* subtitle,
        const char* modelCode,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware,
        bool isBottomScrewPushed = false,
        bool isSignalPathActive = false
    );

    static void drawThemeToggle(
        cairo_t* cr,
        const Rect& bounds,
        AestheticTheme theme
    );

    static void drawWebRemoteBadge(
        cairo_t* cr,
        const Rect& bounds,
        AestheticTheme theme,
        const std::string& modelCode = ""
    );

    static void drawKnob(
        cairo_t* cr,
        const GuiKnobControl& knob,
        bool isHovered = false,
        bool isDragging = false,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawButton(
        cairo_t* cr,
        const GuiButtonControl& btn,
        bool isHovered = false,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawFader(
        cairo_t* cr,
        const GuiFaderControl& fader,
        bool isHovered = false,
        bool isDragging = false,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawMeter57(
        cairo_t* cr,
        float x,
        float y,
        float w,
        float h,
        int vuSegments,
        int ppmDot,
        int peakDot,
        bool overload,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware,
        bool drawScale = true
    );

    static void drawCorrelationBar(
        cairo_t* cr,
        float x,
        float y,
        float w,
        float h,
        int segmentIndex, // -3 to +3
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawPod22Panel(
        cairo_t* cr,
        float w,
        float h,
        int podChannelMode, // 0 = Stereo (2-CH), 1 = 5.1 Surround, 2 = 32 Inputs, 3 = 64 Inputs
        bool isConfigOpen,
        const float* vuLevels,
        const float* ppmLevels,
        const float* peakHoldLevels,
        const bool* stickyOverloads,
        float correlation,
        const PluginGuiModel& model,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawAnalogMeter(
        cairo_t* cr,
        float x,
        float y,
        float w,
        float h,
        float needleNorm, // 0.0 to 1.0
        engine::MeterMovementStyle style = engine::MeterMovementStyle::TraditionalSimpson,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawVerticalEdgewiseMeter(
        cairo_t* cr,
        float x,
        float y,
        float w,
        float h,
        float needlePosition, // 1.0 (top) to 0.0 (bottom)
        const char* label,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawXtm4Panel(
        cairo_t* cr,
        float w,
        float h,
        float vuL,
        float rangeL,
        float vuR,
        float rangeR,
        float correlation,
        const char* displayText,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawXtm51Panel(
        cairo_t* cr,
        float w,
        float h,
        float vuL,
        float vuR,
        float vuC,
        float vuLfe,
        float vuLs,
        float vuRs,
        float correlation,
        const char* displayText,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawXtmMatrixPanel(
        cairo_t* cr,
        float w,
        float h,
        xtm_matrix::XtmMatrixState& matrixState,
        const char* title,
        const char* modelCode,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawM405DPanel(
        cairo_t* cr,
        float w,
        float h,
        float vuNorm,
        float ppmNorm,
        float rangeDbm,
        int inputSel = 0,
        int inputZ = 0,
        bool hpFilter = false,
        float hdstVol = 0.0f,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawM466Strip(
        cairo_t* cr,
        float originX,
        float originY,
        float w,
        float h,
        const char* channelLabel,
        float limThld,
        float sensDb,
        float limRls,
        float dsFreq,
        float compThld,
        float compSlope,
        float compRls,
        bool limIn,
        bool dsIn,
        bool grVuMode,
        bool compIn,
        bool insIn,
        bool led6,
        bool led12,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawM466MPanel(
        cairo_t* cr,
        float originX,
        float originY,
        float w,
        float h,
        float needleDb,
        bool isVuMode,
        bool hasTwoM466,
        bool isLinked,
        int compTieBus,
        int meterSource,
        const PluginGuiModel* model,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawM466Panel(
        cairo_t* cr,
        float w,
        float h,
        float limThld,
        float sensDb,
        float limRls,
        float dsFreq,
        float compThld,
        float compSlope,
        float compRls,
        bool limIn,
        bool dsIn,
        bool grVuMode,
        bool compIn,
        bool insIn,
        bool led6,
        bool led12,
        float grDb,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware,
        const PluginGuiModel* model = nullptr
    );

    static void drawM468Panel(
        cairo_t* cr,
        float w,
        float h,
        float dsFreq,
        float thresholdDb,
        float depthDb,
        float filterQ,
        float releaseSec,
        bool dsIn,
        bool listenMode,
        bool isSplitBand,
        bool insIn,
        bool sDetect,
        float grDb,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawCircuitDiagram(
        cairo_t* cr,
        float x,
        float y,
        float w,
        float h,
        const CircuitDiagramModel& diagram,
        float animPulse = 0.0f,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawSignalPath(
        cairo_t* cr,
        float width,
        float height,
        const CircuitDiagramModel& diagram,
        float animPulse = 0.0f,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawIntercomKey(
        cairo_t* cr,
        const GuiIntercomKey& key,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawSpeakerGrille(
        cairo_t* cr,
        const Rect& bounds,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawGooseneckConnector(
        cairo_t* cr,
        const Rect& bounds,
        bool active = false,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawDuckingMeter(
        cairo_t* cr,
        const Rect& bounds,
        float duckDb,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawM472Silkscreen(
        cairo_t* cr,
        float width,
        float height,
        int channelNum = 25,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    static void drawR257TurretPanel(
        cairo_t* cr,
        float w,
        float h,
        bool micOn,
        bool coughMute,
        bool talkback,
        float monitorDb,
        float headsetDb,
        int activeSource,
        bool spkMuted,
        float micSignalLevel = 0.55f,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware
    );

    // Vector SVG Generation for Web UI and Documentation (Defined Once, Drawn Once)
    static std::string renderModuleSvg(
        uint32_t moduleIndex,
        AestheticTheme theme = AestheticTheme::PhotoRealisticHardware,
        bool showSignalPath = false,
        int podChannelMode = 0,
        bool isConfigOpen = false
    );
};

} // namespace wbs::gui
