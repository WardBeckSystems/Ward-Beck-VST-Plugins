# Ward-Beck Systems XTM-4 Extended Range Test Meter - VST/AU Plugin Build Plan

**Module Name:** WBS XTM-4 Extended Range Precision Audio Test & Calibration Meter  
**Hardware Reference:** Ward-Beck Systems XTM4 Extended Range Test Meter (2014, Drawing Series `XTM4`, 2RU)  
**Target Architecture:** VST3 / AU / AAX / CLAP (C++20 / JUCE 7 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::engine::VuBallisticsFilter`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::PpmBallisticsEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::PhaseCorrelationEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp)

---

## 1. Hardware Architecture & Overview

The **XTM-4** is Ward-Beck Systems' flagship 2RU precision audio test instrument engineered for broadcast master control, quality assurance benches, and transmission facilities. It combines dual high-grade moving-needle analog movements with a high-brightness 8-character dot-matrix display, multi-format routing, and an 8-LED phase correlation bar.

```mermaid
graph TD
    In["Audio Input (Analog / AES-3 / SDI 1-8)"] --> Term["Input Impedance (HiZ 20kΩ / LowZ 600Ω)"]
    Term --> HPF["Test High-Pass Filter (HPO / HPI 18Hz)"]
    HPF --> Cal["Digital / Analog Calibration Pad"]
    Cal --> Ballistics["Dual Ballistics Processor (VU + PPM)"]
    Cal --> Phase["8-LED Phase Correlation Detector"]
    Ballistics --> NeedleA["Channel A Moving Needle (Simpson/Sifam/PPM)"]
    Ballistics --> NeedleB["Channel B Moving Needle (Simpson/Sifam/PPM)"]
    Phase --> PhaseBar["8-LED Discrete Phase Display"]
    Ballistics --> PeakDet["Peak Detection Threshold (-14dB to +14dB)"]
    PeakDet --> DotMatrix["8-Character LED Dot Matrix Display"]
```

### Core Hardware Features
1. **Dual Illuminated Moving-Needle Meters:** Channel A (Left) and Channel B (Right) with selectable physical movement styles (**Traditional Simpson, PPM Peak, and Modern Sifam**).
2. **Multi-Source Selection Matrix:**
   - Analog Pair: Front TRS (`A0`) & Rear XLR-3F (`A1`).
   - Digital AES Pair: Front TRS (`D0`) & Rear XLR/BNC (`D1`).
   - SDI Embedded Demux (Pairs `SA1`–`SA8` / `SB1`–`SB8`).
3. **8-Segment Phase Correlation Bar:** Instantaneous and integrated display from $-1.0$ (out of phase) to $+1.0$ (monaural in phase).
4. **Alphanumeric Dot-Matrix Readout:** 8-character LED display indicating active source, sample rate lock (`30kHz`–`96kHz`), calibration reference, and peak hold status.
5. **Switchable High-Pass Test Filter (HPI / HPO):** $18\text{ Hz}$ sub-audible DC and rumble rejection filter.
6. **Input Termination Switching:** Bridging ($>20\text{ k}\Omega$) versus Low-Z ($600\,\Omega$).

---

## 2. DSP Mathematical Specification

### 2.1 Multi-Ballistic Movement Dynamics
The analog meter movement is simulated using our 2nd-order electromechanical ballistic filter:
$$H_{needle}(s) = \frac{\omega_0^2}{s^2 + 2\zeta \omega_0 s + \omega_0^2}$$
- **Simpson Style:** $\omega_0 = 2\pi \cdot 2.1\text{ Hz}, \zeta = 0.65$ ($300\text{ ms}$ rise time, $1.0\%\text{--}1.5\%$ overshoot, amber dial).
- **Modern Sifam Style:** $\omega_0 = 2\pi \cdot 3.2\text{ Hz}, \zeta = 0.85$ ($200\text{ ms}$ settling, high damping, taut-band white dial).
- **PPM Style:** Dual-rate logarithmic envelope detector ($\tau_{att} = 5\text{ ms}$ or $10\text{ ms}$, $\text{decay} = 16\text{ dB/s}$ or $8\text{ dB/s}$).

### 2.2 Extended Range Sensitivity Scaling
In the XTM-4, the sensitivity attenuator scales the meter scale reference from $-60\text{ dBu}$ up to $+30\text{ dBu}$ in $2\text{ dB}$ steps, allowing precision measurement of noise floors, crosstalk, and high-level distribution lines.

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `xtm4_source` | Input Source | A0, A1, D0, D1, SDI-A, SDI-B | 6-way Enum | A1 (Rear XLR) | Enum |
| `xtm4_meter_style` | Needle Ballistics | Traditional Simpson / Modern Sifam / PPM | 3-way Enum | Traditional Simpson | Enum |
| `xtm4_cal_ref` | Meter Calibration Level | $-60.0$ to $+30.0$ | $2\text{ dB}$ steps | $+4.0$ | dBu |
| `xtm4_peak_thresh`| Peak Flasher Threshold | $-14.0$ to $+14.0$ rel ref | $1\text{ dB}$ steps | $+10.0$ | dB |
| `xtm4_hpf` | Sub-Audible High-Pass | HPO (Out) / HPI (In) | Toggle | HPO | Bool |
| `xtm4_impedance` | Line Termination | Hi-Z ($>20\text{k}\Omega$) / Low-Z ($600\Omega$) | Toggle | Hi-Z | Enum |
| `xtm4_phase_mute` | Solo / Phase Invert | Normal / Invert L / Invert R / Mute | 4-way Enum | Normal | Enum |

---

## 4. C++ Plugin Scaffolding

```cpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "BallisticsCore.hpp"

namespace wbs::xtm4 {

class XTM4PluginProcessor : public engine::SharedPluginFrame {
public:
    XTM4PluginProcessor();
    ~XTM4PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    void setMeterStyle(engine::MeterMovementStyle style) noexcept;
    void setCalibrationRefDbu(float dbu) noexcept;
    void setPeakThresholdDb(float threshDb) noexcept;
    void setHighPassEnabled(bool enabled) noexcept;

    [[nodiscard]] float getNeedleAngleA() const noexcept;
    [[nodiscard]] float getNeedleAngleB() const noexcept;
    [[nodiscard]] float getPhaseCorrelation() const noexcept;
    [[nodiscard]] const char* getDotMatrixText() const noexcept;

private:
    engine::VuBallisticsFilter vuNeedles_[2];
    engine::PpmBallisticsEngine ppmEngines_[2];
    engine::PhaseCorrelationEngine phaseCorrelation_;
    engine::MeterMovementStyle meterStyle_{ engine::MeterMovementStyle::TraditionalSimpson };

    float calRefDbu_{ 4.0f };
    float peakThreshDb_{ 10.0f };
    bool hpfEnabled_{ false };
};

} // namespace wbs::xtm4
```

---

## 5. UI/UX Specification

- **Chassis:** 2RU black anodized brushed aluminum broadcast rackmount with chamfered bezel.
- **Meters:** Dual large round backlit moving-needle meters with illuminated needles.
- **Dial Textures:**
  - *Simpson:* Amber parchment dial face, red arc above $0\text{ VU}$, classic American typography.
  - *Sifam:* Modern high-contrast bright white translucent dial, dual dBu and percentage scales.
  - *PPM:* BBC 1–7 linear-in-dB scale or Nordic $-12\text{--}+12\text{ dB}$ broadcast scale.
- **Dot-Matrix Readout:** 8-character 14-segment amber/red LED display simulating vacuum-fluorescent / LED alphanumeric displays.
