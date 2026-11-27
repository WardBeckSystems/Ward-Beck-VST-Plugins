# Ward-Beck Systems: EQ, Compressor & Limiter — Engineering Audit & DSP Specification

**Ward-Beck Systems Preservation Society (WBSps.ca) — Engineering Division**  
**Target Hardware:** Ward-Beck M462 / M472 (EQ), M404 (Filters), M406 (PWM Compressor), M480 / M605 (Limiters)  
**Target Formats:** VST3, AU, AAX, CLAP, and WebAssembly (AudioWorklet)  
**Date:** November 2026  

---

## 1. Executive Summary & Circuit Heritage

In 1968, Ward-Beck Systems co-founder Rodger Beck authored his landmark engineering paper, *"A Unique Compressor Limiter"*, establishing Ward-Beck's technical philosophy: **uncompromising broadcast fidelity, ultra-linear dynamic control, and massive headroom**. 

Rather than adopting standard, high-distortion diode bridges or non-linear junction FETs for gain reduction, Ward-Beck engineered a proprietary **Pulse-Width Modulation (PWM) "chopper" gain control system** for the **M406**, delivering flat response down to sub-audible frequencies and unprecedented linearity at 2:1 and 3:1 broadcast compression ratios. Paired with the **M462 four-band state-variable parametric equalizer** and **M404 18 dB/octave active filters**, this signal chain represents the definitive vintage "Canadian Broadcast Sound."

This audit provides component-level circuit analyses, mathematical DSP models, oversampling architectures, and development milestones to accurately emulate these processors in digital plugin and web formats.

```mermaid
graph LR
    subgraph "Vintage Ward-Beck Broadcast Channel Strip"
    IN["Audio Input (XLR Bal.)"] --> M404["M404 Hi-Lo Filter (18 dB/oct)"]
    M404 --> M462["M462 4-Band Parametric EQ (State-Variable)"]
    M462 --> M406C["M406 PWM Chopper Compressor (2:1 - 20:1)"]
    M406C --> M605L["M480/M605 Peak Limiter (Brickwall / Ceiling)"]
    M605L --> OUT["Output Transformer Saturation (Jensen/WBS Custom)"]
    end
```

---

## 2. Component-Level Circuit Analysis: The Filter & Equalizer Lineage

In Ward-Beck Systems engineering classification, both equalizers and cutoff filters were unified under the **FILTERS** module series (from early stepped inductor units to continuous state-variable designs).

```mermaid
graph TD
    subgraph "1968: The Stepped Switched Era ('Clicking Knobs')"
    M402["M402 / M402A / M402B (Stepped Effects Equalizer)"]
    M404["M404 / M404A (18 dB/oct Hi-Lo Active Filter)"]
    end

    subgraph "1974: The State-Variable Parametric Era ('Continuous Knobs')"
    M462A["M462A (3-Band Semi-Parametric: Sweepable Mid Q, Shelving LF/HF)"]
    M462B["M462B (4-Band Fully Parametric: Dual Sweepable Mids, Shelf/Bell LF/HF)"]
    M464["M464 (Dedicated Continuous Sweep HP/LP Filter)"]
    end

    M402 -.->|Replaced by 4-126 Board| M462A
    M402 -.->|Expanded to 4 Bands| M462B
    M404 -.->|Evolved into| M464
```

### 2.1 The Equalizers & Filters

#### A. M402 / M402A / M402B Effects Equalizer (1968–1971)
* **Design Philosophy:** Active-lossless stepped equalizer where **every control is a precision multi-pole rotary switch** (click detents).
* **Controls & Frequency Points:**
  - **Presence Section:** 5 switched frequencies (700 Hz, 1 kHz, 1.5 kHz, 3 kHz, 5 kHz) with stepped boost/cut.
  - **High & Low Shelving:** Stepped ±12 dB boost/cut.
  - **60 Hz Notch Filter:** Deep hum rejection filter for broadcast line isolation.
  - **Transient-Free 'Punch-In' Switch:** Allows the audio operator to dial in the equalization curve while switched OUT, then cleanly punch the module IN at the precise cue without pops or clicks.

