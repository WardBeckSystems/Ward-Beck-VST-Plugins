# Ward-Beck Systems MP4 Quad Meter Panel - VST/AU Plugin Build Plan

**Module Name:** WBS MP4 Multi-Ballistic Quad Analog Needle Meter Panel  
**Hardware Reference:** Ward-Beck Systems MP Series Meter Panels (MP1, MP2, MP3, MP4 ca. 1992–2014, Drawing Series `8100-02-001`, 2RU)  
**Target Architecture:** VST3 / AU / AAX / CLAP (C++20 / JUCE 7 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::engine::VuBallisticsFilter`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::PpmBallisticsEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::MeterMovementStyle`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp)

---

## 1. Hardware Architecture & Overview

The **MP4** is Ward-Beck Systems' standard 19-inch 2RU broadcast meter panel containing **four independent analog moving-needle meters**. Originally supplied in custom configurations—Quad VU (`MP4-VU`), Quad PPM (`MP4-PPM`), or hybrid combinations (`MP4-2P2V` or `MP4-1P3V`)—this plugin allows **independent, per-meter ballistic and aesthetic styling**:

```mermaid
graph TD
    In4["4-Channel Audio Stream (Ch 1-4 or 5.1/Quad)"] --> CalTrims["Independent Multi-Turn Calibration Trimmers"]
    CalTrims --> Meter1["Meter 1 (Simpson / Sifam / PPM)"]
    CalTrims --> Meter2["Meter 2 (Simpson / Sifam / PPM)"]
    CalTrims --> Meter3["Meter 3 (Simpson / Sifam / PPM)"]
    CalTrims --> Meter4["Meter 4 (Simpson / Sifam / PPM)"]
    Meter1 --> LampCtrl["Global Warm Lamp / White LED Dimmer"]
    Meter2 --> LampCtrl
    Meter3 --> LampCtrl
    Meter4 --> LampCtrl
```

### Core Hardware Features
1. **Four Independent Needle Movements:**
   - Meter 1 (Left / Sub / Aux 1)
   - Meter 2 (Right / Center / Aux 2)
   - Meter 3 (Left Surround / Bus 1 / Aux 3)
   - Meter 4 (Right Surround / Bus 2 / Aux 4)
2. **Per-Meter Ballistic Selector:** Each of the 4 meters can be assigned independently to:
   - **Traditional Simpson:** Classic American moving coil (ANSI C16.5, $300\text{ ms}$, slight overshoot, warm amber dial).
   - **Modern Sifam:** Precision taut-band movement (Director series, $200\text{ ms}$, critically damped, high-contrast white dial).
   - **PPM Peak:** Fast-attack logarithmic meter (Type 1 Nordic $1.5\text{ s} / 24\text{ dB}$ or Type 2 BBC $3.0\text{ s} / 24\text{ dB}$).
3. **Multi-Turn Calibration Trimmers:** Front-panel accessible multi-turn trimpots providing $\pm6\text{ dB}$ fine trim around $+4\text{ dBu}$ or $-20\text{ dBFS}$.
4. **Preset Panel Layouts:**
   - `Quad VU` (Master Studio Monitoring)
   - `Quad PPM` (Broadcast Peak Compliance)
   - `Dual VU + Dual PPM` (Simultaneous Average & Peak Monitoring)
   - `Surround 4.0 / Quadraphonic`

---

## 2. DSP Mathematical Specification

### 2.1 Multi-Channel Zero-Latency Processing
Because the MP4 is a monitoring instrument, audio passes through with strictly **0 samples of latency** (`OversamplingRate::None`).

Each meter $k \in \{0, 1, 2, 3\}$ operates a decoupled ballistic filter:
$$y_k[n] = b_0 |x_k[n]| + b_1 x_{k,1} + b_2 x_{k,2} - a_1 y_{k,1} - a_2 y_{k,2}$$
where coefficients $(b_0, b_1, b_2, a_1, a_2)$ update dynamically according to the chosen meter style (`TraditionalSimpson` vs. `ModernSifam` vs. `PpmPeak`).

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `mp4_layout_preset`| Panel Preset | Quad VU, Quad PPM, 2P2V, 1P3V | 4-way Enum | Quad VU | Enum |
| `mp4_m1_style` | Meter 1 Ballistics | Simpson / Sifam / PPM | 3-way Enum | Simpson | Enum |
| `mp4_m2_style` | Meter 2 Ballistics | Simpson / Sifam / PPM | 3-way Enum | Simpson | Enum |
| `mp4_m3_style` | Meter 3 Ballistics | Simpson / Sifam / PPM | 3-way Enum | Simpson | Enum |
| `mp4_m4_style` | Meter 4 Ballistics | Simpson / Sifam / PPM | 3-way Enum | Simpson | Enum |
| `mp4_trim_1..4` | Trim Trimpots (1-4) | $-6.0$ to $+6.0$ | Continuous | $0.0$ | dB |
| `mp4_lamp_dimmer` | Dial Backlight Brightness | $0.0$ to $100.0$ | Continuous | $85.0$ | % |
| `mp4_ref_level` | Reference Zero Level | $+4\text{ dBu} / -20\text{ dBFS}$ or $-18\text{ dBFS}$ | 3-way Enum | $-20\text{ dBFS}$ | Enum |

---

## 4. C++ Plugin Scaffolding

```cpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "BallisticsCore.hpp"
#include <array>

namespace wbs::mp4 {

class MP4PluginProcessor : public engine::SharedPluginFrame {
public:
    MP4PluginProcessor();
    ~MP4PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    void setMeterStyle(size_t meterIdx, engine::MeterMovementStyle style) noexcept;
    void setMeterTrimDb(size_t meterIdx, float trimDb) noexcept;

    [[nodiscard]] float getNeedleAngle(size_t meterIdx) const noexcept;
    [[nodiscard]] engine::MeterMovementStyle getMeterStyle(size_t meterIdx) const noexcept;

private:
    std::array<engine::VuBallisticsFilter, 4> vuFilters_;
    std::array<engine::PpmBallisticsEngine, 4> ppmEngines_;
    std::array<engine::MeterMovementStyle, 4> meterStyles_{
        engine::MeterMovementStyle::TraditionalSimpson,
        engine::MeterMovementStyle::TraditionalSimpson,
        engine::MeterMovementStyle::TraditionalSimpson,
        engine::MeterMovementStyle::TraditionalSimpson
    };
    std::array<float, 4> trimsLinear_{ 1.0f, 1.0f, 1.0f, 1.0f };
};

} // namespace wbs::mp4
```

---

## 5. UI/UX Specification

- **Chassis Dimensions:** Standard 19" 2RU rack enclosure.
- **Physical Bezel:** Heavy anodized aluminum in Ward-Beck studio grey `#4E5158` with vintage silk-screened channel numbering (`METER 1`, `METER 2`, `METER 3`, `METER 4`).
- **Lamps:** Backlight illumination simulation with incandescent filament warmth or modern cool white LED glow.
