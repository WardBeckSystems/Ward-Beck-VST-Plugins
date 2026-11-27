# Track 1 Detailed Plan: Ward-Beck Audio Plugins & DSP Suite

**Initiative:** Track 1 — Vintage Broadcast Channel Strip & Modular Dynamics  
**Formats:** VST3, AU, AAX, CLAP, and Standalone (macOS Apple Silicon/Intel, Windows x64, Linux)  
**Parent Document:** [2030.env/gantt/README.md](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/gantt/README.md)  

---

## 1. Product Matrix ("All of the Above" Packaging)

To satisfy both vintage console purists and modern mixing workflows, Track 1 delivers four distinct plugin targets built from a shared DSP core:

1. **WBS Master Channel Strip**:
   - Single cohesive UI featuring:
     - M404 Hi/Lo 18 dB/oct filter
     - M462 4-Band State-Variable Parametric EQ
     - M406 PWM Chopper Compressor
     - M480 Broadcast Peak Limiter
     - **WBS 4-141 Power Summing Bus & Distortion Stage** (Transformer hysteresis, discrete transistor saturation, power rail sag glue, and bus crosstalk)
2. **WBS Equalizer Suite (Modular & Switchable Topologies)**:
   - Dedicated equalizer offering three selectable historical Ward-Beck filter engines:
     - **M462B Mode**: 1974 4-band comprehensive parametric with continuous sweep frequency, continuous variable Q (0.5 to 3.0), and pushbutton peak/shelf on LF & HF.
     - **M462A Mode**: 1974 3-band broadcast workhorse with continuous shelving LF/HF and sweepable mid with variable Q.
     - **M522B Mode**: 1984 ST-Series Stereo Television console EQ with $\pm25\text{V}$ rails and switched High/Low Q on dual overlapping mids.
     - **M402 Mode**: 1968 stepped inductor "effects equalizer" with rotary detents, 5-point presence, 60 Hz line notch, and cue punch-in.
3. **WBS M406 PWM Chopper Compressor (Modular)**:
   - Dedicated compressor featuring Rodger Beck's pulse-width modulation design with variable duty-cycle switching, sidechain filter, and ratio selection (2:1 to 20:1).
4. **WBS M480 / M605 Broadcast Limiter (Modular)**:
   - Ultra-fast brickwall broadcast peak limiter with dual-time-constant automatic recovery and lookahead protection.
5. **WBS 4-141 Console Bus & Power Summing (Modular)**:
   - Dedicated mix bus / summing plugin modeling the 4-141 virtual-earth summing amplifier, dynamic DC rail sag, console channel scaling (8–32 channels), and mutual inductive/capacitive bus crosstalk.
6. **WBS M7880 Broadcast Intercom Station & IFB Ducker (Modular)**:
   - Dedicated broadcast talkback and intercom panel plugin modeling the iconic Ward-Beck 7800-series stations (M7880, M7880D, M7840).
   - 10-key matrix routing panel with 4-character red LED displays, dual green/red status tallies, momentary/latching PTT, and authentic mechanical switch clicks.
   - Comprehensive speech DSP: 300 Hz - 3.4 kHz comms bandpass filter, 2.2 kHz speech intelligibility peak, noise gate expander, leveling compressor/limiter, and 980 Hz station speaker cabinet resonance.
   - Automatic IFB (Interruptible Foldback) program ducking with smooth 5ms attack, 100ms hold, and variable 50–2000ms release ballistics.
   - 1.0 kHz / 2.0 kHz dual-tone broadcast alert call chime generator and multi-instance shared memory telemetry.

---

## 2. Dual DSP Engine Specification

Every plugin includes a master engine selector:

* **Mode A: Eco / Pristine Broadcast Mode**:
  - Continuous mathematical VCA transfer function.
  - Zero latency, minimal CPU overhead (~0.2% per instance on modern processors).
  - Ideal for large session track counts (64+ tracks).
* **Mode B: Authentic Hardware PWM Chopper Mode**:
  - Polyphase 8x oversampled processing domain (384 kHz).
  - High-frequency 100 kHz linear ramp generator, high-speed comparator, and physical shunt gate switching emulation.
  - Active low-pass reconstruction filter replicating the exact transient response and micro-harmonic sidebands of the original M406 hardware.
  - Non-linear transformer hysteresis and discrete op-amp distortion.

---

## 3. Work Breakdown Structure (WBS) & Tasks

```mermaid
gantt
    title Track 1: DSP & Plugin Development Tasks
    dateFormat  YYYY-MM-DD

    section Work Package 1: Circuit Audit
    Extract M404, M462, M406 schematics from site/DOCUMENTS :wp1_1, 2026-11-15, 14d
    Build LTspice models for M404 filter and M462 KHN core   :wp1_2, after wp1_1, 14d
    Model M406 comparator and chopper shunt gate in SPICE    :wp1_3, after wp1_2, 14d

    section Work Package 2: DSP Core
    Implement Zero-Delay Feedback (ZDF) SVF biquads in C++20:wp2_1, 2026-12-15, 20d
    Implement Eco VCA compression curve engine             :wp2_2, after wp2_1, 15d
    Implement 8x oversampled PWM Chopper emulator           :wp2_3, after wp2_2, 25d
    Build transformer magnetic saturation curve             :wp2_4, after wp2_3, 15d

    section Work Package 3: UI & Packaging
    Design vector UI assets (vintage Ward-Beck faceplate)   :wp3_1, 2027-01-15, 25d
    Implement JUCE parameter tree, state management, undo   :wp3_2, after wp3_1, 20d
    Wrap individual modular plugins (M462, M406, M480)      :wp3_3, after wp3_2, 15d
    Wrap unified master channel strip plugin                :wp3_4, after wp3_3, 15d

    section Work Package 4: QA & Release
    Benchmark against original WBS calibration logs          :wp4_1, 2027-03-01, 15d
    DAW compatibility testing (Pro Tools, Logic, Reaper)    :wp4_2, after wp4_1, 20d
    Installer packaging and v1.0 release                    :wp4_3, after wp4_2, 10d
```

---

## 4. Key Deliverables & Acceptance Criteria

1. **DSP Accuracy**: Frequency and phase curves must match original Ward-Beck engineering documentation within ±0.2 dB across 20 Hz – 20 kHz.
2. **Aliasing Rejection**: In Authentic PWM mode, intermodulation distortion and chopper aliasing artifacts must remain below -96 dBFS across the audible spectrum.
3. **Format Compliance**: 100% pass rate on `pluginval` at strictness level 10 for VST3 and AU formats.