#### B. M404 / M404A Hi-Lo Pass Filter (1968)
* **Topology:** 18 dB/octave (3-pole) active filter designed as the companion module to the M402.
* **Architecture:**
  - Cascaded 1st-order passive R-C network (-6 dB/octave).
  - Buffered by a dual-FET high-impedance isolation amplifier with positive feedback adding an extra -12 dB/octave (18 dB/oct Butterworth/Bessel roll-off).
  - Switched frequencies: Low cut (70 Hz to 5 kHz) and High cut (500 Hz to 12 kHz).
  - Simultaneous Hi + Lo engagement creates the authentic broadcast 'telephone bandpass' cue effect.

#### C. M462A Three-Band State-Variable Equalizer (1974)
* **Form Factor:** Console channel equalizer for standard broadcast desks (drawing `462-04-006`).
* **Topology:** Dual-integrator state-variable active filter (KHN core, 4-126 board).
* **Bands & Controls:**
  - **High Frequency (HF):** Continuous sweep from 1.6 kHz to 25 kHz, Shelving Boost/Cut ±15 dB.
  - **Mid Frequency (MF):** Continuous sweep from 400 Hz to 6.4 kHz, **variable Q-factor adjustment**, Peaking Boost/Cut ±15 dB.
  - **Low Frequency (LF):** Continuous sweep from 25 Hz to 400 Hz, Shelving Boost/Cut ±15 dB.
  - Equalizer insert push-switch with status LED and true hard-bypass.

#### D. M462B Four-Band Comprehensive Parametric Equalizer (1974)
* **Form Factor:** Flagship mastering and production console channel equalizer (drawing `462-02-003`).
* **Bands & Controls:**
  - Four fully overlapping parametric bands spanning 20 Hz to 20 kHz (mids cover 100 Hz to 12.8 kHz).
  - **Every band features continuous Frequency sweep, continuous variable Q (0.5 to 3.0), and ±15 dB Boost/Cut**.
  - Pushbutton **Peaking (Bell) vs. Shelving** selectors on both the LF and HF bands.
  - Exceeded graphic equalizer capabilities while preserving transparent phase relationships.

#### E. M464 High-Pass / Low-Pass Filter (1976)
* Dedicated continuous-sweep active filter unit replacing the switched M404 in 1970s consoles (such as CFTO job 76045). Continuously tunable high-pass and low-pass cutoff points.

#### F. M472 / M472A Channel Equalizer (1977)
* Integrated channel strip EQ for the M470 console series; optimized for rapid broadcast tracking with switchable high/low frequencies and presence peaking.

#### G. M522 / M522A / M522B / M522C Broadcast Equalizers (1980s ST-Series)
* **Form Factor & Console Integration:** Designed for the flagship **Ward-Beck 'ST' Stereo Television Consoles (ST2442, ST3642)**, plugging directly above the M520 and M521 input modules.
* **Massive Power Headroom:** Powered by high-voltage **$\pm25\text{V}$ power rails**, providing exceptional transient headroom (+28 dBu clipping ceiling) for dynamic live television broadcasts.
* **Evolution Across the 522 Variants:**
  - **M522 (Mono) / M522A (Stereo Tracking):** 3-band architecture. Features continuous LF shelf (30–500 Hz), continuous HF shelf (3.75–15 kHz), and a continuous sweep Mid band (400 Hz–6.4 kHz) with a dedicated **High-Q / Low-Q switch** (switched dual-bandwidth bell curve).
  - **M522B / M522C (Expanded 4-Band):** Expands the architecture to **four distinct frequency bands**:
    - **LF:** 30 Hz to 200 Hz continuous sweep shelving ($\pm15\text{ dB}$).
    - **Mid-1 (Low-Mid):** 100 Hz to 1.6 kHz sweep with independent **High/Low Q switch**.
    - **Mid-2 (High-Mid):** 800 Hz to 12.8 kHz sweep with independent **High/Low Q switch**.
    - **HF:** 3.5 kHz to 15 kHz continuous sweep shelving ($\pm15\text{ dB}$).
  - Ganged precision dual potentiometers ensure pristine stereo channel-to-channel phase and amplitude tracking for stereo television broadcasting.

