# Ward-Beck Systems XTM-32 & XTM-64 Precision Multichannel Matrix Meters - VST/AU Plugin Build Plan

**Module Names:** 
- WBS XTM-32 (32-Movement Precision Broadcast Matrix Meter Bridge)
- WBS XTM-64 (64-Movement High-Density Broadcast Matrix Meter Bridge)  
**Hardware Reference:** Ward-Beck Systems Multi-Bus Console Bridges, AMS Series Multitrack Matrices, and Custom Broadcast Master Bridges (Drawing Series `XTM-32` / `XTM-64`)  
**Target Architecture:** VST3 / AU / AAX / CLAP (C++20 / JUCE 7 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::engine::VuBallisticsFilter`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::engine::PpmBallisticsEngine`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/BallisticsCore.hpp), [`wbs::xtm_matrix::XtmMatrixState`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/XtmMatrixCore.hpp)

---

## 1. Hardware Architecture & Overview

The **XTM-32** and **XTM-64** are Ward-Beck Systems' high-density precision audio test and metering matrices. Designed for large-scale broadcast facilities, multitrack consoles, live sound trucks, and Atmos/multichannel mastering suites, they provide **32 or 64 discrete electromechanical moving-needle meters** on a reconfigurable, interactive digital canvas:

```mermaid
graph TD
    InN["Multichannel VST Stream (Up to 32/64 Inputs)"] --> MuxMatrix["Dynamic Channel Matrix & Summing Nodes"]
    MuxMatrix --> SumNode["Per-Meter Channel Sum: s[n] = ∑ x_c[n]"]
    SumNode --> TrimNode["Per-Meter Precision Trim (±24 dB)"]
    TrimNode --> Ballistics["Independent Ballistics (Simpson / Sifam / PPM)"]
    Ballistics --> Needles["32 or 64 Discrete Moving Needles"]
    
    UserInteract["Interactive UI Engine"] --> Select["Click-to-Select & Multi-Select"]
    UserInteract --> DragMove["Free-Form Click & Drag Repositioning"]
    UserInteract --> RouteAssign["Dynamic Channel Assignment & Summing Configuration"]
    UserInteract --> SnapGrid["One-Click Auto-Arrange Grid Snapping"]
```

### Core Features
1. **High-Density Discrete Analog Needles:**
   - **XTM-32:** 32 independent illuminated needle movements (default 4 rows × 8 columns).
   - **XTM-64:** 64 independent illuminated needle movements (default 8 rows × 8 columns).
2. **Interactive Selection & Drag-and-Drop Repositioning:**
   - Any meter can be clicked to select, highlighting it with an illuminated border.
   - Any meter can be grabbed and dragged freely anywhere across the panel canvas.
   - Built-in `[AUTO ARRANGE]` snaps all meters back into an optimal, perfectly spaced grid.
3. **Arbitrary Dynamic Channel Summing:**
   - Each meter can monitor a single VST input channel or a list of multiple channels.
   - When multiple channels are assigned to a meter, incoming audio signals are dynamically summed together:
     $$s_{\text{sum}}[n] = \sum_{c \in \text{assignedChannels}} x_c[n]$$
4. **Individual & Global Ballistic Selectors:**
   - Traditional Simpson ANSI C16.5 ($300\text{ ms}$, warm amber dial)
   - Modern Sifam Taut-Band ($200\text{ ms}$, critically damped white dial)
   - IEC Peak Program Meter (PPM) with logarithmic release.

---

## 2. DSP Mathematical Specification

### 2.1 Multichannel Zero-Latency Audio Stream
Audio passes through with strictly 0 samples of latency. For each active meter $m \in [0, M-1]$:
1. Audio summation of assigned channels:
   $$s_m[n] = \sum_{k=0}^{K-1} x_{c_k}[n]$$
2. Attenuator scaling:
   $$s_{m,\text{trim}}[n] = s_m[n] \times 10^{\text{trimDb}_m / 20.0}$$
3. 2nd-order ballistic filter update:
   $$y_m[n] = b_0 |s_{m,\text{trim}}[n]| + b_1 s_{m,1} + b_2 s_{m,2} - a_1 y_{m,1} - a_2 y_{m,2}$$
4. Needle angle normalization:
   $$\theta_m = \theta_{\text{start}} + \text{clamp}\left(\frac{\text{dB}_m + 20.0}{23.0}, 0.0, 1.0\right) \times (\theta_{\text{end}} - \theta_{\text{start}})$$

---

## 3. Parameter Mapping & State Architecture

| ID | Parameter Name | Range | Steps / Type | Default | Unit |
|---|---|---|---|---|---|
| `xtm_ballistics` | Global Ballistics Style | Simpson / PPM / Sifam | 3-way Enum | Simpson | Enum |
| `xtm_meter_count` | Active Meter Matrix | 32 / 64 | 2-way Enum | 32 (or 64) | Count |
| `xtm_cal_ref` | Nominal Reference Level | $-60.0$ to $+30.0$ | Continuous | $+4.0$ | dBu |
| `xtm_master_trim` | Master Matrix Trim | $-18.0$ to $+18.0$ | Continuous | $0.0$ | dB |
| `xtm_mute` | Monitor Mute | Off / On | Toggle | Off | Bool |
