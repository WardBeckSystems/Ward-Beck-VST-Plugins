#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace wbs::gui {

struct Color {
    double r{ 0.0 };
    double g{ 0.0 };
    double b{ 0.0 };
    double a{ 1.0 };

    static constexpr Color fromRgb(int r, int g, int b, double a = 1.0) {
        return Color{ r / 255.0, g / 255.0, b / 255.0, a };
    }
};

// Ward-Beck Systems Classic Hardware Color Palette
namespace Palette {
    constexpr Color BackgroundDark   = Color{ 0.11, 0.12, 0.14, 1.0 }; // Studio Console Charcoal
    constexpr Color BackgroundPanel  = Color{ 0.16, 0.17, 0.20, 1.0 }; // Module Faceplate
    constexpr Color PanelBevelLight  = Color{ 0.26, 0.28, 0.32, 1.0 };
    constexpr Color PanelBevelDark   = Color{ 0.07, 0.08, 0.09, 1.0 };
    constexpr Color TextGold         = Color{ 0.90, 0.78, 0.45, 1.0 }; // Vintage WBS Silk-screen Gold
    constexpr Color TextWhite        = Color{ 0.92, 0.93, 0.95, 1.0 };
    constexpr Color TextDim          = Color{ 0.55, 0.58, 0.62, 1.0 };
    constexpr Color TextDark         = Color{ 0.12, 0.13, 0.15, 1.0 }; // Technical Drawing CAD Black
    constexpr Color KnobBakelite     = Color{ 0.08, 0.08, 0.09, 1.0 }; // Daven Fluted Bakelite
    constexpr Color KnobSkirtSilver  = Color{ 0.78, 0.80, 0.83, 1.0 }; // Brushed Aluminum Skirt
    constexpr Color IndicatorLine    = Color{ 0.95, 0.95, 0.95, 1.0 };
    constexpr Color LedGreen         = Color{ 0.15, 0.90, 0.25, 1.0 }; // Audio Active
    constexpr Color LedAmber         = Color{ 0.98, 0.65, 0.10, 1.0 }; // Caution / Warning
    constexpr Color LedRed           = Color{ 0.95, 0.18, 0.18, 1.0 }; // Overload / Clip
    constexpr Color CopperWire       = Color{ 0.85, 0.50, 0.20, 1.0 }; // Inductor / Transformer Wire
    constexpr Color CircuitNodeBg    = Color{ 0.12, 0.14, 0.18, 0.95 }; // Schematic Block Background
    constexpr Color CircuitBorder    = Color{ 0.35, 0.42, 0.55, 1.0 }; // Schematic Outline
    constexpr Color CircuitHighlight = Color{ 0.95, 0.72, 0.22, 1.0 }; // Signal Flow Pulse

    // WBS ELMA & Select Series Palette (from OPEN-AIR library)
    constexpr Color WbsGreen         = Color{ 0.00, 0.90, 0.46, 1.0 }; // Select Series broadcast green (#00E676)
    constexpr Color ElmaBlue         = Color{ 0.16, 0.32, 0.88, 1.0 }; // Swiss Cobalt Blue (#2A52E0)
    constexpr Color ElmaRed          = Color{ 0.83, 0.18, 0.18, 1.0 }; // Crimson Red (#D32F2F)
    constexpr Color ElmaGreen        = Color{ 0.18, 0.49, 0.20, 1.0 }; // Emerald Green (#2E7D32)
    constexpr Color ElmaAmber        = Color{ 0.98, 0.55, 0.00, 1.0 }; // Amber Orange (#FB8C00)
    constexpr Color ElmaYellow       = Color{ 0.99, 0.85, 0.21, 1.0 }; // Broadcast Yellow (#FDD835)
    constexpr Color ElmaSlate        = Color{ 0.16, 0.18, 0.19, 1.0 }; // Dark Slate (#2A2D30)
    constexpr Color ElmaGray         = Color{ 0.81, 0.82, 0.84, 1.0 }; // Instrument Light Gray (#CFD2D6)
    constexpr Color ElmaCyan         = Color{ 0.00, 0.67, 0.76, 1.0 }; // Cyan (#00ACC1)
    constexpr Color PureBlackBakelite = Color{ 0.05, 0.05, 0.06, 1.0 }; // Deep authentic black phenolic (#0D0E10)
    constexpr Color IvoryCream        = Color{ 0.92, 0.89, 0.82, 1.0 }; // Vintage broadcast ivory/cream pushbutton
    constexpr Color Chrome            = Color{ 0.78, 0.80, 0.82, 1.0 }; // Polished chrome / metal bat toggle
}

