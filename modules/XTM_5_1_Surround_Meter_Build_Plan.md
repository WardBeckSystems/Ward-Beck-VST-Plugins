# Ward-Beck Systems XTM 5.1 Precision Surround Test Meter - VST/AU Plugin Build Plan

**Module Name:** WBS XTM 5.1 Precision 5.1 Multichannel Test & Calibration Meter  
**Hardware Reference:** Ward-Beck Systems XTM Series & AMS/MLC Broadcast Surround Monitors (Drawing Series `XTM-51`, 2RU 19" Rackmount)  
**Target Architecture:** VST3 / AU / AAX / CLAP (C++20 / JUCE 7 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::engine::VuBallisticsFilter`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::PpmBallisticsEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::PhaseCorrelationEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp)

---

## 1. Hardware Architecture & Overview

The **XTM 5.1** is Ward-Beck Systems' reference 2RU multichannel precision test instrument engineered specifically for 5.1 surround sound broadcast facilities, film re-recording stages, and master control quality assurance. Expanding on the dual-needle XTM-4 platform, the XTM 5.1 incorporates **six discrete illuminated moving-needle analog movements** configured in an aesthetically balanced, symmetrical 19-inch 2RU chassis:

```mermaid
graph TD
    In51["5.1 Multichannel Stream (L, R, C, LFE, Ls, Rs)"] --> CalPad["Multi-Channel Calibration Pad (-60 to +30 dBu)"]
    CalPad --> HPF["18Hz Sub-Audible High-Pass Filter (L, R, C, Ls, Rs)"]
    CalPad --> LFEFilt["120Hz 4th-Order LFE Band-Limiting Filter"]
    HPF --> Ballistics["6-Channel Ballistics Engine (VU / PPM / Sifam)"]
    LFEFilt --> Ballistics
    
    Ballistics --> MeterL["Left (L) Needle"]
    Ballistics --> MeterR["Right (R) Needle"]
    Ballistics --> MeterC["Center (C) Needle"]
    Ballistics --> MeterLFE["Subwoofer (LFE) Needle"]
    Ballistics --> MeterLs["Left Surround (Ls) Needle"]
    Ballistics --> MeterRs["Right Surround (Rs) Needle"]
    
    CalPad --> PhaseMux["Phase Correlation Matrix (L/R, Ls/Rs, C/LFE)"]
    PhaseMux --> PhaseBar["9-LED Discrete Phase Correlation Bar"]
    Ballistics --> DotMatrix["8-Character VFD / Dot-Matrix Display"]
```

### Core Hardware Features
1. **Six Discrete Moving-Needle Analog Movements:**
   - **Left Bay:** Channel L (Left) and Channel R (Right) front stereo pair.
   - **Center Bay:** Single meter for Center (C) channel, stacked above a dedicated Subwoofer (LFE .1) meter with custom low-frequency calibration dial.
   - **Right Bay:** Channel Ls (Left Surround) and Channel Rs (Right Surround) rear surround pair.
2. **Selectable Electromechanical Needle Ballistics:**
   - **Traditional Simpson:** ANSI C16.5 compliant (300 ms rise time, 1.0%–1.5% overshoot, warm tungsten-amber dial).
   - **Modern Sifam:** Precision taut-band movement (200 ms settling, critically damped, high-contrast white dial).
   - **PPM Peak:** Logarithmic envelope detector (BBC Type 2 / Nordic Type 1 with peak hold).
3. **9-Segment Phase Correlation Bar:**
   - Instantaneous and integrated correlation from $-1.0$ (out of phase) to $+1.0$ (monaural in phase).
   - Switchable inspection mode: Front Pair ($L/R$), Surround Pair ($Ls/Rs$), or Center/LFE coherence.
4. **8-Character Alphanumeric VFD Readout:**
   - Displays active input format (`5.1 +4`, `A1 5.1`, `AES 5.1`), calibrated reference level, or flashing peak indicators (`PEAK C`, `PEAK LFE`, `PEAK LR`, `PEAK SURR`).
5. **Routing & Monitoring Matrix:**
   - Front 5.1 TRS mini-bay (`A0`) & Rear Multichannel DB25 / XLR (`A1`).
   - Digital AES 5.1 stream demux (`D0` / `D1`).
   - SDI Embedded 5.1 audio demux from Groups 1–4.

---

## 2. DSP Mathematical Specification

### 2.1 Multi-Ballistic 2nd-Order Movement Simulation
Each of the 6 analog movements is governed by the 2nd-order electromechanical differential equation:
$$H_{needle}(s) = \frac{\omega_0^2}{s^2 + 2\zeta \omega_0 s + \omega_0^2}$$
- **Simpson Movement:** $\omega_0 = 2\pi \cdot 2.1\text{ Hz},\ \zeta = 0.65$
- **Modern Sifam Movement:** $\omega_0 = 2\pi \cdot 3.2\text{ Hz},\ \zeta = 0.85$
- **PPM Movement:** $\tau_{\text{attack}} = 10\text{ ms},\ \text{decay} = 2.8\text{ s} / 24\text{ dB}$

### 2.2 Discrete LFE Subwoofer Channel Processing
The LFE (.1) channel receives specialized broadcast low-pass filtering:
$$H_{LFE}(s) = \frac{1}{1 + \sqrt{2}\frac{s}{\omega_c} + \left(\frac{s}{\omega_c}\right)^2}$$
with cut-off frequency $f_c = 120\text{ Hz}$, ensuring accurate representation of dedicated low-frequency effects energy.

### 2.3 Pairwise Phase Correlation
Pairwise normalized correlation between channel signals $x_a[n]$ and $x_b[n]$:
$$\rho_{ab} = \frac{\sum x_a[n] x_b[n]}{\sqrt{\sum x_a^2[n]} \sqrt{\sum x_b^2[n]}}$$
smoothed with an exponential integration coefficient $\alpha = 0.9995$.

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `xtm51_source` | Input Source | A0 (Front), A1 (DB25), D0 (AES), D1 (SDI) | 4-way Enum | A1 (DB25) | Enum |
| `xtm51_ballistics` | Needle Ballistics | Traditional Simpson / Modern Sifam / PPM | 3-way Enum | Traditional Simpson | Enum |
| `xtm51_cal_ref` | Meter Calibration Level | $-60.0$ to $+30.0$ | $2\text{ dB}$ steps | $+4.0$ | dBu |
| `xtm51_corr_mode` | Phase Bar Mode | Front L/R / Surr Ls/Rs / Center-LFE | 3-way Enum | Front L/R | Enum |
| `xtm51_test_atten`| Test Attenuator Pad | $-20.0$ to $0.0$ | Continuous | $0.0$ | dB |
| `xtm51_lfe_filter`| LFE 120Hz Filter | Off / On | Toggle | On | Bool |
| `xtm51_mute` | Master Monitor Mute | Off / On | Toggle | Off | Bool |

---

## 4. Physical Front Panel Layout (960 x 340, 2RU Rackmount)

- **Left Bay (Front Channels):**
  - Meter 1: Left Channel ($L$)
  - Meter 2: Right Channel ($R$)
  - Underline silkscreen: `FRONT CHANNELS (L / R)`
- **Center Bay (Center, LFE & Central Supervisor):**
  - Top: 9-LED Phase Correlation Bar ($0^\circ$ to $180^\circ$)
  - Meter 3: Center Channel ($C$)
  - VFD Dot-Matrix Readout: `[5.1   +4]`
  - Meter 4: LFE Channel ($Sub$)
  - 4 Pushbuttons: `MODE`, `SOURCE`, `DOWN`, `UP`
  - 4 Front Test Jacks: `C/LFE`, `AES`, `AUX`, `HDST`
- **Right Bay (Surround Channels):**
  - Meter 5: Left Surround ($Ls$)
  - Meter 6: Right Surround ($Rs$)
  - Underline silkscreen: `SURROUND CHANNELS (LS / RS)`
