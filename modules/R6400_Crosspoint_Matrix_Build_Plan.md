# Ward-Beck Systems R6400 Crosspoint Matrix Router - VST/CLAP Plugin Build Plan

**Module Name:** WBS R6400 Broadcast Crosspoint Matrix Switcher & Virtual Panel Aggregator  
**Hardware Reference:** Ward-Beck Systems R-Series Routing Switchers (R6000, R6400, R7000, MicroCOM Matrix Core) & Remote Control Panels (X-Y, Multi-Bus, P-Series Turrets)  
**Target Architecture:** VST3 / AU / AAX / CLAP / Standalone (C++20 / Native Frame Engine)  
**Shared Engine Dependency:** [`wbs::engine::SharedPluginFrame`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/SharedPluginFrame.hpp), [`wbs::telemetry::PluginTelemetryBroker`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/PluginTelemetryShm.hpp), [`wbs::web::EmbeddedWebServer`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/EmbeddedWebServer.hpp)

---

## 1. Hardware Heritage & System Context

During the golden era of North American television and radio broadcast networks (CBC, ABC, CBS, NBC, CTV), **Ward-Beck Systems** engineered the backbone audio routing switchers that interconnected entire broadcast facilities. The **WBS R6000 and R6400 Series Audio Routing Switchers** were celebrated for ultra-low crosstalk (> 95 dB isolation), broadcast-grade CMRR, zero harmonic degradation, and rock-solid reliability in 24/7 master control rooms, central apparatus rooms (CAR), and mobile OB production trucks.

The routing system consisted of two essential halves:
1. **The Central Matrix Core Chassis (R6400)**: Modular rack frames housing balanced electronic audio crosspoint cards (using precision solid-state CMOS analog switches and balanced differential receivers/transmitters).
2. **Distributed Field Control Panels**: Remote push-button control panels deployed across the broadcast plant, linked back to the central matrix via serial communication buses (RS-422 / current loop) and modern TCP/IP networks:
   - **X-Y Panels (XY-64, XY-32)**: Full matrix access allowing any source to be routed to any destination with rotary encoders and illuminated alphanumeric displays.
   - **Multi-Bus Panels (MB-16, MB-32)**: Dedicated push-button per source/destination for instantaneous single-key punch routing.
   - **Virtual Field Panels (Web / Network Clients)**: Modern touchscreens and tablet panels deployed in production control rooms, edit suites, announcer turrets, and remote mobile vans.

The **WBS R6400 Crosspoint Matrix Router** plugin serves as the unified digital core and aggregator: it hosts the multi-channel crossbar DSP engine, aggregates incoming commands from all virtual field panels across the network, maintains authoritative lock/protect tallies and salvos, and synchronizes real-time status back to all connected endpoints.

---

## 2. Configurable Matrix Densities

The R6400 plugin features a selectable **Matrix Density** architecture, allowing audio engineers and broadcast operators to adapt the frame size to their workflow requirements:

| Density Mode | Input Count ($M$) | Output Count ($N$) | Total Crosspoints ($M \times N$) | Typical Application |
|---|---|---|---|---|
| **8 × 8** | 8 Balanced Inputs | 8 Balanced Outputs | 64 Crosspoints | Compact News Booth, Announcer Turret, Podcast Desk |
| **16 × 16** | 16 Balanced Inputs | 16 Balanced Outputs | 256 Crosspoints | Production Control Room (PCR), Edit Suite Sub-Router |
| **32 × 32** | 32 Balanced Inputs | 32 Balanced Outputs | 1,024 Crosspoints | Mobile Production OB Van, Television Studio Floor |
| **64 × 64** | 64 Balanced Inputs | 64 Balanced Outputs | 4,096 Crosspoints | Facility Master Control, Network Distribution Hub |

---

## 3. System Architecture & Signal Flow

