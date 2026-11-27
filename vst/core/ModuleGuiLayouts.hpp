#pragma once

#include "GuiTypes.hpp"
#include "CircuitDiagramDefinitions.hpp"
#include "BallisticsCore.hpp"

namespace wbs::gui {

struct PluginGuiModel {
    uint32_t moduleIndex{ 0 };
    std::string title;
    std::string subtitle;
    std::string modelCode;

    // Physical faceplate dimensions (Default: 7" x 1.6" ratio -> 176px x 770px = 4.375:1)
    float width{ 176.0f };
    float height{ 770.0f };

    std::vector<GuiKnobControl> knobs;
    std::vector<GuiButtonControl> buttons;
    std::vector<GuiFaderControl> faders;
    bool hasFader{ false };
    CircuitDiagramModel circuitDiagram;

    // 57-segment meter rects (POD22)
    Rect vuMeterRect{};
    Rect ppmMeterRect{};
    Rect correlationRect{};
    bool hasMeters{ false };

    // POD22 Multi-Channel Mode & Config Drawer
    int podChannelMode{ 0 }; // 0 = Stereo (2-CH), 1 = 5.1 Surround, 2 = 32 Inputs, 3 = 64 Inputs
    bool podIsTall{ false }; // For 32-CH: false = 1RU (180.0f) compact vertical meters, true = 3RU (420.0f) tall vertical meters
    Rect podTallToggleRect{ 375.0f, 12.0f, 62.0f, 22.0f };
    bool isConfigOpen{ false };
    Rect configToggleRect{};
    Rect configCloseRect{};
    Rect configPanelRect{};
    Rect modePillRects[4]{};

    // M466 & M466M Dual Module & Stereo Linking
    int m466ChannelCount{ 2 }; // 1 = Mono (1x M466 + M466M), 2 = Stereo Pair (2x M466 + M466M)
    bool m466StereoLinked{ true }; // True = Detector bus linked (max(cv1, cv2))
    int m466CompTieBus{ 1 }; // 0: Off, 1: Bus A, 2: Bus B
    int m466MeterSource{ 0 }; // 0: Ch 1, 1: Ch 2, 2: Bus Master
    bool m466IsVuMode{ false }; // false = Gain Reduction (Needle Falls), true = VU Level
    Rect m466LinkButtonRect{ 204.0f, 430.0f, 120.0f, 32.0f }; // Present ONLY when 2x M466 are present!
    Rect m466PairToggleRect{ 201.0f, 650.0f, 126.0f, 22.0f };
    Rect m466CompTieRects[3]{
        { 192.0f, 478.0f, 44.0f, 24.0f },
        { 242.0f, 478.0f, 44.0f, 24.0f },
        { 292.0f, 478.0f, 44.0f, 24.0f }
    };
    Rect m466MeterSourceRect{ 201.0f, 520.0f, 126.0f, 24.0f };
    Rect m466ZeroCalRect{ 252.0f, 574.0f, 24.0f, 24.0f };

    // Dual Vertical Edgewise VU Meters (Compressor, Limiter, Gate)
    bool hasEdgewiseMeters{ false };
    Rect edgewiseMeter1Rect{};
    Rect edgewiseMeter2Rect{};
    std::string edgewiseMeter1Label{ "GR dB" };
    std::string edgewiseMeter2Label{ "VU" };

    // Dual Round Analog Meters (XTM-4, MP4, AMS8)
    bool hasAnalogMeters{ false };
    std::vector<Rect> analogMeterRects;
    std::vector<engine::MeterMovementStyle> analogMeterStyles;

    bool isRackmount{ false };
    bool isCompositeConsole{ false };

    // Intercom Panel Controls (M7880)
    bool isIntercomStation{ false };
    std::vector<GuiIntercomKey> intercomKeys;
    Rect duckingMeterRect{};
    Rect speakerGrilleRect{};
    Rect gooseneckRect{};

    // Interactive Aesthetic Switcher ([ 📷 REAL | 📐 CAD ])
    AestheticTheme theme{ AestheticTheme::PhotoRealisticHardware };
    Rect themeToggleRect{ 25.0f, 726.0f, 126.0f, 22.0f };

    // Web Console Remote URL Badge ([ 🟢 WEB: 127.0.0.1:8030 ])
    Rect webRemoteRect{ 10.0f, 698.0f, 156.0f, 20.0f };