---

### 2.2 The M406 Pulse-Width Modulation (PWM) Compressor (1968)

#### Circuit Operation (Rodger Beck Design)
Most analog compressors of the late 1960s (vari-mu tubes, opto cells, FETs) suffered from non-linear transfer curves in the initial compression region, making transparent low-ratio compression (2:1, 3:1) nearly impossible without audible coloration or "pinching."

Ward-Beck solved this with a **PWM Chopper System**:
1. **Control Voltage Generation:** Audio signal is rectified and integrated to form a smooth DC control voltage reflecting input dynamics.
2. **High-Frequency Triangle/Ramp Generator:** An internal oscillator generates a high-frequency linear ramp waveform (well above the audible band, typically 200 kHz+).
3. **High-Speed Differential Comparator:** The DC control voltage is compared to the ramp, generating a variable duty-cycle square wave pulse (operating range: 3% to 97%, giving a linear **30 dB compression range**).
4. **Chopper Shunt Attenuator:** The pulse stream drives a high-speed electronic switch (bipolar/FET gate) that shunts the audio signal to ground during each pulse. The percentage of time the switch is open determines the exact signal attenuation.
5. **Active Low-Pass Reconstruction:** The chopped composite signal passes through a multi-pole active low-pass filter, completely stripping out the high-frequency switching frequency, leaving the audio attenuated with negligible harmonic distortion.

---

### 2.3 The M480 / M605 Broadcast Peak Limiter

* **Purpose:** Absolute transmitter protection and broadcast overshoot prevention.
* **Response Characteristics:**
  - Fast attack (< 50 microseconds) with lookahead / peak-charge storage.
  - Program-dependent automatic release: Dual time-constant network (fast release for isolated transients, slow release for sustained loud program material to eliminate "pumping").
  - Fixed ultra-high ratio ($\infty:1$ brickwall) with soft-knee transition into limiting.

---

## 3. Mathematical Modeling & DSP Architecture

```mermaid
flowchart TD
    subgraph "DSP Signal Processing Pipeline"
    IN["In (44.1 / 48 / 96 kHz)"] --> OS["Oversampling (4x / 8x Polyphase FIR)"]
    
    subgraph "Equalizer Block"
    OS --> HP_LP["M404 18dB/oct State-Preserving Filters"]
    HP_LP --> SVF["M462 4-Band State Variable Biquads (WDF / SVF)"]
    end
    
    subgraph "Dynamics Block"
    SVF --> DET["Sidechain Detector (RMS + Peak Ballistics)"]
    DET --> RAMP["PWM Duty Cycle Comparator & Modulator"]
    RAMP --> CHOP["Gain Attenuation (Chopper Model)"]
    CHOP --> REC_LP["Reconstruction Anti-Aliasing Filter"]
    REC_LP --> LIM["M480/M605 Peak Limiter (Lookahead + Soft Knee)"]
    end

    subgraph "Saturation & Output Block"
    LIM --> IRON["Transformer & Discrete Op-Amp Non-Linear Saturation"]
    end

    IRON --> DS["Downsampler & Phase Compensator"]
    DS --> OUT["Output Stage (True Peak & VU Metering)"]
    end
```

### 3.1 Equalizer Modeling: Digital State-Variable Filter (SVF)
The M462 KHN topology is modeled using the trapezoidal-integrated, zero-delay feedback (ZDF) State Variable Filter:

$$\begin{aligned}
s_1[n] &= s_1[n-1] + 2 g \cdot (v_{in}[n] - v_{lp}[n] - R \cdot v_{bp}[n]) \\
s_2[n] &= s_2[n-1] + 2 g \cdot v_{bp}[n]
\end{aligned}$$

Where:
* $g = \tan(\pi f_c / f_s)$ (pre-warped cutoff coefficient).
* $R = 1/Q$ (damping factor).
* $v_{hp}, v_{bp}, v_{lp}, v_{br}$ are instantaneous high-pass, band-pass, low-pass, and band-reject outputs.

