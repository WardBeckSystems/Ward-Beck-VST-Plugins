# Ward-Beck Systems AMS8 8-Channel Multitrack Meter - VST/AU Plugin Build Plan

**Module Name:** WBS AMS8 8-Channel Multitrack & Surround Audio Meter  
**Hardware Reference:** Ward-Beck Systems AMS8-1 / AMS8-2 / AMS8-1AN Audio Monitor & Metering System (ca. 2014–2018, 1RU/2RU)  
**Target Architecture:** VST3 / AU / AAX / CLAP (C++20 / JUCE 7 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::engine::VuBallisticsFilter`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::PpmBallisticsEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp)

---

## 1. Hardware Architecture & Overview

The **AMS8** is Ward-Beck Systems' dedicated 8-channel multichannel monitoring and metering system. Designed for surround production ($5.1$ and $7.1$), 8-bus console stems, and multitrack DAWs via DB25 and Quad Twisted Pair (QTP) cabling, the AMS8 provides **8 parallel high-precision meters side by side**:

```mermaid
graph TD
    In8["8-Channel Audio Bus (L, R, C, LFE, Ls, Rs, Sl, Sr)"] --> InputMux["Channel Routing & Solo / Mute Matrix"]
    InputMux --> Ch1["Channel 1 Meter (VU + PPM)"]
    InputMux --> Ch2["Channel 2 Meter (VU + PPM)"]
    InputMux --> Ch3["Channel 3 Meter (VU + PPM)"]
    InputMux --> Ch4["Channel 4 Meter (VU + PPM)"]
    InputMux --> Ch5["Channel 5 Meter (VU + PPM)"]
    InputMux --> Ch6["Channel 6 Meter (VU + PPM)"]
    InputMux --> Ch7["Channel 7 Meter (VU + PPM)"]
    InputMux --> Ch8["Channel 8 Meter (VU + PPM)"]
    Ch1 --> MonBus["Headphone / Solo Monitor Bus"]
    Ch2 --> MonBus
    Ch3 --> MonBus
    Ch4 --> MonBus
    Ch5 --> MonBus
    Ch6 --> MonBus
    Ch7 --> MonBus
    Ch8 --> MonBus
```

### Core Hardware Features
1. **8 Parallel High-Resolution Meter Channels:**
   - Dual-mode visualization: Switchable between **8 Vertical Precision Bargraphs** and **8-Wide Analog Edgewise Needle Indicators**.
   - Dual ballistics per channel: Simultaneous VU and PPM with 3-second peak hold and Sticky™ peak LEDs.
2. **Channel Format Presets:**
   - `Stereo x 4` (Four discrete stereo pairs)
   - `5.1 Surround + Stereo Aux` (L, R, C, LFE, Ls, Rs + Aux L, Aux R)
   - `7.1 Surround` (L, R, C, LFE, Lss, Rss, Lsr, Rsr)
   - `8-Bus Console Stems` (Buses 1 through 8)
3. **Per-Channel Solo & Mute Bus:** Allows instant auditioning of any combination of the 8 channels through a dedicated headphone/monitor feed.
4. **Phase Correlation Selector:** Pairwise phase correlation between any two adjacent channels (e.g., L/R, C/Sub, Ls/Rs).

---

## 2. DSP Mathematical Specification

### 2.1 8-Channel Decoupled Ballistics Engine
Audio passes through with zero latency. For each channel $c \in [0, 7]$:
- Full-wave rectification of incoming sample $x_c[n]$.
- VU ballistic filter simulating standard mass-spring response:
  $$y_{vu,c}[n] = b_0 |x_c[n]| + b_1 x_{c,1} + b_2 x_{c,2} - a_1 y_{c,1} - a_2 y_{c,2}$$
- PPM logarithmic envelope detector with configurable Type 1 / Type 2 decay.
- Sticky™ peak comparator checking $|x_c[n]| \ge -3\text{ dBFS}$ ($+21\text{ dBu}$).

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `ams8_channel_layout`| Channel Grouping | 8-Stem, 5.1+2, 7.1, 4x Stereo | 4-way Enum | 8-Stem | Enum |
| `ams8_meter_mode` | Display Mode | 57-Seg LED Bargraph / Edgewise Needle | Toggle | Bargraph | Enum |
| `ams8_ballistics` | Meter Ballistics | Simpson / Modern Sifam / PPM Type 1 / PPM Type 2 | 4-way Enum | Simpson | Enum |
| `ams8_cal_ref` | Reference Calibration | $-20, -18, -16, -14$ | 4-way Enum | $-20$ | dBFS |
| `ams8_solo_1..8` | Solo (Ch 1–8) | Active / Off | 8 Toggles | Off | Bool |
| `ams8_mute_1..8` | Mute (Ch 1–8) | Active / Off | 8 Toggles | Off | Bool |
| `ams8_trim_1..8` | Channel Trim (1–8) | $-12.0$ to $+12.0$ | Continuous | $0.0$ | dB |

---

## 4. C++ Plugin Scaffolding

```cpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "BallisticsCore.hpp"
#include <array>

namespace wbs::ams8 {

class AMS8PluginProcessor : public engine::SharedPluginFrame {
public:
    AMS8PluginProcessor();
    ~AMS8PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    void setSolo(size_t ch, bool soloed) noexcept;
    void setMute(size_t ch, bool muted) noexcept;
    void setTrimDb(size_t ch, float trimDb) noexcept;

    [[nodiscard]] float getVuLevelDb(size_t ch) const noexcept;
    [[nodiscard]] float getPpmLevelDb(size_t ch) const noexcept;
    [[nodiscard]] bool getStickyPeak(size_t ch) const noexcept;

private:
    std::array<engine::VuBallisticsFilter, 8> vuFilters_;
    std::array<engine::PpmBallisticsEngine, 8> ppmEngines_;
    std::array<bool, 8> soloStates_{ false };
    std::array<bool, 8> muteStates_{ false };
    std::array<float, 8> trimsLinear_{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
};

} // namespace wbs::ams8
```

---

## 5. UI/UX Specification

- **Chassis Dimensions:** 1RU or 2RU ultra-wide rack enclosure.
- **Display Bay:** 8 vertically aligned high-density meter channels arranged across the front panel, with silk-screened channel indices ($1\text{--}8$ or $L, R, C, \text{LFE}, Ls, Rs, Sl, Sr$).
- **Solo/Mute Buttons:** Backlit push-switches with amber tally LEDs for Solo and red tally LEDs for Mute.