```mermaid
graph TD
    subgraph "Virtual Panels in the Field"
    P1["Field Panel 1 (OB Truck Tablet - TCP/Web)"]
    P2["Field Panel 2 (Studio X-Y Keypanel - Socket :8032)"]
    P3["Field Panel 3 (Master Control Desk - Web Remote :8030)"]
    P4["Field Panel 4 (Talent Turret / Announcer Box)"]
    end

    subgraph "WBS R6400 Router & Aggregator Plugin"
    Aggregator["Virtual Panel Aggregator & State Broker"]
    StateTable["Authoritative Crosspoint State & Lock Table"]
    SalvoEngine["Salvo Snapshot Engine (8 Memory Banks)"]
    LabelEngine["8-Char Mnemonic Label Registry (SRC / DST)"]
    
    subgraph "Audio Crossbar DSP Engine"
    XFade["Anti-Click S-Curve Crossfade Ramping (5 ms)"]
    CrossbarMatrix["64x64 Audio Crossbar Routing Core"]
    GainTrim["Per-Crosspoint / Output Gain Trim (-12 dB to +12 dB)"]
    PeakMeters["Live 64-Channel Input / Output Peak Metering"]
    end
    end

    subgraph "Multi-Channel Audio I/O"
    Inputs["Audio Inputs 1..64 (DAW Tracks / ALSA / Sound Card)"]
    Outputs["Audio Outputs 1..64 (DAW Busses / Hardware Outs)"]
    end

    P1 <-->|JSON Route Cmd & Tallies| Aggregator
    P2 <-->|Binary Packet :8032| Aggregator
    P3 <-->|WebSocket Stream /ws| Aggregator
    P4 <-->|HTTP POST /api/crosspoint| Aggregator

    Aggregator <--> StateTable
    Aggregator <--> SalvoEngine
    Aggregator <--> LabelEngine

    StateTable --> XFade
    Inputs --> CrossbarMatrix
    XFade --> CrossbarMatrix
    CrossbarMatrix --> GainTrim
    GainTrim --> PeakMeters
    PeakMeters --> Outputs
```

---

## 4. Mathematical DSP Specifications

### 4.1 Anti-Click Smooth Crossfade Switching
In live broadcasting, changing a crosspoint on an on-air destination must never cause audible DC clicks, phase pops, or audio dropouts. When destination output $j$ is switched from source $i_{old}$ to source $i_{new}$ at sample time $n_0$:

The active output audio sample $y_j[n]$ during the transition window of duration $L = \text{round}(0.005 \cdot f_s)$ (typically 5 milliseconds, or 240 samples at 48 kHz) is computed using an equal-power raised-cosine S-curve:

$$\alpha[n] = \frac{1}{2} \left[ 1 - \cos\left( \pi \frac{n - n_0}{L} \right) \right], \quad n \in [n_0, n_0 + L]$$

$$y_j[n] = \sqrt{1 - \alpha[n]} \cdot x_{i_{old}}[n] + \sqrt{\alpha[n]} \cdot x_{i_{new}}[n]$$

For $n > n_0 + L$:
$$y_j[n] = x_{i_{new}}[n]$$

This constant-power crossfade guarantees:
1. Zero discontinuous step in the audio waveform (click suppression: $> 80\text{ dB}$).
2. Constant perceived volume throughout the switch (no audible dip or peak).
3. Smooth handover even with completely uncorrelated source signals (e.g. mic to music playback).

### 4.2 Multi-Destination Distribution (Fan-Out)
Each destination $j \in \{0, \dots, N-1\}$ has an assigned source index $S[j] \in \{0, \dots, M-1\}$.
- **One-to-Many Routing**: Multiple destinations can independently select the same source ($S[j_1] = S[j_2] = i$) with zero impedance loading or level drop.
- **Mute / Disconnect**: $S[j] = -1$ routes silence ($y_j[n] = 0.0$).

### 4.3 Output Level Trim & Polarity
Each destination output has an independent broadcast calibration trim:
$$y_j[n] = g_j \cdot x_{S[j]}[n]$$
where $g_j \in [-12\text{ dB}, +12\text{ dB}]$ (in linear amplitude: $10^{\text{trim}/20}$) and optional polarity inversion.

