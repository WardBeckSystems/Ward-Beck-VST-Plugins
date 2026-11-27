# Ward-Beck Systems M480 Broadcast Limiter - VST/AU Plugin Build Plan

**Module Name:** WBS M480 Master Broadcast Peak Limiter  
**Hardware Reference:** Ward-Beck Systems M480 Dual Channel Limiter (Drawing `1202-01-002`, ca. 1976–1983)  
**Target Architecture:** VST3 / AU / AAX (JUCE 7 / C++20)  
**Shared Engine Dependency:** [`wbs::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/SharedPluginFrame.hpp), [`wbs::NonLinearCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/NonLinearCore.hpp), [`wbs::OversamplingEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/OversamplingEngine.hpp)

---

## 1. Hardware Architecture & Circuit Analysis

The M480 was engineered as Ward-Beck's broadcast-grade transmitter and STL protection limiter. Its purpose was to prevent transmitter over-modulation and tape saturation while preserving the natural perceived loudness and dynamics of the broadcast feed.

### Core Circuit Characteristics
1. **Ultra-Fast Peak Rectifier:** Discrete full-wave peak rectifier with sub-microsecond attack time ($< 50\,\mu\text{s}$) capturing instant transient overshoots.
2. **Dual Time-Constant Automatic Release Network:**
   - **Transient Cell ($RC_{fast}$):** Recovers rapidly ($20\text{ ms}$ to $60\text{ ms}$) following brief percussive transients (e.g. snare hits, gunshots, plosives), preventing audible hole punching.
   - **Program Cell ($RC_{slow}$):** Charges during sustained dense passages, extending release time to $500\text{ ms} - 2.5\text{ s}$ to eliminate pumping and breathing.
3. **FM Broadcast Pre-Emphasis Limiting:**
   - Selectable high-frequency pre-emphasis sidechain networks ($50\,\mu\text{s}$ European, $75\,\mu\text{s}$ North American) to prevent high-frequency splatter from overmodulating FM transmitters.
4. **Hard Clamping Protection:** Discrete zener-diode / bipolar safety clamp catching any remaining fractional-microsecond overshoots.

---

## 2. DSP Architecture & Mathematical Model

### 2.1 Dual Time-Constant Peak Detector
The envelope detector uses a dual coupled capacitor model:
$$\begin{aligned}
x_{peak}[n] &= \max(|x_L[n]|, |x_R[n]|) \\
\text{if } x_{peak}[n] > v_{fast}[n-1]:& \\
\quad v_{fast}[n] &= v_{fast}[n-1] + \alpha_{att} (x_{peak}[n] - v_{fast}[n-1]) \\
\text{else}:& \\
\quad v_{fast}[n] &= v_{fast}[n-1] \cdot \lambda_{fast} \\
\\
\text{if } x_{peak}[n] > v_{slow}[n-1]:& \\
\quad v_{slow}[n] &= v_{slow}[n-1] + \alpha_{slow\_att} (x_{peak}[n] - v_{slow}[n-1]) \\
\text{else}:& \\
\quad v_{slow}[n] &= v_{slow}[n-1] \cdot \lambda_{slow}
\end{aligned}$$
The composite gain reduction control voltage is dynamically blended:
$$v_c[n] = 0.7 \cdot v_{fast}[n] + 0.3 \cdot v_{slow}[n]$$

### 2.2 FM Pre-Emphasis Network
When engaged, the sidechain signal passes through a pre-emphasis filter matching the time constant $\tau \in \{50\,\mu\text{s}, 75\,\mu\text{s}\}$:
$$H_{pre}(s) = 1 + s\tau$$

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `m480_input_drive` | Input Drive | $-12.0$ to $+24.0$ | Continuous | 0.0 | dB |
| `m480_ceiling` | Output Ceiling | $-18.0$ to $0.0$ | Continuous | $-0.2$ | dBFS |
| `m480_rel_speed` | Release Recovery Speed | Slow, Auto, Fast | 3-way toggle | Auto | Enum |
| `m480_preemphasis` | De-Ess / Pre-Emphasis | Off, $50\,\mu\text{s}$, $75\,\mu\text{s}$ | 3 positions | Off | Enum |
| `m480_stereo_link` | Stereo Coupling | Dual Mono / Linked | 2 positions | Linked | Enum |
| `m480_clip_mode` | Output Clamp Style | Hard Zener / Soft Sat | 2-way toggle | Soft Sat | Enum |
| `m480_bypass` | Master Bypass | Active / Bypassed | Toggle | Active | Bool |

---

## 4. C++ Plugin Scaffolding

```cpp
// M480LimiterProcessor.hpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "NonLinearCore.hpp"
#include "OversamplingEngine.hpp"

namespace wbs {

class M480LimiterProcessor : public SharedPluginFrame {
public:
    M480LimiterProcessor();
    ~M480LimiterProcessor() override = default;

    const char* getPluginIdentifier() const noexcept override { return "WBS_M480_Limiter"; }
    uint32_t getPluginVersion() const noexcept override { return 0x010000; }

    void prepareHardwareState(double sampleRate, uint32_t maxBlockSize) override;
    void resetHardwareState() override;
    void processAudioCore(AudioBlock<float>& block) override;

private:
    float vFast_[2] = { 0.0f, 0.0f };
    float vSlow_[2] = { 0.0f, 0.0f };
    float preEmphasisState_[2] = { 0.0f, 0.0f };

    OversamplingEngine truePeakOversampler_;
    NonLinearCore zenerClamp_;

    float alphaAtt_ = 0.0f;
    float lambdaFast_ = 0.0f;
    float lambdaSlow_ = 0.0f;
};

} // namespace wbs
```

---

## 5. UI/UX Specification

- **Chassis Format:** 1RU broadcast master limiter rack unit with dark charcoal front panel and precision dual peak-reading LED ladders.
- **Display:** Horizontal fast LED peak-program meter (PPM) displaying $0$ to $20\text{ dB}$ of gain reduction in $1\text{ dB}$ increments.
- **Overload Indicator:** High-intensity red "OVER" lamp indicating active zener clamp engagement.

---

## 6. Verification & Test Plan

1. **Transient Overshoot Protection:** Feed $10\text{ dB}$ step transient pulse; verify peak output never exceeds ceiling parameter by more than $0.05\text{ dBFS}$.
2. **Dual Release Decay:** Verify fast transient decay completes in under $50\text{ ms}$, while continuous tone release decays at $> 1.0\text{ s}$ under Auto mode.
3. **True Peak Invariance:** Run inter-sample peak stress test with $4\times$ oversampled measurement; verify zero inter-sample clipping beyond ceiling.