    // Interactive Signal Path / Schematic Easter Egg
    bool showSignalPath{ false };
    bool isBottomScrewPushed{ false };
    Rect bottomScrewRect{ 74.0f, 742.0f, 28.0f, 28.0f };
};

inline float getPod22Height(int mode, bool isTall = false) {
    switch (mode) {
        case 1: return 280.0f; // 5.1 Surround (2RU)
        case 2: return isTall ? 420.0f : 180.0f; // 32-CH Matrix: 1RU standard (fits 32 vertical meters) or 3RU tall if user specifies taller!
        case 3: return 580.0f; // 64-CH Matrix (4RU)
        case 0:
        default: return 180.0f; // 2-CH Stereo (1RU)
    }
}

inline void updatePod22Layout(PluginGuiModel& m) {
    m.height = getPod22Height(m.podChannelMode, m.podIsTall);
    m.themeToggleRect = { 720.0f, m.height - 32.0f, 110.0f, 22.0f };
    m.webRemoteRect = { 530.0f, m.height - 32.0f, 180.0f, 22.0f };
    m.bottomScrewRect = { 18.0f - 14.0f, m.height - 18.0f, 28.0f, 28.0f };
    m.configPanelRect = { 405.0f, 6.0f, 435.0f, m.height - 12.0f };
    m.podTallToggleRect = { 430.0f, 12.0f, 70.0f, 22.0f };
}

inline void updateM466Layout(PluginGuiModel& m) {
    m.knobs.clear();
    m.buttons.clear();

    const bool hasTwo = (m.m466ChannelCount >= 2);
    m.width = hasTwo ? 528.0f : 352.0f;
    m.height = 770.0f;

    // --- Channel 1 (X: 0 to 176) ---
    // Knobs (exact 1:1 match to R002 - M466.jpg)
    m.knobs.push_back({ 0, "LIMIT THLD", "dB", 48.0f, 155.0f, 18.0f, 0.0, 20.0, 10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });
    m.knobs.push_back({ 1, "COMP THLD", "dB", 48.0f, 432.0f, 18.0f, -20.0, 0.0, -10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
    m.knobs.push_back({ 2, "SENS", "dB", 126.0f, 104.0f, 18.0f, -10.0, 8.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaBlue });
    m.knobs.push_back({ 3, "LIM RLS", "s", 126.0f, 208.0f, 18.0f, 0.1, 5.0, 0.5, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });
    m.knobs.push_back({ 4, "DS - MG", "Hz", 126.0f, 318.0f, 23.0f, 1000.0, 6000.0, 3500.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaGreen });
    m.knobs.push_back({ 5, "SLOPE", ":1", 126.0f, 432.0f, 18.0f, 1.5, 5.0, 2.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
    m.knobs.push_back({ 6, "COMP RLS", "s", 126.0f, 532.0f, 18.0f, 0.2, 5.0, 1.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });

    // Buttons
    m.buttons.push_back({ 7, "LIM", { 38.0f, 226.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::WbsGreen });
    m.buttons.push_back({ 8, "DS", { 38.0f, 286.0f, 20.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaGreen });
    m.buttons.push_back({ 9, "GR/VU", { 38.0f, 342.0f, 20.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaBlue });
    m.buttons.push_back({ 10, "COMP", { 38.0f, 502.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::ElmaYellow });
    m.buttons.push_back({ 11, "INS", { 38.0f, 564.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::ElmaRed });

    // --- M466M Meter Module (X: 176 to 352) ---
    const float m466mX = 176.0f;
    m.m466CompTieRects[0] = { m466mX + 16.0f, 478.0f, 44.0f, 24.0f }; // Bus A
    m.m466CompTieRects[1] = { m466mX + 66.0f, 478.0f, 44.0f, 24.0f }; // Bus B
    m.m466CompTieRects[2] = { m466mX + 116.0f, 478.0f, 44.0f, 24.0f }; // Off
    m.m466MeterSourceRect = { m466mX + 25.0f, 520.0f, 126.0f, 24.0f };
    m.m466ZeroCalRect = { m466mX + 76.0f, 574.0f, 24.0f, 24.0f };
    m.m466PairToggleRect = { m466mX + 25.0f, 650.0f, 126.0f, 22.0f };

    // Link Button: Added ONLY when there are two M466s!
    if (hasTwo) {
        m.m466LinkButtonRect = { m466mX + 28.0f, 430.0f, 120.0f, 32.0f };
    } else {
        m.m466LinkButtonRect = { 0.0f, 0.0f, 0.0f, 0.0f };
    }

    // --- Channel 2 (X: 352 to 528, present only when 2x M466) ---
    if (hasTwo) {
        const float ch2X = 352.0f;
        // Knobs
        m.knobs.push_back({ 12, "LIMIT THLD", "dB", ch2X + 48.0f, 155.0f, 18.0f, 0.0, 20.0, 10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });
        m.knobs.push_back({ 13, "COMP THLD", "dB", ch2X + 48.0f, 432.0f, 18.0f, -20.0, 0.0, -10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
        m.knobs.push_back({ 14, "SENS", "dB", ch2X + 126.0f, 104.0f, 18.0f, -10.0, 8.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaBlue });
        m.knobs.push_back({ 15, "LIM RLS", "s", ch2X + 126.0f, 208.0f, 18.0f, 0.1, 5.0, 0.5, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });
        m.knobs.push_back({ 16, "DS - MG", "Hz", ch2X + 126.0f, 318.0f, 23.0f, 1000.0, 6000.0, 3500.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaGreen });
        m.knobs.push_back({ 17, "SLOPE", ":1", ch2X + 126.0f, 432.0f, 18.0f, 1.5, 5.0, 2.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
        m.knobs.push_back({ 18, "COMP RLS", "s", ch2X + 126.0f, 532.0f, 18.0f, 0.2, 5.0, 1.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });

        // Buttons
        m.buttons.push_back({ 19, "LIM", { ch2X + 38.0f, 226.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::WbsGreen });
        m.buttons.push_back({ 20, "DS", { ch2X + 38.0f, 286.0f, 20.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaGreen });
        m.buttons.push_back({ 21, "GR/VU", { ch2X + 38.0f, 342.0f, 20.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaBlue });
        m.buttons.push_back({ 22, "COMP", { ch2X + 38.0f, 502.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::ElmaYellow });
        m.buttons.push_back({ 23, "INS", { ch2X + 38.0f, 564.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::ElmaRed });
    }

    // Common Bottom Badges
    m.themeToggleRect = { (m.width - 126.0f) * 0.5f, 726.0f, 126.0f, 22.0f };
    m.webRemoteRect = { (m.width - 180.0f) * 0.5f, 698.0f, 180.0f, 20.0f };
    m.bottomScrewRect = { m.width * 0.5f - 14.0f, 756.0f - 14.0f, 28.0f, 28.0f };
}

inline PluginGuiModel createPluginGuiModel(uint32_t moduleIndex) {
    PluginGuiModel m;
    m.moduleIndex = moduleIndex;
    m.width = 176.0f;
    m.height = 770.0f;
    m.circuitDiagram = getCircuitDiagramForModule(moduleIndex);
    m.bottomScrewRect = { 88.0f - 14.0f, 756.0f - 14.0f, 28.0f, 28.0f };

    switch (moduleIndex) {
        case 0: { // M404 / M464 Filter (176 x 770)
            m.title = "M404 Cutoff Filter";
            m.subtitle = "18 dB/oct Cascaded Active Filters";
            m.modelCode = "M404";

            // HPF Section
            m.knobs.push_back({ 0, "HPF FREQ", "Hz", 88.0f, 115.0f, 24.0f, 20.0, 400.0, 20.0, false, KnobStyle::WbsElmaWing, Palette::ElmaSlate });
            m.buttons.push_back({ 2, "HPF BYPASS", { 43.0f, 175.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            // LPF Section
            m.knobs.push_back({ 1, "LPF FREQ", "Hz", 88.0f, 260.0f, 24.0f, 4000.0, 25000.0, 25000.0, false, KnobStyle::WbsElmaWing, Palette::ElmaSlate });
            m.buttons.push_back({ 3, "LPF BYPASS", { 43.0f, 320.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            // Drive Section
            m.knobs.push_back({ 4, "IRON DRIVE", "dB", 88.0f, 410.0f, 22.0f, -18.0, 18.0, 0.0, false, KnobStyle::WbsElmaPointer, Palette::CopperWire });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 1: { // M402 Stepped EQ (176 x 770, Discrete L-C console EQ)
            m.title = "M402 Stepped EQ";
            m.subtitle = "Discrete L-C Stepped Console EQ (Dual-Concentric Marconi Controls)";
            m.modelCode = "M402";

            // High Band: Outer Marconi Winged Gain + Inner Marconi Fluted Freq
            m.knobs.push_back({ 5, "HF GAIN", "dB", 88.0f, 125.0f, 26.0f, -15.0, 15.0, 0.0, false, KnobStyle::MarconiWingedFluted, Palette::PureBlackBakelite });
            m.knobs.push_back({ 4, "HF STEP", "step", 88.0f, 125.0f, 18.0f, 0.0, 2.0, 1.0, true, KnobStyle::MarconiInnerFluted, Palette::PureBlackBakelite });

            // Presence / Mid Band: Outer Marconi Winged Gain + Inner Marconi Fluted Freq
            m.knobs.push_back({ 3, "MID GAIN", "dB", 88.0f, 265.0f, 26.0f, -10.0, 10.0, 0.0, false, KnobStyle::MarconiWingedFluted, Palette::PureBlackBakelite });
            m.knobs.push_back({ 2, "MID STEP", "step", 88.0f, 265.0f, 18.0f, 0.0, 4.0, 2.0, true, KnobStyle::MarconiInnerFluted, Palette::PureBlackBakelite });

            // Low Band: Outer Marconi Winged Gain + Inner Marconi Fluted Freq/Cut
            m.knobs.push_back({ 1, "LF GAIN", "dB", 88.0f, 405.0f, 26.0f, -15.0, 15.0, 0.0, false, KnobStyle::MarconiWingedFluted, Palette::PureBlackBakelite });
            m.knobs.push_back({ 0, "LF STEP", "step", 88.0f, 405.0f, 18.0f, 0.0, 2.0, 1.0, true, KnobStyle::MarconiInnerFluted, Palette::PureBlackBakelite });

            // Saturation & Vintage Controls
            m.knobs.push_back({ 7, "IRON SAT", "%", 88.0f, 525.0f, 18.0f, 0.0, 100.0, 25.0, false, KnobStyle::MarconiInnerFluted, Palette::PureBlackBakelite });
            m.buttons.push_back({ 6, "60Hz NOTCH", { 68.0f, 580.0f, 40.0f, 28.0f }, false, ButtonStyle::ToggleSwitch, Palette::Chrome });
            m.buttons.push_back({ 8, "EQ IN", { 68.0f, 640.0f, 40.0f, 40.0f }, true, ButtonStyle::MomentaryPush, Palette::IvoryCream });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 2: { // M462A Channel EQ (176 x 770, matching M462A.jpg & M436L recall.dxf)
            m.title = "M462A Channel EQ";
            m.subtitle = "4-Band Broadcast ZDF State-Variable Console EQ";
            m.modelCode = "M462A";

            // Band 1: High Frequency (HF) - Top is Red
            m.knobs.push_back({ 6, "HF GAIN", "dB", 50.0f, 95.0f, 22.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });
            m.buttons.push_back({ 7, "HF SHELF", { 98.0f, 83.0f, 64.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            // Band 2: Mid Frequency (MID ZDF Parametric) - Mid is Yellow
            m.knobs.push_back({ 2, "MID FREQ", "Hz", 50.0f, 185.0f, 22.0f, 200.0, 7000.0, 1200.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
            m.knobs.push_back({ 4, "MID GAIN", "dB", 126.0f, 185.0f, 22.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaYellow });
            m.knobs.push_back({ 3, "MID Q", "", 88.0f, 260.0f, 18.0f, 0.6, 2.5, 1.2, false, KnobStyle::WbsElmaRegular, Palette::ElmaSlate });

            // Band 3: Low Frequency (LF) - Low is Green
            m.knobs.push_back({ 1, "LF GAIN", "dB", 50.0f, 345.0f, 22.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaGreen });
            m.buttons.push_back({ 0, "50/150", { 98.0f, 333.0f, 64.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 5, "LF SHELF", { 43.0f, 395.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            // Drive & Saturation
            m.knobs.push_back({ 8, "OPAMP SAT", "%", 88.0f, 480.0f, 22.0f, 0.0, 100.0, 20.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });

            // Master EQ In / Bypass Switch - RED button is eq ON
            m.buttons.push_back({ 9, "EQ IN", { 43.0f, 560.0f, 90.0f, 28.0f }, true, ButtonStyle::LatchingPush, Palette::LedRed });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 3: { // M462B Parametric EQ (176 x 770, matching M462B.jpg)
            m.title = "M462B Parametric EQ";
            m.subtitle = "4-Band Fully Parametric Console Equalizer";
            m.modelCode = "M462B";

            // Band 1: High (Top is Red)
            m.knobs.push_back({ 9, "HF FREQ", "kHz", 50.0f, 90.0f, 20.0f, 3.0, 16.0, 10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaRed });
            m.knobs.push_back({ 10, "HF GAIN", "dB", 126.0f, 90.0f, 20.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });

            // Band 2: High-Mid (High-mid is Orange / Amber)
            m.knobs.push_back({ 6, "HMF FREQ", "Hz", 50.0f, 180.0f, 20.0f, 800.0, 8000.0, 3000.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });
            m.knobs.push_back({ 7, "HMF GAIN", "dB", 126.0f, 180.0f, 20.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaAmber });
            m.knobs.push_back({ 8, "HMF Q", "", 88.0f, 245.0f, 17.0f, 0.5, 3.0, 1.2, false, KnobStyle::WbsElmaRegular, Palette::ElmaSlate });

            // Band 3: Low-Mid (Mid is Yellow)
            m.knobs.push_back({ 3, "LMF FREQ", "Hz", 50.0f, 330.0f, 20.0f, 150.0, 2000.0, 500.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
            m.knobs.push_back({ 4, "LMF GAIN", "dB", 126.0f, 330.0f, 20.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaYellow });
            m.knobs.push_back({ 5, "LMF Q", "", 88.0f, 395.0f, 17.0f, 0.5, 3.0, 1.2, false, KnobStyle::WbsElmaRegular, Palette::ElmaSlate });

            // Band 4: Low (Low is Green)
            m.knobs.push_back({ 0, "LF FREQ", "Hz", 50.0f, 480.0f, 20.0f, 30.0, 400.0, 80.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaGreen });
            m.knobs.push_back({ 1, "LF GAIN", "dB", 126.0f, 480.0f, 20.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaGreen });

            // EQ IN Button - RED button is eq ON
            m.buttons.push_back({ 12, "EQ IN", { 43.0f, 570.0f, 90.0f, 28.0f }, true, ButtonStyle::LatchingPush, Palette::LedRed });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 4: { // M522B ST Console EQ (176 x 770)
            m.title = "M522B Console EQ";
            m.subtitle = "Standard ST-Series Broadcast Channel Equalizer";
            m.modelCode = "M522B";

            // Top is Red
            m.knobs.push_back({ 4, "HF GAIN", "dB", 88.0f, 100.0f, 24.0f, -12.0, 12.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });
            // Mid is Yellow
            m.knobs.push_back({ 2, "MID FREQ", "Hz", 88.0f, 195.0f, 22.0f, 350.0, 5000.0, 1200.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
            m.knobs.push_back({ 3, "MID GAIN", "dB", 88.0f, 275.0f, 24.0f, -12.0, 12.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaYellow });
            // Low is Green
            m.knobs.push_back({ 1, "LF GAIN", "dB", 88.0f, 370.0f, 24.0f, -12.0, 12.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaGreen });
            m.knobs.push_back({ 0, "HPF CUT", "Hz", 88.0f, 465.0f, 22.0f, 20.0, 300.0, 20.0, false, KnobStyle::WbsElmaWing, Palette::ElmaSlate });

            // EQ In/Bypass - Red
            m.buttons.push_back({ 6, "EQ IN", { 43.0f, 550.0f, 90.0f, 28.0f }, true, ButtonStyle::LatchingPush, Palette::LedRed });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 5: { // M406 PWM Compressor (176 x 770, Rodger Beck Chopper PWM Dynamics)
            m.title = "M406 PWM Compressor";
            m.subtitle = "Chopper-Modulated PWM Dynamics (3 Concentric Control Groups)";
            m.modelCode = "M406";
            m.hasEdgewiseMeters = false;

            // Group 1: Output Gain (Makeup, outer winged) & Threshold (inner fluted)
            m.knobs.push_back({ 4, "OUTPUT", "dB", 88.0f, 130.0f, 26.0f, 0.0, 24.0, 0.0, false, KnobStyle::MarconiWingedFluted, Palette::PureBlackBakelite });
            m.knobs.push_back({ 0, "THRESHOLD", "dB", 88.0f, 130.0f, 18.0f, -40.0, 10.0, -12.0, false, KnobStyle::MarconiInnerFluted, Palette::PureBlackBakelite });

            // Group 2: Ratio (outer winged)
            m.knobs.push_back({ 1, "RATIO", ":1", 88.0f, 280.0f, 26.0f, 1.5, 5.0, 2.0, true, KnobStyle::MarconiWingedFluted, Palette::PureBlackBakelite });

            // Group 3: Recovery / Release (outer winged) & Attack (inner fluted)
            m.knobs.push_back({ 3, "RECOVERY", "ms", 88.0f, 430.0f, 26.0f, 50.0, 2000.0, 250.0, false, KnobStyle::MarconiWingedFluted, Palette::PureBlackBakelite });
            m.knobs.push_back({ 2, "ATTACK", "ms", 88.0f, 430.0f, 18.0f, 0.2, 50.0, 5.0, false, KnobStyle::MarconiInnerFluted, Palette::PureBlackBakelite });

            m.buttons.push_back({ 5, "PWM MODE", { 68.0f, 540.0f, 40.0f, 28.0f }, false, ButtonStyle::ToggleSwitch, Palette::Chrome });
            m.buttons.push_back({ 6, "COMP IN", { 68.0f, 610.0f, 40.0f, 40.0f }, true, ButtonStyle::MomentaryPush, Palette::IvoryCream });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 6: { // M480 / M467 Broadcast Limiter & Noise Gate (176 x 770)
            m.title = "M480 Limiter";
            m.subtitle = "Fast Peak Limiter with Vertical Edgewise Meter";
            m.modelCode = "M480";

            m.hasEdgewiseMeters = true;
            m.edgewiseMeter1Rect = { 32.0f, 65.0f, 46.0f, 130.0f };
            m.edgewiseMeter2Rect = { 98.0f, 65.0f, 46.0f, 130.0f };
            m.edgewiseMeter1Label = "LIMIT dB";
            m.edgewiseMeter2Label = "PEAK";

            m.knobs.push_back({ 0, "CEILING", "dB", 88.0f, 250.0f, 22.0f, -12.0, 0.0, -0.5, false, KnobStyle::WbsElmaWing, Palette::ElmaBlue });
            m.knobs.push_back({ 1, "THRESHOLD", "dB", 88.0f, 335.0f, 22.0f, -24.0, 0.0, -6.0, false, KnobStyle::WbsElmaWing, Palette::ElmaAmber });
            m.knobs.push_back({ 2, "RELEASE", "ms", 88.0f, 420.0f, 22.0f, 10.0, 1000.0, 100.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaSlate });
            m.knobs.push_back({ 4, "SATURATION", "%", 88.0f, 505.0f, 20.0f, 0.0, 100.0, 15.0, false, KnobStyle::WbsElmaPointer, Palette::CopperWire });

            m.buttons.push_back({ 3, "FAST ATTACK", { 43.0f, 580.0f, 90.0f, 26.0f }, true, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 5, "BYPASS", { 43.0f, 625.0f, 90.0f, 26.0f }, false, ButtonStyle::LatchingPush, Palette::LedRed });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 7: { // M4141 Power Summing Amplifier (176 x 770)
            m.title = "4-141 Power Summing";
            m.subtitle = "Discrete Class-A Active Bus Summing Console Amplifier";
            m.modelCode = "4-141";

            m.knobs.push_back({ 0, "CHANNELS", "ch", 88.0f, 110.0f, 24.0f, 2.0, 32.0, 16.0, true, KnobStyle::WbsElmaWing, Palette::ElmaSlate });
            m.knobs.push_back({ 1, "RAIL SAG", "%", 88.0f, 205.0f, 22.0f, 0.0, 100.0, 40.0, false, KnobStyle::WbsElmaPointer, Palette::CopperWire });
            m.knobs.push_back({ 2, "CROSSTALK", "%", 88.0f, 300.0f, 22.0f, 0.0, 100.0, 15.0, false, KnobStyle::WbsElmaPointer, Palette::TextGold });
            m.knobs.push_back({ 3, "OUTPUT IRON", "dB", 88.0f, 395.0f, 22.0f, -12.0, 12.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::CopperWire });
            m.knobs.push_back({ 4, "MASTER TRIM", "dB", 88.0f, 490.0f, 24.0f, -24.0, 12.0, 0.0, false, KnobStyle::DavenFlutedStepped, Palette::TextGold });

            m.buttons.push_back({ 5, "BYPASS", { 43.0f, 580.0f, 90.0f, 28.0f }, false, ButtonStyle::LatchingPush, Palette::LedRed });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            break;
        }

        case 8: { // POD22 Stereo Loudness Meter (Dynamic Height: 1RU to 4RU, matching density)
            m.title = "POD22A Stereo Loudness Meter";
            m.subtitle = "Multi-Format Precision Loudness, Phase Correlation & Matrix Bridge";
            m.modelCode = "POD22A";
            m.width = 880.0f;
            m.height = getPod22Height(m.podChannelMode);
            m.isRackmount = true;
            m.hasMeters = true;

            // Dual 57-Segment Bargraphs (Horizontal)
            m.vuMeterRect = { 110.0f, 46.0f, 570.0f, 22.0f };   // Left
            m.ppmMeterRect = { 110.0f, 78.0f, 570.0f, 22.0f };  // Right
            m.correlationRect = { 260.0f, 116.0f, 260.0f, 18.0f }; // 7-Segment Phase

            // Config Drawer controls (positioned inside configPanelRect: X 420 to 832)
            m.knobs.push_back({ 0, "CAL TRIM", "dB", 480.0f, 75.0f, 18.0f, -18.0, 18.0, 0.0, false, KnobStyle::AluminumCollet, Palette::KnobSkirtSilver });
            m.knobs.push_back({ 1, "DELAY", "ms", 555.0f, 75.0f, 18.0f, 0.0, 170.0, 0.0, false, KnobStyle::AluminumCollet, Palette::KnobSkirtSilver });

            m.buttons.push_back({ 2, "PHASE L", { 610.0f, 48.0f, 64.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 3, "PHASE R", { 610.0f, 78.0f, 64.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 4, "MUTE", { 610.0f, 108.0f, 64.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedRed });

            m.configToggleRect = { 720.0f, 14.0f, 96.0f, 22.0f };
            m.configCloseRect = { 780.0f, 14.0f, 48.0f, 20.0f };
            m.configPanelRect = { 405.0f, 6.0f, 435.0f, m.height - 12.0f };
            m.modePillRects[0] = { 450.0f, 14.0f, 60.0f, 22.0f };
            m.modePillRects[1] = { 515.0f, 14.0f, 58.0f, 22.0f };
            m.modePillRects[2] = { 578.0f, 14.0f, 64.0f, 22.0f };
            m.modePillRects[3] = { 647.0f, 14.0f, 64.0f, 22.0f };

            m.themeToggleRect = { 720.0f, m.height - 32.0f, 110.0f, 22.0f };
            m.webRemoteRect = { 530.0f, m.height - 32.0f, 180.0f, 22.0f };
            m.bottomScrewRect = { 18.0f - 14.0f, m.height - 18.0f, 28.0f, 28.0f };
            break;
        }

        case 9: { // Master Channel Strip (880 x 770, 5 Console Bays side-by-side)
            m.title = "Master Console Channel Strip";
            m.subtitle = "5-Bay Modular Console Bucket: Preamp -> ZDF EQ -> M406 PWM Comp -> Aux/Bus -> P&G Fader";
            m.modelCode = "STRIP";
            m.width = 880.0f;
            m.height = 770.0f;
            m.isCompositeConsole = true;

            // -------------------------------------------------------------
            // Bay 1 (X: 0 to 176): Preamp & Active Cutoff Filter Module
            // -------------------------------------------------------------
            m.knobs.push_back({ 0, "PRE GAIN", "dB", 88.0f, 95.0f, 22.0f, -12.0, 30.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });
            m.knobs.push_back({ 1, "IRON DRIVE", "%", 88.0f, 175.0f, 20.0f, 0.0, 100.0, 20.0, false, KnobStyle::WbsElmaPointer, Palette::CopperWire });
            m.knobs.push_back({ 4, "HPF CUT", "Hz", 88.0f, 270.0f, 22.0f, 20.0, 400.0, 20.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaSlate });
            m.knobs.push_back({ 5, "LPF CUT", "Hz", 88.0f, 360.0f, 22.0f, 4000.0, 25000.0, 25000.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaSlate });
            m.buttons.push_back({ 2, "EQ MODEL", { 43.0f, 440.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedGreen });
            m.buttons.push_back({ 3, "ROUTING", { 43.0f, 480.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            // -------------------------------------------------------------
            // Bay 2 (X: 176 to 352): M462A 4-Band Console Equalizer Module
            // -------------------------------------------------------------
            const float b2 = 176.0f;
            // Top is Red
            m.knobs.push_back({ 12, "HF GAIN", "dB", b2 + 88.0f, 95.0f, 22.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });
            // Mid is Yellow
            m.knobs.push_back({ 13, "MID FREQ", "Hz", b2 + 50.0f, 185.0f, 20.0f, 200.0, 7000.0, 1200.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
            m.knobs.push_back({ 14, "MID GAIN", "dB", b2 + 126.0f, 185.0f, 20.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaYellow });
            m.knobs.push_back({ 15, "MID Q", "", b2 + 88.0f, 260.0f, 17.0f, 0.6, 2.5, 1.2, false, KnobStyle::WbsElmaRegular, Palette::ElmaSlate });
            // Low is Green
            m.knobs.push_back({ 16, "LF GAIN", "dB", b2 + 88.0f, 345.0f, 22.0f, -14.0, 14.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaGreen });
            // Red button is EQ ON
            m.buttons.push_back({ 17, "EQ IN", { b2 + 43.0f, 440.0f, 90.0f, 24.0f }, true, ButtonStyle::LatchingPush, Palette::LedRed });

            // -------------------------------------------------------------
            // Bay 3 (X: 352 to 528): M466 Dynamics with Dual Edgewise Meters
            // -------------------------------------------------------------
            const float b3 = 352.0f;
            m.hasEdgewiseMeters = true;
            m.edgewiseMeter1Rect = { b3 + 32.0f, 65.0f, 46.0f, 125.0f };
            m.edgewiseMeter2Rect = { b3 + 98.0f, 65.0f, 46.0f, 125.0f };

            m.knobs.push_back({ 6, "COMP THRESH", "dB", b3 + 88.0f, 240.0f, 22.0f, -40.0, 10.0, -12.0, false, KnobStyle::WbsElmaWing, Palette::ElmaBlue });
            m.knobs.push_back({ 7, "COMP RATIO", ":1", b3 + 88.0f, 315.0f, 20.0f, 1.5, 10.0, 2.5, false, KnobStyle::WbsElmaPointer, Palette::ElmaSlate });
            m.knobs.push_back({ 8, "COMP MAKEUP", "dB", b3 + 88.0f, 390.0f, 22.0f, 0.0, 20.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });
            m.buttons.push_back({ 10, "PHASE INV", { b3 + 43.0f, 455.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 11, "BYPASS", { b3 + 43.0f, 495.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedRed });

            // -------------------------------------------------------------
            // Bay 4 (X: 528 to 704): Aux Sends & Group Sub/Master Bus Routing
            // -------------------------------------------------------------
            const float b4 = 528.0f;
            // Send to Master 1 & 2
            m.buttons.push_back({ 25, "MAS 1", { b4 + 26.0f, 85.0f, 56.0f, 26.0f }, true, ButtonStyle::LatchingPush, Palette::LedRed });
            m.buttons.push_back({ 26, "MAS 2", { b4 + 94.0f, 85.0f, 56.0f, 26.0f }, true, ButtonStyle::LatchingPush, Palette::LedRed });

            // Send to Sub 1 2 3 4 5 6
            m.buttons.push_back({ 27, "SUB 1", { b4 + 26.0f, 126.0f, 56.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 28, "SUB 2", { b4 + 94.0f, 126.0f, 56.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 29, "SUB 3", { b4 + 26.0f, 156.0f, 56.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 30, "SUB 4", { b4 + 94.0f, 156.0f, 56.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 31, "SUB 5", { b4 + 26.0f, 186.0f, 56.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });
            m.buttons.push_back({ 32, "SUB 6", { b4 + 94.0f, 186.0f, 56.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            // Send to Aux 1 2 3 4
            m.knobs.push_back({ 20, "AUX 1", "dB", b4 + 88.0f, 255.0f, 18.0f, -60.0, 10.0, -10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaCyan });
            m.knobs.push_back({ 21, "AUX 2", "dB", b4 + 88.0f, 328.0f, 18.0f, -60.0, 10.0, -10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaCyan });
            m.knobs.push_back({ 22, "AUX 3", "dB", b4 + 88.0f, 401.0f, 18.0f, -60.0, 10.0, -10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaCyan });
            m.knobs.push_back({ 23, "AUX 4", "dB", b4 + 88.0f, 474.0f, 18.0f, -60.0, 10.0, -10.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaCyan });
            m.buttons.push_back({ 24, "AUX PRE", { b4 + 43.0f, 520.0f, 90.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            // Stereo Pan Pot
            m.knobs.push_back({ 33, "PAN", "%", b4 + 88.0f, 595.0f, 20.0f, -100.0, 100.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::KnobSkirtSilver });

            // -------------------------------------------------------------
            // Bay 5 (X: 704 to 880): Penny & Giles 100mm Console Fader
            // -------------------------------------------------------------
            const float b5 = 704.0f;
            m.hasFader = true;
            m.faders.push_back({ 9, "FADER", { b5 + 68.0f, 120.0f, 40.0f, 480.0f }, -80.0, 0.0, 0.0 });

            m.buttons.push_back({ 18, "CUT / MUTE", { b5 + 43.0f, 630.0f, 90.0f, 26.0f }, false, ButtonStyle::LatchingPush, Palette::LedRed });
            m.buttons.push_back({ 19, "SOLO", { b5 + 43.0f, 668.0f, 90.0f, 26.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            m.themeToggleRect = { b5 + 25.0f, 726.0f, 126.0f, 22.0f };
            m.webRemoteRect = { b5 + 10.0f, 698.0f, 156.0f, 20.0f };
            m.bottomScrewRect = { 440.0f - 14.0f, 756.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 10: { // M7880 Broadcast Intercom Station & IFB Ducker (2RU 19" Rackmount: 880 x 240)
            m.title = "M7880 Broadcast Intercom Station";
            m.subtitle = "MicroCOM II/III Matrix Panel, IFB Ducker & Speech Processor";
            m.modelCode = "M7880";
            m.width = 880.0f;
            m.height = 240.0f;
            m.isRackmount = true;
            m.isIntercomStation = true;

            // Gooseneck Mic XLR connector on left
            m.gooseneckRect = { 60.0f, 130.0f, 45.0f, 45.0f };

            // Left Knobs: MIC GAIN, SIDETONE
            m.knobs.push_back({ 1, "MIC GAIN", "dB", 145.0f, 85.0f, 20.0f, -20.0, 30.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });
            m.knobs.push_back({ 2, "SIDETONE", "dB", 145.0f, 165.0f, 20.0f, -60.0, 0.0, -18.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaSlate });

            // 10 Intercom Keys in Center
            const char* const mnemonics[10] = { "DIR ", "PROD", "CAM1", "CAM2", "SND ", "IFB1", "CR1 ", "STU1", "HOST", "ALL " };
            for (size_t k = 0; k < 10; ++k) {
                const float kx = 205.0f + static_cast<float>(k) * 44.0f;
                const float ky = 55.0f;
                GuiIntercomKey key;
                key.keyIndex = static_cast<uint32_t>(k);
                key.mnemonic = mnemonics[k];
                key.bounds = { kx, ky, 38.0f, 125.0f };
                key.paddleBounds = { kx + 2.0f, ky + 45.0f, 34.0f, 75.0f };
                key.isFunctionKey = (k >= 6);
                key.talkActive = false;
                key.listenActive = (k == 0 || k == 1);
                key.greenTally = key.listenActive;
                key.redTally = false;
                m.intercomKeys.push_back(key);
            }

            // Right-Center DSP & Ducking Controls
            m.duckingMeterRect = { 660.0f, 45.0f, 14.0f, 140.0f }; // Vertical IFB Ducking Meter
            m.knobs.push_back({ 3, "DUCK DEPTH", "dB", 715.0f, 75.0f, 18.0f, -60.0, 0.0, -20.0, false, KnobStyle::WbsElmaWing, Palette::ElmaAmber });
            m.knobs.push_back({ 4, "RELEASE", "ms", 715.0f, 145.0f, 18.0f, 50.0, 2000.0, 350.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaSlate });

            // Right Station Controls: Speaker Grille & Monitor Volume
            m.speakerGrilleRect = { 765.0f, 45.0f, 50.0f, 50.0f };
            m.knobs.push_back({ 0, "MONITOR VOL", "dB", 790.0f, 145.0f, 22.0f, -60.0, 12.0, 0.0, false, KnobStyle::WbsElmaWing, Palette::ElmaBlue });

            // Push buttons: CALL CHIME, SPK/HEADSET, COMMS FILTER
            m.buttons.push_back({ 9, "CALL", { 60.0f, 65.0f, 45.0f, 24.0f }, false, ButtonStyle::MomentaryPush, Palette::LedRed });
            m.buttons.push_back({ 7, "SPK", { 765.0f, 105.0f, 35.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::LedGreen });
            m.buttons.push_back({ 6, "COMMS EQ", { 60.0f, 95.0f, 45.0f, 22.0f }, true, ButtonStyle::LatchingPush, Palette::LedAmber });

            m.themeToggleRect = { 730.0f, 205.0f, 120.0f, 22.0f };
            m.webRemoteRect = { 540.0f, 205.0f, 180.0f, 22.0f };
            m.bottomScrewRect = { 18.0f - 14.0f, 222.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 11: { // M467 Noise Gate & Meter Module (176 x 770, Dual Vertical Edgewise Meters)
            m.title = "M467 Noise Gate";
            m.subtitle = "FET Slew-Shaped Noise Gate & Dual Vertical Edgewise Meters";
            m.modelCode = "M467";

            // Dual Vertical Edgewise Meters (Left: Attenuation dB dropping from 0 to -50; Right: Output VU Level)
            m.hasEdgewiseMeters = true;
            m.edgewiseMeter1Rect = { 32.0f, 65.0f, 46.0f, 130.0f };
            m.edgewiseMeter2Rect = { 98.0f, 65.0f, 46.0f, 130.0f };
            m.edgewiseMeter1Label = "ATTEN dB";
            m.edgewiseMeter2Label = "LEVEL VU";

            // Knobs
            m.knobs.push_back({ 0, "THRESHOLD", "dB", 88.0f, 245.0f, 22.0f, -50.0, 10.0, -30.0, false, KnobStyle::WbsElmaWing, Palette::ElmaRed });
            m.knobs.push_back({ 1, "ATTEN", "dB", 88.0f, 320.0f, 22.0f, 10.0, 60.0, 40.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaSlate });
            m.knobs.push_back({ 2, "RELEASE", "ms", 88.0f, 395.0f, 20.0f, 50.0, 5000.0, 500.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaAmber });
            m.knobs.push_back({ 3, "ATTACK", "ms", 88.0f, 470.0f, 20.0f, 0.1, 20.0, 1.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaGreen });
            m.knobs.push_back({ 4, "KEY HPF", "Hz", 88.0f, 545.0f, 22.0f, 20.0, 1000.0, 80.0, false, KnobStyle::WbsElmaWing, Palette::ElmaBlue });

            // Buttons
            m.buttons.push_back({ 5, "GATE IN", { 43.0f, 615.0f, 90.0f, 26.0f }, true, ButtonStyle::LatchingPush, Palette::LedGreen });
            m.buttons.push_back({ 6, "FAST ATK", { 43.0f, 655.0f, 90.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::LedAmber });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            m.bottomScrewRect = { 74.0f, 742.0f, 28.0f, 28.0f };
            break;
        }

        case 12: { // XTM-4 Extended Range Test Meter (2RU 19" Rackmount: 880 x 340)
            m.title = "XTM4 Extended Range Test Meter";
            m.subtitle = "Quad Analog Precision Meter Movements, 9-LED Phase Bar & VFD";
            m.modelCode = "XTM4";
            m.width = 880.0f;
            m.height = 340.0f;
            m.isRackmount = true;
            m.hasAnalogMeters = true;

            // 4 Pushbuttons in the center green control bay (matching uploaded photo: MODE, SOURCE, DOWN, UP)
            m.buttons.push_back({ 0, "MODE",   { 392.0f, 130.0f, 22.0f, 40.0f }, false, ButtonStyle::LatchingPush, Palette::WbsGreen });
            m.buttons.push_back({ 1, "SOURCE", { 418.0f, 130.0f, 22.0f, 40.0f }, false, ButtonStyle::LatchingPush, Palette::WbsGreen });
            m.buttons.push_back({ 2, "DOWN",   { 444.0f, 130.0f, 22.0f, 40.0f }, false, ButtonStyle::MomentaryPush, Palette::WbsGreen });
            m.buttons.push_back({ 3, "UP",     { 470.0f, 130.0f, 22.0f, 40.0f }, false, ButtonStyle::MomentaryPush, Palette::WbsGreen });

            m.themeToggleRect = { 730.0f, 305.0f, 120.0f, 22.0f };
            m.webRemoteRect = { 540.0f, 305.0f, 180.0f, 22.0f };
            m.bottomScrewRect = { 18.0f - 14.0f, 322.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 13: { // XTM 5.1 Precision Surround Test Meter (2RU 19" Rackmount: 960 x 340)
            m.title = "XTM 5.1 Precision Surround Test Meter";
            m.subtitle = "6 Discrete Analog Movements (L, R, C, LFE, Ls, Rs), 9-LED Phase Bar & VFD";
            m.modelCode = "XTM51";
            m.width = 960.0f;
            m.height = 340.0f;
            m.isRackmount = true;
            m.hasAnalogMeters = true;

            // 4 Pushbuttons in the center green control bay (MODE, SOURCE, DOWN, UP)
            m.buttons.push_back({ 0, "MODE",   { 408.0f, 234.0f, 28.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::WbsGreen });
            m.buttons.push_back({ 1, "SOURCE", { 446.0f, 234.0f, 28.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::WbsGreen });
            m.buttons.push_back({ 2, "DOWN",   { 484.0f, 234.0f, 28.0f, 20.0f }, false, ButtonStyle::MomentaryPush, Palette::WbsGreen });
            m.buttons.push_back({ 3, "UP",     { 522.0f, 234.0f, 28.0f, 20.0f }, false, ButtonStyle::MomentaryPush, Palette::WbsGreen });

            m.themeToggleRect = { 810.0f, 305.0f, 120.0f, 22.0f };
            m.webRemoteRect = { 620.0f, 305.0f, 180.0f, 22.0f };
            m.bottomScrewRect = { 18.0f - 14.0f, 322.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 14: { // Ward-Beck R6400 Broadcast Crosspoint Matrix Router (3RU 19" Rackmount: 960 x 420)
            m.title = "Ward-Beck R6400 Crosspoint Matrix Router";
            m.subtitle = "64x64 Broadcast Crossbar Matrix with S-Curve Crossfading & Virtual Field Panel Aggregator";
            m.modelCode = "R6400";
            m.width = 960.0f;
            m.height = 420.0f;
            m.isRackmount = true;

            // Density Selection Pushbuttons (8x8, 16x16, 32x32, 64x64)
            m.buttons.push_back({ 0, "8x8",   { 140.0f, 60.0f, 44.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaYellow });
            m.buttons.push_back({ 1, "16x16", { 190.0f, 60.0f, 44.0f, 24.0f }, true,  ButtonStyle::LatchingPush, Palette::ElmaYellow });
            m.buttons.push_back({ 2, "32x32", { 240.0f, 60.0f, 44.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaYellow });
            m.buttons.push_back({ 3, "64x64", { 290.0f, 60.0f, 44.0f, 24.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaYellow });

            // Salvo Presets 1..8
            for (int s = 0; s < 8; ++s) {
                char sBuf[8];
                std::snprintf(sBuf, sizeof(sBuf), "S%d", s + 1);
                m.buttons.push_back({ static_cast<uint32_t>(4 + s), sBuf, { 380.0f + s * 34.0f, 60.0f, 30.0f, 24.0f }, false, ButtonStyle::MomentaryPush, Palette::WbsGreen });
            }

            // X-Y Knobs: Destination & Source Encoders
            m.knobs.push_back({ 12, "DESTINATION", "#", 160.0f, 330.0f, 26.0f, 1.0, 64.0, 1.0, true, KnobStyle::WbsElmaRegular, Palette::ElmaBlue });
            m.knobs.push_back({ 13, "SOURCE",      "#", 260.0f, 330.0f, 26.0f, 0.0, 64.0, 1.0, true, KnobStyle::WbsElmaRegular, Palette::ElmaGreen });

            // Broadcast Illuminated Pushbuttons
            m.buttons.push_back({ 14, "TAKE",    { 340.0f, 315.0f, 54.0f, 32.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaRed });
            m.buttons.push_back({ 15, "LOCK",    { 404.0f, 315.0f, 50.0f, 32.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaYellow });
            m.buttons.push_back({ 16, "DISCONN", { 464.0f, 315.0f, 60.0f, 32.0f }, false, ButtonStyle::MomentaryPush, Palette::TextWhite });

            // Crossfade Time & Master Trim Knobs
            m.knobs.push_back({ 17, "X-FADE", "ms", 570.0f, 330.0f, 22.0f, 0.5, 50.0, 5.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });
            m.knobs.push_back({ 18, "TRIM",   "dB", 650.0f, 330.0f, 22.0f, -24.0, 12.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaYellow });

            m.themeToggleRect = { 810.0f, 385.0f, 120.0f, 22.0f };
            m.webRemoteRect = { 610.0f, 385.0f, 190.0f, 22.0f };
            m.bottomScrewRect = { 480.0f - 14.0f, 406.0f - 14.0f, 28.0f, 28.0f };
            m.circuitDiagram = getCircuitDiagramForModule(14);
            break;
        }

        case 15: { // Ward-Beck M466 Compressor / Limiter with M466M Meter & Bus Tie
            m.title = "M466 Compressor / Limiter & M466M";
            m.subtitle = "Dual-Detector Broadcast Compressor / Limiter with M466M Meter & Stereo Tie";
            m.modelCode = "M466";
            m.m466ChannelCount = 2; // Default to stereo pair (2x M466 + M466M in center with LINK button)
            m.m466StereoLinked = true;
            updateM466Layout(m);
            break;
        }

        case 16: { // Ward-Beck M468 De-Esser / Anti-Sibilance Controller (176 x 770)
            m.title = "M468 De-Esser";
            m.subtitle = "Precision Broadcast Dynamic Sibilance Attenuator & De-Esser";
            m.modelCode = "M468";
            m.width = 176.0f;
            m.height = 770.0f;

            // Knobs
            // 0: DS FREQ (1 kHz to 10 kHz, x=48, y=170, r=20)
            m.knobs.push_back({ 0, "DS FREQ", "Hz", 48.0f, 170.0f, 20.0f, 1000.0, 10000.0, 5000.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaGreen });
            // 1: Q / WIDTH (0.7 to 4.0, x=126, y=170, r=18)
            m.knobs.push_back({ 1, "Q / WIDTH", "Q", 126.0f, 170.0f, 18.0f, 0.7, 4.0, 1.5, false, KnobStyle::WbsElmaPointer, Palette::ElmaGreen });
            // 2: THRESHOLD (-30 to +10 dB, x=48, y=370, r=18)
            m.knobs.push_back({ 2, "THRESHOLD", "dB", 48.0f, 370.0f, 18.0f, -30.0, 10.0, -12.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaAmber });
            // 3: DEPTH (0 to 20 dB, x=126, y=370, r=18)
            m.knobs.push_back({ 3, "DEPTH", "dB", 126.0f, 370.0f, 18.0f, 0.0, 20.0, 8.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });
            // 4: RELEASE (0.02s to 0.25s, x=126, y=475, r=18)
            m.knobs.push_back({ 4, "RELEASE", "s", 126.0f, 475.0f, 18.0f, 0.02, 0.25, 0.08, false, KnobStyle::WbsElmaPointer, Palette::ElmaYellow });

            // Push Buttons
            // 5: DS IN
            m.buttons.push_back({ 5, "DS IN", { 38.0f, 255.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::WbsGreen });
            // 6: LISTEN (Audition sidechain)
            m.buttons.push_back({ 6, "LISTEN", { 116.0f, 255.0f, 20.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaAmber });
            // 7: SPLIT / WIDE
            m.buttons.push_back({ 7, "SPLIT", { 38.0f, 465.0f, 20.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaGreen });
            // 8: INS (Insert)
            m.buttons.push_back({ 8, "INS", { 38.0f, 555.0f, 20.0f, 20.0f }, true, ButtonStyle::LatchingPush, Palette::ElmaRed });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            m.webRemoteRect = { 10.0f, 698.0f, 156.0f, 20.0f };
            m.bottomScrewRect = { 88.0f - 14.0f, 756.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 17: { // Ward-Beck XTM-32 Precision Matrix Meter Bridge (960 x 480)
            m.title = "XTM-32 Precision Matrix Meter Bridge";
            m.subtitle = "32 Draggable, Multi-Source Summing Analog Ballistics Movements";
            m.modelCode = "XTM32";
            m.width = 960.0f;
            m.height = 480.0f;
            m.isRackmount = true;

            // Push Buttons for Meter Matrix Control
            m.buttons.push_back({ 0, "MODE",    { 140.0f, 436.0f, 60.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::WbsGreen });
            m.buttons.push_back({ 1, "ARRANGE", { 210.0f, 436.0f, 70.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaYellow });
            m.buttons.push_back({ 2, "SELECT ALL", { 290.0f, 436.0f, 75.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaBlue });
            m.buttons.push_back({ 3, "SUM +",   { 375.0f, 436.0f, 55.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaGreen });
            m.buttons.push_back({ 4, "CLEAR",   { 440.0f, 436.0f, 55.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaRed });

            // Master Trim Knob
            m.knobs.push_back({ 5, "TRIM", "dB", 540.0f, 448.0f, 18.0f, -24.0, 12.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaAmber });

            m.themeToggleRect = { 810.0f, 442.0f, 120.0f, 22.0f };
            m.webRemoteRect = { 630.0f, 442.0f, 170.0f, 22.0f };
            m.bottomScrewRect = { 18.0f - 14.0f, 462.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 18: { // Ward-Beck XTM-64 Precision Matrix Meter Bridge (960 x 580)
            m.title = "XTM-64 Precision Matrix Meter Bridge";
            m.subtitle = "64 Draggable, Multi-Source Summing Analog Ballistics Movements";
            m.modelCode = "XTM64";
            m.width = 960.0f;
            m.height = 580.0f;
            m.isRackmount = true;

            // Push Buttons for Meter Matrix Control
            m.buttons.push_back({ 0, "MODE",    { 140.0f, 536.0f, 60.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::WbsGreen });
            m.buttons.push_back({ 1, "ARRANGE", { 210.0f, 536.0f, 70.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaYellow });
            m.buttons.push_back({ 2, "SELECT ALL", { 290.0f, 536.0f, 75.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaBlue });
            m.buttons.push_back({ 3, "SUM +",   { 375.0f, 536.0f, 55.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaGreen });
            m.buttons.push_back({ 4, "CLEAR",   { 440.0f, 536.0f, 55.0f, 26.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaRed });

            // Master Trim Knob
            m.knobs.push_back({ 5, "TRIM", "dB", 540.0f, 548.0f, 18.0f, -24.0, 12.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaAmber });

            m.themeToggleRect = { 810.0f, 542.0f, 120.0f, 22.0f };
            m.webRemoteRect = { 630.0f, 542.0f, 170.0f, 22.0f };
            m.bottomScrewRect = { 18.0f - 14.0f, 562.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 19: { // Ward-Beck R257-1 Announce Turret (560 x 390)
            m.title = "R257-1 Announce Turret";
            m.subtitle = "Desktop Radio Announce / Talent Turret with Headset Amp & Monitor Interlock";
            m.modelCode = "R257";
            m.width = 560.0f;
            m.height = 390.0f;
            m.isRackmount = false;

            // 1. Program Source Selectors (Top Deck row 1..8)
            m.buttons.push_back({ 11, "1", { 150.0f, 74.0f, 22.0f, 22.0f }, true,  ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 12, "2", { 184.0f, 74.0f, 22.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 13, "3", { 230.0f, 74.0f, 22.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 14, "4", { 264.0f, 74.0f, 22.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 15, "5", { 310.0f, 74.0f, 22.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 16, "6", { 344.0f, 74.0f, 22.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 17, "7", { 390.0f, 74.0f, 22.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 18, "8", { 424.0f, 74.0f, 22.0f, 22.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });

            // 2. Announcer Switching Buttons (Inside Circular Green Bezels)
            // Button 0: MIC ON (Red illuminated square inside ring at cx=169, cy=161)
            m.buttons.push_back({ 0, "", { 151.0f, 143.0f, 36.0f, 36.0f }, false, ButtonStyle::LatchingPush, Palette::LedRed });
            // Button 1: MIC OFF (White illuminated square inside ring at cx=169, cy=259)
            m.buttons.push_back({ 1, "", { 151.0f, 241.0f, 36.0f, 36.0f }, true,  ButtonStyle::LatchingPush, Palette::TextWhite });
            // Button 2: T/B (Cyan/Blue illuminated square inside ring at cx=249, cy=259)
            m.buttons.push_back({ 2, "", { 231.0f, 241.0f, 36.0f, 36.0f }, false, ButtonStyle::MomentaryPush, Palette::ElmaBlue });

            // 3. Monitoring Level Potentiometers (Right Deck inside Green Calibration Arcs)
            m.knobs.push_back({ 3, "", "", 440.0f, 160.0f, 18.0f, -60.0, 6.0, -6.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaGreen });
            m.knobs.push_back({ 4, "", "", 440.0f, 260.0f, 18.0f, -60.0, 12.0, 0.0, false, KnobStyle::WbsElmaPointer, Palette::ElmaGreen });

            // 4. Signal Path Architecture Definition
            m.circuitDiagram = getCircuitDiagramForModule(19);

            m.themeToggleRect = { 420.0f, 355.0f, 120.0f, 22.0f };
            m.webRemoteRect = { 10.0f, 355.0f, 175.0f, 22.0f };
            m.bottomScrewRect = { 20.0f - 14.0f, 370.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 20: { // M472 Console Equalizer (176 x 770, authentic photo match)
            m.title = "M472 Console Equalizer";
            m.subtitle = "3-Band Inductor-Based Console Channel Equalizer";
            m.modelCode = "M472";
            m.width = 176.0f;
            m.height = 770.0f;

            // 1. High Frequency (HF) Band - Red Cap Fluted Knob (Center: 115, 148, r: 21)
            m.knobs.push_back({ 0, "HF GAIN", "dB", 115.0f, 148.0f, 21.0f, -15.0, 15.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaRed });

            // 2. Mid Frequency (MF) Band
            // 2a. Stepped Frequency Selector - Yellow Cap Fluted Knob (Center: 48, 252, r: 18)
            m.knobs.push_back({ 1, "MF FREQ", "kHz", 48.0f, 252.0f, 18.0f, 0.8, 6.4, 1.6, true, KnobStyle::WbsElmaRegular, Palette::ElmaYellow });
            // 2b. MF Gain - Yellow Cap Fluted Knob (Center: 126, 350, r: 21)
            m.knobs.push_back({ 2, "MF GAIN", "dB", 126.0f, 350.0f, 21.0f, -15.0, 15.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaYellow });
            // 2c. Q Switch (H - Q - L) - White Pushbutton (Center: 48, 350)
            m.buttons.push_back({ 3, "Q SWITCH", { 36.0f, 340.0f, 24.0f, 20.0f }, false, ButtonStyle::LatchingPush, Palette::TextWhite });

            // 3. Low Frequency (LF) Band
            // 3a. Stepped Frequency Selector - Green Cap Fluted Knob (Center: 48, 460, r: 18)
            m.knobs.push_back({ 4, "LF FREQ", "Hz", 48.0f, 460.0f, 18.0f, 100.0, 200.0, 140.0, true, KnobStyle::WbsElmaRegular, Palette::ElmaGreen });
            // 3b. LF Gain - Green Cap Fluted Knob (Center: 126, 558, r: 21)
            m.knobs.push_back({ 5, "LF GAIN", "dB", 126.0f, 558.0f, 21.0f, -15.0, 15.0, 0.0, false, KnobStyle::WbsElmaRegular, Palette::ElmaGreen });

            // 4. Master EQ In / Bypass - Red Pushbutton (Center: 48, 650)
            m.buttons.push_back({ 6, "EQ IN", { 36.0f, 638.0f, 24.0f, 24.0f }, true, ButtonStyle::LatchingPush, Palette::ElmaRed });

            m.themeToggleRect = { 25.0f, 726.0f, 126.0f, 22.0f };
            m.webRemoteRect = { 10.0f, 698.0f, 156.0f, 20.0f };
            m.bottomScrewRect = { 88.0f - 14.0f, 756.0f - 14.0f, 28.0f, 28.0f };
            break;
        }

        case 21: // Ward-Beck Systems M405D Extended Range VU and Peak Program Meter (880 x 240, 2RU Rackmount)
        default: {
            m.title = "M405D Extended Range Meter";
            m.subtitle = "Dual Rectangular Movement Analog VU & Peak Program Meter";
            m.modelCode = "M405D";
            m.width = 880.0f;
            m.height = 240.0f;
            m.isRackmount = true;

            // 1. Central Stepped Range Attenuator (-50 to +30 dBm in 2 dB steps, 0 dBm center)
            m.knobs.push_back({ 0, "RANGE", "dBm", 552.0f, 118.0f, 25.0f, -50.0, 30.0, 0.0, true, KnobStyle::WbsColletFluted, Palette::ElmaSlate, false });

            // 2. Pushbuttons (SEL, BRIDGE, 600, HP FILTER)
            m.buttons.push_back({ 1, "SEL", { 658.0f - 8.0f, 118.0f - 8.0f, 16.0f, 16.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 2, "BRIDGE", { 696.0f - 8.0f, 118.0f - 8.0f, 16.0f, 16.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 3, "600", { 734.0f - 8.0f, 118.0f - 8.0f, 16.0f, 16.0f }, false, ButtonStyle::LatchingPush, Palette::ElmaSlate });
            m.buttons.push_back({ 4, "HP FILTER", { 772.0f - 8.0f, 118.0f - 8.0f, 16.0f, 16.0f }, false, ButtonStyle::LatchingPush, Palette::LedRed });

            // 3. Circuit Diagram Specification
            m.circuitDiagram.circuitTitle = "WARD-BECK M405D EXTENDED RANGE VU AND PEAK PROGRAM METER";
            m.circuitDiagram.theoreticalExplanation =
                "The M405D accommodates audio input levels from -50 dBm to +30 dBm in 2 dB steps using a 40-step precision attenuator. "
                "Audio enters via Rear Inputs A/B or Front PJ339A jack, passing through an active 4-pole 24 dB/oct Butterworth high-pass filter (250 Hz, >40 dB 60Hz hum rejection). "
                "The signal simultaneously feeds an ANSI C16.5 VU ballistic movement (300ms integration) and a BS 5428 / BBC PPM movement (10ms attack, 2.8s fall time) "
                "alongside an isolated 150-ohm headset monitor amplifier and 2-watt monitor speaker driver.";

            m.circuitDiagram.nodes = {
                { "INPUT",    "Source Select", "Rear A/B or Front PJ339A", { 15, 20, 100, 48 }, true, Palette::CircuitBorder },
                { "ATTEN",    "Range Pad",     "-50..+30 dBm (40 steps)",  { 130, 20, 110, 48 }, true, Palette::TextGold },
                { "HP_FLT",   "Active HPF",    "24 dB/oct @ 250 Hz",       { 255, 20, 105, 48 }, true, Palette::CircuitHighlight },
                { "VU_DET",   "VU Movement",   "ANSI C16.5 (300ms)",       { 375, 6, 100, 36 },  true, Palette::TextGold },
                { "PPM_DET",  "PPM Movement",  "BS 5428 (10ms / 2.8s)",    { 375, 48, 100, 36 }, true, Palette::LedRed },
                { "HDST_AMP", "Monitor Amp",   "150Ω / 2W Driver",         { 490, 20, 95, 48 },  true, Palette::LedGreen }
            };

            m.circuitDiagram.wires = {
                { "INPUT", "ATTEN", "Selected Audio" },
                { "ATTEN", "HP_FLT", "Attenuated Bus" },
                { "HP_FLT", "VU_DET", "Detector Feed" },
                { "HP_FLT", "PPM_DET", "Detector Feed" },
                { "HP_FLT", "HDST_AMP", "Audio Monitor" }
            };

            m.themeToggleRect = { 740.0f, 216.0f, 100.0f, 18.0f };
            m.webRemoteRect = { 560.0f, 216.0f, 160.0f, 18.0f };
            m.bottomScrewRect = { 18.0f - 14.0f, 240.0f - 18.0f, 28.0f, 28.0f };
            break;
        }
    }

    return m;
}

} // namespace wbs::gui