---

## 5. Virtual Panel Aggregation & Network Protocol

The plugin embeds a lightweight state aggregator and TCP/WebSocket server that coordinates remote virtual panels:

### 5.1 JSON WebSocket / Socket Message Schema
Remote panels exchange messages with the router core:

#### 1. Route Request (`route_crosspoint`)
```json
{
  "type": "route_crosspoint",
  "source": 14,
  "destination": 3,
  "take": true
}
```

#### 2. Destination Lock / Protect (`set_lock`)
```json
{
  "type": "set_lock",
  "destination": 3,
  "locked": true,
  "panelId": "OB_VAN_1"
}
```

#### 3. Salvo Recall (`recall_salvo`)
```json
{
  "type": "recall_salvo",
  "salvoIndex": 2
}
```

#### 4. Real-Time Router Broadcast State (`router_telemetry`)
Sent to all connected panels upon any crosspoint change or heartbeat:
```json
{
  "type": "router_telemetry",
  "density": "64x64",
  "activeSize": 64,
  "crosspoints": [0, 4, 12, 14, ...],
  "locks": [0, 0, 1, 0, ...],
  "sourceLabels": ["MIC 1", "MIC 2", "REAPER 1", "CAM 1", ...],
  "destLabels": ["PGM A", "IFB 1", "TX 1", "MON B", ...]
}
```

---

## 6. Front Panel Hardware Aesthetics & CAD Modes

The plugin interface reflects Ward-Beck Systems' classic rack-mount routing switcher chassis (2RU/3RU brushed dark slate anodized aluminum):

1. **Top Section: Matrix Status & Sizing**:
   - Master Density Selector button group: `[ 8x8 ]` `[ 16x16 ]` `[ 32x32 ]` `[ 64x64 ]`.
   - Active Panel Count badge (`🟢 5 Virtual Panels Connected`).
   - Salvo Memory Bank selector (`[ SALVO 1 ]` .. `[ SALVO 8 ]`).
2. **Center Section: The High-Density Crosspoint Matrix**:
   - High-contrast 64x64 grid with source rows and destination columns.
   - Dual-color illuminated LED tallies:
     - **Green Dot**: Active routed crosspoint.
     - **Amber Ring**: Pre-selected / Armed crosspoint awaiting `TAKE`.
     - **Red Padlock**: Destination locked / protected against accidental take.
3. **Bottom Section: X-Y Remote Panel Emulation**:
   - Source Bus Selectors with 8-character LED dot-matrix readouts (`SRC 14: CAM 1`).
   - Destination Bus Selectors with 8-character LED dot-matrix readouts (`DST 03: TX AIR`).
   - Prominent illuminated `[ TAKE ]` button (illuminates flashing amber when an armed route is pending).
   - Dedicated `[ 🟢 WEB: 127.0.0.1:8030/matrix ]` remote link badge!

---

## 7. Verification & Test Plan

1. **DSP Functional Test**:
   - Feed 64 distinct test tones (100 Hz to 20 kHz) to inputs 1..64.
   - Route input 14 to output 3. Verify output 3 reproduces input 14 with $< -90\text{ dB}$ crosstalk from other channels.
   - Perform rapid 10 Hz crosspoint switching and analyze waveform with oscilloscope; verify 0 zero-crossing glitches or clicks ($S$-curve crossfade verified).
2. **Matrix Sizing Verification**:
   - Switch density dynamically between 8x8, 16x16, 32x32, 64x64; verify audio channels beyond active density are cleanly muted and state table resizes without memory leaks.
3. **Multi-Panel Aggregation Test**:
   - Connect simultaneously via Web Remote (`http://127.0.0.1:8030/matrix`), standalone UI, and TCP socket.
   - Trigger a route change from Panel 1; verify Panel 2, Web Remote, and plugin GUI reflect the new crosspoint within 10 ms.
