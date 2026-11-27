# Ward-Beck Systems Master Vintage Channel Strip - VST/AU Plugin Build Plan

**Module Name:** WBS Master 80-Series Vintage Channel Strip  
**Hardware Reference:** Ward-Beck Systems 80-Series Master Channel Bay (M460 / M470 Console Bay Architecture, ca. 1974–1985)  
**Target Architecture:** VST3 / AU / AAX (JUCE 7 / C++20)  
**Shared Engine Dependency:** All shared cores ([`wbs::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/SharedPluginFrame.hpp), [`wbs::StateVariableCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/StateVariableCore.hpp), [`wbs::PwmChopperCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/PwmChopperCore.hpp), [`wbs::PowerSummingEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/PowerSummingEngine.hpp), [`wbs::NonLinearCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/NonLinearCore.hpp), [`wbs::OversamplingEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/OversamplingEngine.hpp))

---

## 1. Hardware Architecture & Signal Chain

The **Master Vintage Channel Strip** integrates the entire heritage of Ward-Beck Systems broadcast engineering into a single flagship channel processor. It models an entire physical channel module plugged into an 80-series mainframe, encompassing input preamp, high/low cutoff filtering, selectable equalizer topology, PWM dynamics, brickwall limiting, and bus output driving.

### Modular Signal Flow
```
[ Balanced Input ]
        │
        ▼
[ Jensen Input Transformer & Preamp (Iron Saturation) ]
        │
        ▼
[ M404 / M464 18 dB/oct HPF & LPF Cutoff Filters ]
        │
        ▼
[ EQ Section (Selectable Topologies: M402 / M462A / M462B / M522B) ]
        │ ◄─── (Routing Switch: Dyn Pre/Post EQ) ───►
        ▼
[ M406 Pulse-Width Modulation (PWM) Chopper Compressor ]
        │
        ▼
[ M480 Dual Time-Constant Peak Limiter & FM De-Esser ]
        │
        ▼
[ 4-141 Bus Driver & Rail Sag Non-Linear Output Stage ]
        │
        ▼
[ Master Channel Fader (+10 dB to -inf) ]
```

---

## 2. DSP Architecture & Routing Engine

### 2.1 Dynamic Signal Reordering
The channel strip supports zero-latency module reordering:
- **Routing Mode A (Default):** Preamp $\rightarrow$ Filters $\rightarrow$ EQ $\rightarrow$ Dynamics $\rightarrow$ Limiter $\rightarrow$ Bus.
- **Routing Mode B (Dyn Pre-EQ):** Preamp $\rightarrow$ Filters $\rightarrow$ Dynamics $\rightarrow$ EQ $\rightarrow$ Limiter $\rightarrow$ Bus.

