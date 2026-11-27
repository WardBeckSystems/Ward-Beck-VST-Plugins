# Ward-Beck Systems 4-141 Power Summing & Bus Matrix - VST/AU Plugin Build Plan

**Module Name:** WBS 4-141 Console Summing & Power Rail Bus Engine  
**Hardware Reference:** Ward-Beck Systems 4-141 Summing Amplifier (Drawing `B 4-141-02-001`, ca. 1974–1982)  
**Target Architecture:** VST3 / AU / AAX (JUCE 7 / C++20)  
**Shared Engine Dependency:** [`wbs::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/SharedPluginFrame.hpp), [`wbs::PowerSummingEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/PowerSummingEngine.hpp), [`wbs::NonLinearCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/NonLinearCore.hpp)

---

## 1. Hardware Architecture & Circuit Analysis

Console summing in vintage analog desks is fundamentally non-linear. The Ward-Beck 4-141 summing amplifier is a virtual-earth current-summing operational circuit. When 16 to 32 active channel strips feed balanced audio into the summing bus, several physical circuit interactions occur:

1. **Virtual-Earth Bus Loading:**
   - As more channels are unmuted, the effective source resistance shunting the summing junction changes:
$$R_{in\_eff} = \frac{R_{bus}}{N_{active}}$$
   - This increases the noise gain of the summing op-amp ($A_v = 1 + \frac{R_f}{R_{in\_eff}}$), narrowing its closed-loop bandwidth and subtly softening ultrasonic transient harshness.
2. **Central DC Power Rail Sag ($\pm15\text{V} / \pm22\text{V} / \pm25\text{V}$):**
   - Ward-Beck consoles derived bus power from central linear supplies. High-current low-frequency transients simultaneously drawn by multiple channels pull down the DC rail voltages:
$$V_{rail}(t) = V_{nominal} - R_{internal} \cdot I_{draw}(t) - \frac{1}{C_{filter}} \int I_{draw}(t) dt$$
   - Rail droop dynamically lowers the maximum instantaneous headroom, inducing subtle harmonic saturation that glues the mix together.
3. **Backplane Bus Crosstalk:**
   - Multi-pin motherboard PCB traces exhibit inter-track capacitive coupling ($C_{cross} \approx 15\text{ pF}$), introducing subtle HF crosstalk ($+6\text{ dB/octave}$ slope, $-80\text{ dB}$ at $10\text{ kHz}$) between stereo channels that enriches spatial stereo depth.
4. **WBS Output Iron Transformer:**
   - Custom steel/nickel core transformer adding low-end punch and sub-harmonic warmth.

---

## 2. DSP Architecture & Mathematical Model

The 4-141 plugin uses [`wbs::PowerSummingEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/PowerSummingEngine.hpp) and [`wbs::NonLinearCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/engine/NonLinearCore.hpp).

### 2.1 Dynamic Rail Compression Equation
Let the instantaneous total audio power in the bus block be $P_{bus}[n]$. The dynamic rail sag $\Delta V[n]$ is integrated with a leaky RC filter:
$$\Delta V[n] = \Delta V[n-1] + \frac{\Delta t}{R_s C_{bank}} \left(k_{load} \cdot P_{bus}[n] - \Delta V[n-1]\right)$$
The effective instantaneous clipping threshold $V_{clip}[n]$ becomes:
$$V_{clip}[n] = V_{nominal} - \Delta V[n]$$
Audio passing through the virtual-earth stage is scaled by the normalized headroom ratio:
$$x_{sat}[n] = V_{clip}[n] \cdot \tanh\left(\frac{x[n]}{V_{clip}[n]}\right)$$

### 2.2 Motherboard Crosstalk Matrix
Stereo channels are coupled with a high-pass differentiated crosstalk coefficient:
$$\begin{aligned}
y_L[n] &= x_L[n] + k_{cross} \cdot (x_R[n] - x_R[n-1]) \\
y_R[n] &= x_R[n] + k_{cross} \cdot (x_L[n] - x_L[n-1])
\end{aligned}$$

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `m4141_channel_count` | Console Channels | 8, 16, 24, 32 | 4 positions | 24 | Ch |
| `m4141_rail_voltage` | Console Rail Voltage | $\pm15\text{V}, \pm22\text{V}, \pm25\text{V}$ | 3 positions | $\pm22\text{V}$ | Enum |
| `m4141_rail_sag` | Power Rail Sag Amount | $0.0$ to $100.0$ | Continuous | 40.0 | % |
| `m4141_bus_drive` | Bus Injection Drive | $-12.0$ to $+12.0$ | Continuous | 0.0 | dB |
| `m4141_iron_sat` | Output Transformer Iron | $0.0$ to $100.0$ | Continuous | 30.0 | % |
| `m4141_crosstalk` | Motherboard Crosstalk | Off, Vintage, Modern | 3 positions | Vintage | Enum |
| `m4141_master_trim` | Master Bus Output Trim | $-12.0$ to $+12.0$ | Continuous | 0.0 | dB |
| `m4141_bypass` | Engine Bypass | Active / Bypassed | Toggle | Active | Bool |

---

## 4. C++ Plugin Scaffolding

```cpp
// M4141PowerSummingProcessor.hpp
#pragma once
#include "SharedPluginFrame.hpp"
#include "PowerSummingEngine.hpp"
#include "NonLinearCore.hpp"

namespace wbs {

class M4141PowerSummingProcessor : public SharedPluginFrame {
public:
    M4141PowerSummingProcessor();
    ~M4141PowerSummingProcessor() override = default;

    const char* getPluginIdentifier() const noexcept override { return "WBS_4_141_Power_Summing"; }
    uint32_t getPluginVersion() const noexcept override { return 0x010000; }

    void prepareHardwareState(double sampleRate, uint32_t maxBlockSize) override;
    void resetHardwareState() override;
    void processAudioCore(AudioBlock<float>& block) override;

private:
    PowerSummingEngine summingEngine_;
    NonLinearCore outputTransformer_;
};

} // namespace wbs
```

---

## 5. UI/UX Specification

- **Chassis Presentation:** Console master center section with dual illuminated vintage Sifam analog VU meters.
- **Dynamic Rail Sag Meter:** Center LED bar graph or retro galvanometer indicating real-time DC rail voltage drop ($\Delta V$).
- **Bus Trim Knob:** Large master stereo attenuator dial calibrated in $1\text{ dB}$ steps.

---

## 6. Verification & Test Plan

1. **Summing Bus Noise Gain:** Verify high-frequency bandwidth droop increases proportionally as channel count is changed from 8 to 32.
2. **Transient Rail Sag:** Drive a heavy $40\text{ Hz}$ kick drum sequence; verify rail sag meter dips and recovers according to the specified $150\text{ ms}$ capacitor bank time constant.
3. **Crosstalk Frequency Sweep:** Verify channel-to-channel isolation is $-95\text{ dB}$ at $100\text{ Hz}$ and rises to $-78\text{ dB}$ at $10\text{ kHz}$ (+6 dB/octave capacitive response).