enum class KnobStyle {
    MarconiWingedFluted, // Vintage solid black Marconi fluted knob with pointer wing (M402, M406)
    MarconiInnerFluted,  // Concentric inner fluted cylindrical knob with line indicator (M402, M406)
    DavenFlutedStepped, // Daven stepped bakelite with silver skirt (M402, M462)
    AluminumCollet,     // Continuous precision collet knob with colored cap
    WbsElmaRegular,     // WBS-ELMA Swiss fluted knob with colored cap inset (OPEN-AIR)
    WbsElmaWing,        // WBS-ELMA with wing lever tab (single or dual wing)
    WbsElmaPointer,     // WBS-ELMA with triangular pointer tip
    WbsColletFluted,    // Fluted collet knob with pointer wing (M405D)
    ThumbWheelSlider    // Edge-mount thumbwheel
};

enum class AestheticTheme : uint8_t {
    PhotoRealisticHardware = 0, // Authentic studio grey brushed metal, 3D fluted bakelite, warm meter glow, cast screws
    TechnicalManualDrawing = 1  // Clean CAD blueprint / manual illustration line drawing, silkscreen markings
};

enum class ButtonStyle {
    LatchingPush,       // Square broadcast illuminated pushbutton
    MomentaryPush,      // Round transient button
    ToggleSwitch        // Chrome miniature bat lever switch
};

struct Rect {
    float x{ 0.0f };
    float y{ 0.0f };
    float w{ 0.0f };
    float h{ 0.0f };

    bool contains(float px, float py) const noexcept {
        return px >= x && px <= (x + w) && py >= y && py <= (y + h);
    }
};

struct GuiKnobControl {
    uint32_t paramId{ 0 };
    std::string label;
    std::string unit;
    float centerX{ 0.0f };
    float centerY{ 0.0f };
    float radius{ 24.0f };
    double minVal{ 0.0 };
    double maxVal{ 1.0 };
    double currentVal{ 0.0 };
    bool isStepped{ false };
    KnobStyle style{ KnobStyle::DavenFlutedStepped };
    Color capColor{ Palette::KnobSkirtSilver };
    bool dualWing{ false };
};

struct GuiButtonControl {
    uint32_t paramId{ 0 };
    std::string label;
    Rect bounds{};
    bool state{ false };
    ButtonStyle style{ ButtonStyle::LatchingPush };
    Color ledColor{ Palette::LedAmber };
};

struct GuiFaderControl {
    uint32_t paramId{ 0 };
    std::string label{ "LEVEL" };
    Rect trackBounds{}; // x, y, w, h of travel slot
    double minVal{ -70.0 };
    double maxVal{ 10.0 };
    double currentVal{ 0.0 };
};

struct GuiIntercomKey {
    uint32_t keyIndex{ 0 };
    std::string mnemonic{ "DIR " }; // 4 chars
    Rect bounds{};
    Rect paddleBounds{};
    bool talkActive{ false };
    bool listenActive{ false };
    bool greenTally{ false }; // Incoming call / listen active
    bool redTally{ false };   // Talk / PTT active
    bool isFunctionKey{ false }; // true for A-D
};

// Functional Circuit Diagram Block Definition
struct CircuitNode {
    std::string id;
    std::string title;
    std::string techDetail;
    Rect box;
    bool isActive{ true };
    Color borderColor{ Palette::CircuitBorder };
};

struct CircuitWire {
    std::string fromId;
    std::string toId;
    std::string signalAnnotation;
    bool isActive{ true };
};

struct CircuitDiagramModel {
    std::string modelCode;
    std::string circuitTitle;
    std::string theoreticalExplanation;
    std::vector<CircuitNode> nodes;
    std::vector<CircuitWire> wires;
};

} // namespace wbs::gui
