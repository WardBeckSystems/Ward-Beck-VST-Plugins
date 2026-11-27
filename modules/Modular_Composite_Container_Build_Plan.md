# Ward-Beck Systems Modular Composite Container Channel Strip - VST/AU Plugin Build Plan

**Module Name:** WBS Master Console Modular Composite Channel Strip & Container  
**Hardware Reference:** Ward-Beck Systems Complete Modular Console Architecture (WBS St Series, 460 Series, and Custom Broadcast Desks)  
**Target Architecture:** VST3 / AU / AAX / CLAP (C++20 / JUCE 7 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::engine::NonLinearCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/NonLinearCore.hpp), [`wbs::engine::StateVariableCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/StateVariableCore.hpp), [`wbs::engine::PwmChopperCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/PwmChopperCore.hpp), [`wbs::engine::PowerSummingEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/PowerSummingEngine.hpp), [`wbs::engine::BallisticsCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp)

---

## 1. Hardware Architecture & Modular Container Overview

The **Modular Composite Container** is an "All-in-One" vintage console channel strip that faithfully houses the complete chain of Ward-Beck Systems hardware processing modules inside a single unified plugin chassis with dynamic module routing:

```mermaid
graph TD
    In["Audio Input"] --> Preamp["1. Preamp Stage (Discrete Transformer & Iron Saturation)"]
    Preamp --> Filter["2. Cutoff Filter Stage (M404/M464 HPF & LPF)"]
    
    Filter --> RouteSwitch{"Routing Matrix"}
    
    RouteSwitch -->|EQ -> Dyn| EQ1["3. Primary EQ (M402 / M462A / M462B / M522B)"]
    EQ1 --> Gate["4. Dynamics 1: Gate (M467 Noise Gate & Expander)"]
    Gate --> Comp["5. Dynamics 2: Compressor (M406 PWM / M466 VCA)"]
    Comp --> EQ2["6. Secondary EQ (Post-Compression Tone Sculpting)"]
    
    RouteSwitch -->|Dyn -> EQ| Gate_alt["Dynamics 1 & 2 (Gate + Compressor)"]
    Gate_alt --> EQ1_alt["Primary & Secondary EQ Stages"]
    
    EQ2 --> Fader["7. Output Section (100mm Conductive Plastic Fader & Pan)"]
    EQ1_alt --> Fader
    
    Fader --> Out["Channel Output & Console Bus Summing"]
    
    Comp -.-> MeterBay["8. Multi-Style Meter Bay (Simpson / Sifam / PPM / Vertical)"]
    Gate -.-> MeterBay
```

---

## 2. Integrated Module Slots

### Slot 1: Transformer Preamp & Input Stage
- **Hardware Circuit:** Jensen JE-115K-E input transformer and discrete discrete bipolar class-A preamp stage.
- **Controls:** Input Gain ($-12\text{ dB}$ to $+60\text{ dB}$), $-20\text{ dB}$ Pad, Phase Invert, and Iron Saturation Drive ($0\%\text{--}100\%$).

### Slot 2: M404 / M464 Cutoff Filters
- **Circuit:** Cascaded 3rd-order $18\text{ dB/octave}$ Butterworth/Bessel filters.
- **Controls:** HPF ($20\text{ Hz}\text{--}400\text{ Hz}$) with bypass; LPF ($4\text{ kHz}\text{--}25\text{ kHz}$) with bypass.

### Slot 3: Primary Equalizer (Pre-Dynamics)
- **Selectable Circuit Topology:**
  1. **M402 Stepped Inductor:** Toroid inductors with $60\text{ Hz}$ hum notch and 5-position mid LC presence tank.
  2. **M462A Channel EQ:** Active Kerwin-Huelsman-Newcomb (KHN) 4-126 state-variable filter.
  3. **M462B Parametric EQ:** Dual fully swept parametric bands with continuous Q control ($0.5$ to $5.0$).
  4. **M522B Broadcast EQ:** High/low shelving plus bell midrange with transformer line driver.

### Slot 4: Dynamics 1 — M467 Noise Gate & Expander
- **Circuit:** Precision differential FET phase-cancellation gate.
- **Controls:** Threshold ($-50\text{ dBm}$ to $0\text{ dBm}$), Attenuation Depth (up to $-50\text{ dB}$), Release ($0.1\text{ s}\text{--}5.0\text{ s}$), and anti-click slew shaper.
- **Visual:** Dedicated vertical edgewise attenuation meter needle.

### Slot 5: Dynamics 2 — Compressor / Limiter
- **Selectable Dynamics Engine:**
  1. **M406 PWM Chopper Compressor:** Rodger Beck 1968 $100\text{ kHz}$ linear ramp chopper gain cell with $8\times$ oversampling and active LC reconstruction filter.
  2. **M466 Multiplier Compressor-Limiter:** Discrete thermally coupled four-quadrant multiplier with independent $50\mu\text{s}$ limiter and dual warning LEDs ($6\text{ dB}$ green, $12\text{ dB}$ yellow).
