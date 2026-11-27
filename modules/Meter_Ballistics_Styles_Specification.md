# Ward-Beck Systems Meter Ballistics & Visual Styles Specification

**Scope:** Mathematical Ballistics, Electromechanical Damping Equations & Visual Layouts for All WBS Metering Modules  
**Hardware Reference:** Ward-Beck Systems Console Meter Bridges, M466/M467 Edgewise Meters, XTM4, MP4, and POD22  
**Target:** VST3 / AU / AAX / CLAP Shared Metering Engine  

---

## 1. Overview of the 3 Primary Analog Meter Movement Styles

Ward-Beck consoles and test instruments across four decades employed three distinct physical meter movements, each designed for specific acoustic tasks and regional broadcast standards:

```mermaid
graph TD
    Audio["Audio Signal"] --> Rect["Full-Wave Rectifier / Peak Detector"]
    Rect --> Style{"Selected Meter Movement"}
    
    Style -->|Traditional Simpson| Simp["2nd-Order Mass-Spring-Damper (ANSI C16.5)<br>ω₀ = 2π·2.1 Hz, ζ = 0.65, 300ms, 1.2% overshoot"]
    Style -->|Modern Sifam| Sif["Taut-Band Movement (Director/Clarity)<br>ω₀ = 2π·3.2 Hz, ζ = 0.85, 200ms, 0.2% overshoot"]
    Style -->|PPM Peak| Ppm["Logarithmic Peak Program Meter<br>Attack: 5-10ms, Decay: 1.5-3.0s / 24dB"]
    
    Simp --> Dial1["Warm Amber Parchment Dial Face"]
    Sif --> Dial2["High-Contrast Translucent White Dial Face"]
    Ppm --> Dial3["European Broadcast Scale (BBC 1-7 / Nordic -12 to +12)"]
```

---

## 2. Electromechanical Ballistics Modeling

### 2.1 Traditional Simpson Moving-Coil Meter (ANSI C16.5 / IEC 60268-17)
The classic American broadcast VU meter uses a moving-coil movement suspended in a permanent magnet field with physical hairspring restoring torque.
- **Natural Angular Frequency:** $\omega_0 = 2\pi \cdot 2.1\text{ rad/s}$ ($f_0 \approx 2.1\text{ Hz}$).
- **Damping Ratio:** $\zeta \approx 0.65$ (slightly underdamped).
- **Step Response:** When driven by a $1\text{ kHz}$ sinusoidal step signal corresponding to $0\text{ VU}$ ($+4\text{ dBu}$), the pointer reaches $99\%$ deflection in exactly $300\text{ ms}$, with an overshoot between $1.0\%$ and $1.5\%$ before settling.
- **Continuous Equation:**
  $$\frac{d^2 \theta(t)}{dt^2} + 2\zeta \omega_0 \frac{d\theta(t)}{dt} + \omega_0^2 \theta(t) = \omega_0^2 |x(t)|$$
- **Digital Filter Discretization:**
  Implemented as a stable 2-pole IIR filter via Bilinear Transform in [`wbs::engine::VuBallisticsFilter`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp).

### 2.2 Modern Sifam Taut-Band Meter (Director & Clarity Series)
Introduced in later Ward-Beck broadcast consoles (e.g., ST and R14 series), Sifam meters replace pivot-and-jewel movements with taut-band ribbon suspensions:
- **Natural Frequency:** $\omega_0 = 2\pi \cdot 3.2\text{ rad/s}$ ($f_0 \approx 3.2\text{ Hz}$).
- **Damping Ratio:** $\zeta \approx 0.85$ (critically damped).
- **Step Response:** Settles in $200\text{ ms}$ with virtually imperceptible overshoot ($<0.2\%$), providing higher tracking speed for fast broadcast speech transients.
- **Visual Appearance:** Clean bright white dial, razor-sharp black needle with orange tip, modern Helvetica scale numbering.

### 2.3 Peak Program Meter (PPM DIN 45406 & BBC 3205-E)
Unlike average-reading VU meters, the PPM measures peak audio levels:
- **Attack Time:**
  - *Type 1 (Nordic / DIN 45406):* $5\text{ ms}$ integration time ($\tau_{att} \approx 5\text{ ms}$).
  - *Type 2 (BBC / EBU 3205-E):* $10\text{ ms}$ integration time ($\tau_{att} \approx 10\text{ ms}$).
- **Decay Time:**
  - *Type 1 (Nordic):* $1.5\text{ s}$ per $24\text{ dB}$ decay ($16\text{ dB/s}$).
  - *Type 2 (BBC):* $3.0\text{ s}$ per $24\text{ dB}$ decay ($8\text{ dB/s}$).
- **Scale:**
  - *BBC:* Linear marks from 1 to 7 ($4\text{ dB}$ per division, $4 = 0\text{ dBu}, 6 = +8\text{ dBu}$).
  - *Nordic:* $-12\text{ dB}$ to $+12\text{ dB}$ relative to reference zero.

---

## 3. The 2 Vertical Edgewise VU Meters (Compressors & Noise Gates)

In Ward-Beck channel strips and modular racks (M406, M466, M466M, M467), physical width constraints ($1.6\text{ inches}$) prevented the use of horizontal meters. Ward-Beck installed **lit vertical edgewise meters standing upright**:

```mermaid
graph TD
    subgraph Vertical_Meter_1["Vertical Meter 1: Compressor Gain Reduction (M466 / M406)"]
        Top1["Top of Scale: 0 VU / 0 dB Gain Reduction"]
        Needle1["Needle Rests at Top (1.0) with No Compression"]
        Drop1["Needle Falls Downward: -3dB, -6dB, -10dB, -20dB, -∞"]
    end
    
    subgraph Vertical_Meter_2["Vertical Meter 2: Noise Gate Attenuation (M467)"]
        Top2["Top of Scale: 0 dB Gate Open (Unity Gain)"]
        Needle2["Needle at Top during Active Voice Signal"]
        Drop2["Needle Falls Downward: -10dB, -20dB, -30dB, -50dB Gate Closed"]
    end
```

### 3.1 Vertical Meter 1: Compressor Gain Reduction (GR)
- **Scale (Top to Bottom):** $+3\text{ VU}, 0\text{ VU}, -3, -5, -7, -10, -15, -20, -\infty$.
- **Bias Principle:** With no audio compression, the meter movement is electrically biased to rest at **$0\text{ VU}$ at the top**.
- **Action:** As the gain cell attenuates the audio, the needle **falls downwards** proportional to gain reduction.
- **Limiter LED Indicators:** Limiting action does not deflect the meter; instead, independent front-panel LEDs light up ($+6\text{ dB}$ Green Limiting LED, $+12\text{ dB}$ Yellow Overload LED).

### 3.2 Vertical Meter 2: Noise Gate Attenuation
- **Scale (Top to Bottom):** $0\text{ dB}, -10\text{ dB}, -20\text{ dB}, -30\text{ dB}, -40\text{ dB}, -50\text{ dB}$.
- **Action:**
  - When speech/signal exceeds the gate threshold, the gate is fully open ($0\text{ dB}$, needle at the very top).
  - When signal drops below threshold, the needle drops smoothly down to the selected attenuation depth (up to $-50\text{ dB}$) at the configured release speed ($0.1\text{ s}$ to $5.0\text{ s}$).

### 3.3 Core C++ Class
Both vertical meters are implemented directly via [`wbs::engine::VerticalEdgewiseMeterCore`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), providing accurate downward ballistic deflection and zero-friction spring simulation.