### 2.2 Switchable EQ Topology Matrix
The EQ slot dynamically instantiates and routes through the user's chosen circuit model:
1. **M402 Model:** Stepped toroid inductor LC tank with 5 presence detents and 60 Hz notch.
2. **M462A Model:** 3-band state-variable channel strip EQ with sweepable mid Q.
3. **M462B Model:** 4-band fully parametric EQ with dual sweepable mids.
4. **M522B Model:** ST television console EQ with high-voltage rails ($\pm25\text{V}$) and switched Narrow/Wide Q buttons.

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `ch_preamp_gain` | Input Preamp Gain | $-18.0$ to $+36.0$ | Continuous | 0.0 | dB |
| `ch_preamp_iron` | Input Iron Drive | $0.0$ to $100.0$ | Continuous | 20.0 | % |
| `ch_filter_hpf` | M404 HPF Frequency | Off, $20.0$ to $400.0$ | Continuous (Log) | Off | Hz |
| `ch_filter_lpf` | M404 LPF Frequency | $4000.0$ to $25000.0$, Off | Continuous (Log) | Off | Hz |
| `ch_eq_model` | EQ Topology Select | M402, M462A, M462B, M522B | 4-way switch | M462B | Enum |
| `ch_eq_routing` | Routing Order | EQ $\rightarrow$ Dyn / Dyn $\rightarrow$ EQ | 2-way toggle | EQ $\rightarrow$ Dyn | Enum |
| `ch_pwm_thresh` | M406 Comp Threshold | $-40.0$ to $+10.0$ | Continuous | $-12.0$ | dB |
| `ch_pwm_ratio` | M406 Comp Ratio | 2:1, 3:1 | 2-way switch | 2:1 | Ratio |
| `ch_pwm_makeup` | M406 Make-Up Gain | $0.0$ to $+18.0$ | Continuous | 0.0 | dB |
| `ch_lim_thresh` | M480 Limiter Threshold | $-12.0$ to $0.0$ | Continuous | 0.0 | dBFS |
| `ch_lim_rel` | M480 Release Mode | Auto, Fast, Slow | 3 positions | Auto | Enum |
| `ch_bus_rail_sag`| 4-141 Bus Rail Sag | $0.0$ to $100.0$ | Continuous | 25.0 | % |
| `ch_master_fader`| Master Channel Fader | $-\infty$ to $+10.0$ | Continuous | 0.0 | dB |
| `ch_phase_inv` | Phase Invert | Normal / Inverted | Toggle | Normal | Bool |
| `ch_master_bypass`| Channel Strip Bypass | Active / Bypassed | Toggle | Active | Bool |

---

## 4. C++ Plugin Scaffolding

```cpp
// MasterChannelStripProcessor.hpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "StateVariableCore.hpp"
#include "PwmChopperCore.hpp"
#include "PowerSummingEngine.hpp"
#include "NonLinearCore.hpp"
#include "OversamplingEngine.hpp"

namespace wbs {

class MasterChannelStripProcessor : public SharedPluginFrame {
public:
    MasterChannelStripProcessor();
    ~MasterChannelStripProcessor() override = default;

    const char* getPluginIdentifier() const noexcept override { return "WBS_Master_Channel_Strip"; }
    uint32_t getPluginVersion() const noexcept override { return 0x010000; }

    void prepareHardwareState(double sampleRate, uint32_t maxBlockSize) override;
    void resetHardwareState() override;
    void processAudioCore(AudioBlock<float>& block) override;

private:
    NonLinearCore inputTransformer_;
    StateVariableCore filterHpf_[2];
    StateVariableCore filterLpf_[2];

    // Selectable EQ Section
    uint32_t currentEqModel_ = 2; // Default M462B
    StateVariableCore eqBands_[4][2];

    // Dynamics Section
    PwmChopperCore pwmCompressor_[2];
    float limFastEnv_[2] = { 0.0f, 0.0f };
    float limSlowEnv_[2] = { 0.0f, 0.0f };

    // Console Bus & Output
    PowerSummingEngine busSumming_;
    NonLinearCore outputDriver_;
    OversamplingEngine oversampler_;
};

} // namespace wbs
```

---

## 5. UI/UX Specification

- **Module Format:** Full-height vertical console channel strip (modular modular rack or full console bay view).
- **Navigation:** Segmented navigation drawer allowing instantaneous zooming into individual module cards (Preamp / Filters / EQ / Dynamics / Master Fader).
- **Visual Metering:**
  - Multi-segment LED peak bar for input level and output level.
  - Dual needle meters for PWM Compressor Gain Reduction and Limiter Action.
  - DC Rail sag indicator simulating console power bus fluctuation.

---

## 6. Verification & Test Plan

1. **Full Strip Latency Verification:** Verify reported plugin PDC (Plugin Delay Compensation) accurately matches the oversampler latency in all modes.
2. **Topology Hot-Swapping:** Switch between M402, M462A, M462B, and M522B live during playback; verify zero audio drops, zero clicks, and continuous sample-rate stability.
3. **Heavy Mix Saturation Stability:** Drive channel strip into $+24\text{ dB}$ overload; verify musical saturation roll-off, absence of harsh digital wrap-around, and absolute limiter ceiling containment.