- **Visual:** Dedicated vertical edgewise gain-reduction meter needle.

### Slot 6: Secondary Equalizer (Post-Dynamics)
- Dedicated post-compression high-shelf air band ($12\text{ kHz}\text{--}20\text{ kHz}$) and presence lift.

### Slot 7: Output Channel Fader & Pan Section
- **100mm Conductive Plastic Fader:** Logarithmic audio curve with $+10\text{ dB}$ headroom.
- **Active Pan Pot:** Switchable pan laws ($-3\text{ dB}, -4.5\text{ dB}, -6\text{ dB}$).
- **Clickless Opto Mute & PFL/AFL Solo.**

### Slot 8: Multi-Style Metering Crown
- Selectable at the top of the strip:
  - **Traditional Simpson:** Classic warm amber parchment moving coil (ANSI C16.5).
  - **Modern Sifam:** Crisp high-contrast white taut-band movement.
  - **European PPM:** Logarithmic peak program meter (DIN / BBC).
  - **Dual Vertical Edgewise Meters:** Upright side-by-side meters for simultaneous Compressor Gain Reduction and Noise Gate Attenuation.

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `strip_preamp_gain` | Preamp Gain | $-12.0$ to $+60.0$ | Continuous | $0.0$ | dB |
| `strip_iron_drive` | Transformer Saturation | $0.0$ to $100.0$ | Continuous | $25.0$ | % |
| `strip_routing` | Routing Order | Pre-EQ -> Dyn -> Post-EQ / Dyn -> Dual-EQ | 2-way Toggle | Pre-EQ -> Dyn | Enum |
| `strip_eq_model` | Primary EQ Engine | M402 / M462A / M462B / M522B | 4-way Enum | M462B | Enum |
| `strip_comp_model`| Compressor Engine | M406 PWM / M466 Multiplier | 2-way Enum | M466 | Enum |
| `strip_meter_style`| Meter Bay Style | Simpson / Sifam / PPM / Dual Vertical | 4-way Enum | Dual Vertical | Enum |
| `strip_fader` | 100mm Console Fader | $-\infty$ to $+10.0$ | Continuous | $0.0$ | dB |
| `strip_pan` | Stereo Pan | $-100.0$ to $+100.0$ | Continuous | $0.0$ | % |

---

## 4. C++ Plugin Scaffolding

```cpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "StateVariableCore.hpp"
#include "PwmChopperCore.hpp"
#include "BallisticsCore.hpp"
#include "NonLinearCore.hpp"

namespace wbs::composite_strip {

enum class EqSelect : uint8_t { M402 = 0, M462A, M462B, M522B };
enum class CompSelect : uint8_t { M406_PWM = 0, M466_Multiplier };

class ModularCompositeStripProcessor : public engine::SharedPluginFrame {
public:
    ModularCompositeStripProcessor();
    ~ModularCompositeStripProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    void setPrimaryEqModel(EqSelect model) noexcept;
    void setCompressorModel(CompSelect model) noexcept;
    void setMeterStyle(engine::MeterMovementStyle style) noexcept;

    [[nodiscard]] float getCompGrNeedle() const noexcept;
    [[nodiscard]] float getGateAttenNeedle() const noexcept;
    [[nodiscard]] float getMainMeterNeedle() const noexcept;

private:
    // Core Processing Blocks
    engine::NonLinearTransformerCore preampIron_[2];
    engine::StateVariableFilterCore hpfFilters_[2];
    engine::StateVariableFilterCore lpfFilters_[2];
    engine::StateVariableFilterCore parametricEq_[2][4];
    engine::PwmChopperCore pwmCompressor_[2];
    engine::VerticalEdgewiseMeterCore compGrMeter_;
    engine::VerticalEdgewiseMeterCore gateAttenMeter_;
    engine::VuBallisticsFilter mainVuMeter_;

    EqSelect eqModel_{ EqSelect::M462B };
    CompSelect compModel_{ CompSelect::M466_Multiplier };
    engine::MeterMovementStyle meterStyle_{ engine::MeterMovementStyle::TraditionalSimpson };

    float faderLinear_{ 1.0f };
    float panL_{ 0.707f };
    float panR_{ 0.707f };
};

} // namespace wbs::composite_strip
```

---

## 5. UI/UX Specification

- **Modular Bay Layout:**
  - Full-height vintage channel strip divided into structured modules with authentic cream/grey enamel backgrounds.
  - Quick-swap module headers allowing the user to click and swap the EQ or Compressor engine on the fly.
  - Side-by-side vertical meters for the gate and compressor, topped by a large switchable moving-needle crown meter.
