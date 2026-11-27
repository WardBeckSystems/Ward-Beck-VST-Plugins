# Ward-Beck Systems Console Channel Fader - VST/AU Plugin Build Plan

**Module Name:** WBS Precision Console Channel Fader & Routing Strip  
**Hardware Reference:** Ward-Beck Systems P&G 100mm Conductive Plastic Console Fader & Routing Sub-Panel (WBS St Series & 460 Consoles)  
**Target Architecture:** VST3 / AU / AAX / CLAP (C++20 / JUCE 7 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::engine::PowerSummingEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/PowerSummingEngine.hpp), [`wbs::engine::ParameterEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/ParameterEngine.hpp)

---

## 1. Hardware Architecture & Overview

The **Console Channel Fader** module replicates the physical control surface, resistive track ballistics, and summing routing of a vintage Ward-Beck broadcast console channel output section:

```mermaid
graph TD
    In["Audio Input (Pre-Fader)"] --> Phase["Phase Polarity Invert (0° / 180°)"]
    Phase --> Fader["100mm Precision Conductive Plastic Fader (-∞ to +10 dB)"]
    Fader --> Mute["Channel Cut / Mute (Clickless Opto-FET Shunt)"]
    Mute --> Solo["PFL / AFL Solo Bus Tap"]
    Mute --> Pan["Active Stereo Pan Pot (Selectable Pan Laws)"]
    
    Pan --> BusRouting{"8-Bus Matrix + Stereo Program Bus"}
    BusRouting --> Bus1_8["Subgroup Buses 1 through 8"]
    BusRouting --> PgmStereo["Master Stereo Program Bus (L / R)"]
    
    Fader --> MeterTap["Pre/Post Fader Meter Tap"]
    MeterTap --> VertMeter["Vertical Channel Level & Peak LED Meter"]
```

### Core Hardware Features
1. **100mm Penny & Giles Style Conductive Plastic Fader:**
   - Logarithmic audio taper with expanded mechanical resolution around the nominal $0\text{ dB}$ "sweet spot" ($-10\text{ dB}$ to $+6\text{ dB}$).
   - Top-end gain boost up to $+10\text{ dB}$.
   - True infinite cut ($-\infty\text{ dB}$) at bottom travel.
2. **Clickless Cut / Mute Switch:**
   - Simulated opto-FET silent shunting preventing audio clicks or dc thumps during rapid on-air switching.
3. **PFL (Pre-Fade Listen) & AFL (After-Fade Listen) Solo:**
   - Broadcast solo logic feeding the console monitor bus without altering master program feeds.
4. **Pan Pot with Selectable Pan Laws:**
   - **$-3\text{ dB}$ Constant Power:** Standard for modern stereo music mixing.
   - **$-4.5\text{ dB}$ Broadcast Hybrid:** Standard CBC/BBC console law for speech center focus.
   - **$-6\text{ dB}$ Linear Voltage:** Eliminates mono acoustic center buildup.
5. **Summing Bus Assign Matrix:**
   - Directly interfaces with the [`WBS_M4141_Power_Summing`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/M4141_Power_Summing/PluginProcessor.hpp) virtual-earth bus engine. Assigns channel signal to Subgroups 1–8 and Stereo Master.

---

## 2. DSP Mathematical Specification

### 2.1 100mm Fader Taper Equation
The physical fader travel $d \in [0.0, 1.0]$ is converted to linear audio gain via a segmented log-linear mapping:
$$g_{fader}(d) = \begin{cases} 
0.0 & d \le 0.02 \\
10^{\frac{60 \cdot (d - 0.75) / 0.75}{20}} & 0.02 < d \le 0.75 \\
10^{\frac{10 \cdot (d - 0.75) / 0.25}{20}} & 0.75 < d \le 1.0 
\end{cases}$$
where $d = 0.75$ corresponds exactly to $0\text{ dB}$ nominal unity gain.

### 2.2 Pan Law Transfer Functions
Given normalized pan position $p \in [-1.0, +1.0]$:
- Let $\theta = \frac{\pi}{4} \cdot (p + 1.0) \in [0, \pi/2]$.
- **$-3\text{ dB}$ Law:** $g_L = \cos(\theta), \quad g_R = \sin(\theta)$
- **$-4.5\text{ dB}$ Law:** $g_L = \sqrt{\cos(\theta) \cdot (1 - \frac{p+1}{2})}, \quad g_R = \sqrt{\sin(\theta) \cdot \frac{p+1}{2}}$
- **$-6\text{ dB}$ Law:** $g_L = \frac{1 - p}{2}, \quad g_R = \frac{1 + p}{2}$

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `fader_level` | Channel Fader | $-\infty$ to $+10.0$ | Continuous (Log) | $0.0$ | dB |
| `fader_pan` | Stereo Pan | $-100.0$ (L) to $+100.0$ (R) | Continuous | $0.0$ | % |
| `fader_mute` | Channel Mute / Cut | Active / Muted | Toggle | Active | Bool |
| `fader_solo` | Channel Solo (PFL/AFL) | Off / PFL / AFL | 3-way Enum | Off | Enum |
| `fader_pan_law` | Pan Law Curve | $-3\text{ dB}, -4.5\text{ dB}, -6\text{ dB}$ | 3 positions | $-3\text{ dB}$ | Enum |
| `fader_phase` | Phase Invert | 0° / 180° | Toggle | 0° | Bool |
| `fader_bus_assign`| Bus Assignment | Stereo Master, Buses 1–8 | Bitfield / Matrix | Master | Bits |

---

## 4. C++ Plugin Scaffolding

```cpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "ParameterEngine.hpp"

namespace wbs::fader {

class ConsoleFaderProcessor : public engine::SharedPluginFrame {
public:
    ConsoleFaderProcessor();
    ~ConsoleFaderProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    void setFaderPosition(float normalizedTravel) noexcept;
    void setPanPosition(float panNorm) noexcept;
    void setMute(bool muted) noexcept;

    [[nodiscard]] float getOutputMeter(size_t ch) const noexcept;

private:
    float faderGainLinear_{ 1.0f };
    float panGainL_{ 0.707f };
    float panGainR_{ 0.707f };
    bool mute_{ false };
    bool phaseInvert_{ false };

    engine::ParameterSmoother faderSmoother_;
    float outPeak_[2]{ 0.0f, 0.0f };
};

} // namespace wbs::fader
```

---

## 5. UI/UX Specification

- **Fader Visual:** Long-throw 100mm silver aluminum fader cap traveling along a calibrated scale plate marked $+10, +5, 0, -5, -10, -20, -30, -40, -\infty$.
- **Pan Pot:** Precision center-detented aluminum knob with red indicator line.
- **Pushbuttons:** Large illuminated square broadcast pushbuttons for `MUTE` (red) and `SOLO` (yellow).