### 3.2 Compressor Modeling: Continuous vs. Emulated PWM
Two selectable DSP modes:
1. **Pristine Broadcast Mode (Continuous VCA Equivalence):** Solves the exact attenuation curve calculated by the comparator transfer function without high-frequency chopping, providing zero aliasing at minimum CPU overhead.
2. **Authentic PWM Chopper Mode (Hardware Exact):**
   - Runs inside the **8x oversampled domain** (e.g. 384 kHz).
   - Generates the virtual 100 kHz comparator ramp, switches the shunt gate, and passes through the active low-pass reconstruction filter.
   - Captures subtle sidebands, micro-phase shifts, and transient punch unique to the original M406.

### 3.3 Transformer & Op-Amp Distortion Modeling
To capture the Jensen / Ward-Beck custom iron transformers (80-series) and discrete transistor stages (2N3904/2N3906 buffers):
$$V_{out} = \tanh\left(\alpha \cdot V_{in} + \beta \cdot V_{in}^2\right) \cdot \frac{1}{\sqrt{1 + \gamma \cdot V_{in}^2}}$$
* $\alpha$: Drive / input gain factor.
* $\beta$: Asymmetric even-order harmonic coloration (2nd harmonic warmth from single-ended discrete transistor stages).
* $\gamma$: Odd-order magnetic core saturation (3rd & 5th harmonics; frequency-dependent, increasing below 150 Hz to emulate iron hysteresis).

### 3.4 Ward-Beck 4-141 Power Summing & Rail Sag Dynamics Model
Directly derived from Ward-Beck engineering schematic **B 4-141-02-001 (Summing Amplifier, Nov 1974)**:
Vintage analog console summing is fundamentally non-linear. The plugin models four physical phenomena of Ward-Beck console power summing:

1. **Virtual-Earth Summing Non-Linearity:**
   In the 4-141 summing amplifier, channel currents sum at the inverting virtual-earth junction. Under heavy multi-track transient load, the finite open-loop gain of the LM201 and discrete buffer generates subtle high-frequency softening and bus compression rather than harsh digital clipping:
   $$I_{\text{sum}}(t) = \sum_{k=1}^{N} \frac{V_k(t)}{R_{\text{bus}, k}} \implies V_{\text{bus}}(t) = -R_f \cdot I_{\text{sum}}(t) \cdot \left[1 - \epsilon \cdot \left(\frac{I_{\text{sum}}(t)}{I_{\text{max}}}\right)^2\right]$$

2. **Power Supply Rail Sag Modulation ("Power Summing Glue"):**
   When 8, 16, 24, or 32 channels hit the mix bus simultaneously, instantaneous current draw on the console's central DC rails (±15V / ±22V fed by WBS 80-series power transformers) causes dynamic power rail sag:
   $$V_{\text{rail}}(t) = V_{\text{nominal}} - R_{\text{internal}} \cdot \left[\int_{-\infty}^t |I_{\text{sum}}(\tau)| e^{-(t-\tau)/\tau_{\text{psu}}} d\tau\right]$$
   This dynamic rail sag gently pulls down the headroom ceiling during loud passages, creating the classic "analog glue" where the rhythm section naturally bonds with vocals and instruments.

3. **Inter-Channel Motherboard Crosstalk & Stereo Blooming:**
   Adjacent bus traces along the console motherboard exhibit mutual capacitance ($C_m \approx 15\text{–}30\text{ pF}$) and mutual inductance, leaking subtle high-frequency out-of-phase energy and low-frequency in-phase energy across channels. This psychoacoustically deepens the stereo soundstage and broadens mix width.

4. **Virtual Console Channel Count Scaling (8, 16, 24, 32 Channels):**
   Allows the user to select the virtual console frame size. Summing across higher channel counts elevates the composite analog noise floor slightly, increases bus capacitance, and deepens power rail interaction.

---

## 4. Software Implementation & GUI Specifications

### 4.1 GUI Layout & Controls
* **Front Panel Form Factor:** Faithful reproduction of the 1970s Ward-Beck cream/gray powder-coated aluminum chassis with brushed metal knobs, colored fluted caps (red, blue, gray), and dual retro-illuminated Sifam VU meters.
* **Control Sections:**
  1. **Input Section:** +48V toggle, -20 dB pad, Input Drive with transformer saturation LED.
  2. **Filter Section (M404):** Hi-Pass (OFF, 40, 80, 160, 320 Hz), Lo-Pass (OFF, 5, 8, 12, 16 kHz), In/Out button.
  3. **EQ Section (M462):** 4 Bands (LF, LMF, HMF, HF) each with Freq sweep, Q sweep, and ±15 dB boost/cut; Shelf/Bell switches for LF and HF.
  4. **Compressor Section (M406):** Threshold (-30 dB to +10 dB), Ratio (2:1, 3:1, 5:1, 10:1, 20:1), Attack (0.5 ms to 50 ms), Release (0.1 s to 2.0 s + Auto), PWM Emulation toggle.
  5. **Limiter Section (M480/M605):** Ceiling (-0.1 to -12 dBFS), Fast/Normal release, Stereo link.
  6. **Power Summing & Console Bus Section (WBS 4-141):**
     - Console Size selector: 8, 16, 24, 32 channels.
     - Power Rail Sag intensity (0% to 100%): Dynamic bus compression & headroom modulation.
     - Transformer Iron Distortion drive (0% to 100%): Low-end magnetic hysteresis & 2nd/3rd harmonics.
     - Bus Crosstalk / Stereo Blooming width (OFF, -60 dB, -45 dB, -30 dB).
  7. **Metering & Routing:** Sidechain listen, Pre/Post EQ routing switch, VU/PPM meter ballistics toggle (BBC PPM vs. Standard VU).

### 4.2 Technology Stack
* **Framework:** **C++20 with JUCE 7/8** (Desktop: VST3, AU, AAX) + **Emscripten / Wasm** (Web AudioWorklet build for WBSps.ca website).
* **DSP Library:** Custom ZDF (Zero-Delay Feedback) filters with SIMD (SSE2, AVX2, NEON) optimization.
* **Oversampling:** Polyphase half-band FIR filters (minimum phase mode for low-latency live tracking; linear phase mode for mastering).

---

## 5. Implementation Roadmap & Milestones

```mermaid
gantt
    title Ward-Beck EQ / Compressor / Limiter Development
    dateFormat  YYYY-MM-DD
    section Phase 1: Archive & Schematics
    Collate M404, M462, M406 Schematics & Scans      :2026-11-15, 14d
    Circuit Simulation in LTspice (PWM Chopper)      :2026-11-25, 20d
    section Phase 2: DSP Engine
    Implement M404 / M462 ZDF State Variable EQ     :2026-12-10, 21d
    Implement M406 PWM Comparator & Dynamics Core   :2026-12-25, 25d
    Oversampling & Transformer Saturation Module     :2027-01-15, 18d
    section Phase 3: GUI & Plugin Wrapper
    Vector GUI Assets (Knobs, VU Meters, Faceplate)  :2027-01-20, 25d
    JUCE Plugin Shell (VST3 / AU / AAX / Standalone) :2027-02-05, 25d
    WebAssembly AudioWorklet Build for Web           :2027-02-20, 20d
    section Phase 4: Validation & Release
    Hardware A/B Audio Benchmarking                  :2027-03-05, 15d
    Beta Testing in Pro Tools, Logic, Reaper         :2027-03-20, 20d
    v1.0 Release & WBSps Archive Interactive Launch :2027-04-10, 7d
```

---

## 6. Verification & Quality Assurance Plan

1. **Phase & Frequency Response Verification:**
   - Overlay plugin FFT transfer function with original 1974 Ward-Beck calibration plots from `site/Consoles/1970-1979/790236 - Maryland L3242A/04-04-126 - SIGNAL GAIN FREQUENCY RESPONSE TOTAL HARMONIC DISTORTION NOISE.jpg`.
2. **Dynamic Ballistics Testing:**
   - Measure compression envelope against synthetic burst tones (10 ms burst, 100 ms silent) to ensure release recovery matches Rodger Beck's specified curves.
3. **THD+N & Aliasing Ceiling:**
   - Run 1 kHz tone at +18 dBu equivalent into full 20 dB compression; verify all ultrasonic chopper alias images stay below -96 dBFS with oversampling enabled.
