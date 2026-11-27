# 2030 Roadmap: Master Gantt Schedule & Project Tracking

**Ward-Beck Systems Preservation Society (WBSps.ca)**  
**Target Horizon:** 2026–2030  
**Status:** Active Planning & Execution  

---

## 1. Master Strategic Architecture: "All of the Above"

Based on our architectural decisions, the engineering roadmap executes across three synchronized parallel tracks:

```mermaid
graph TD
    subgraph "Track 1: DSP & Audio Plugins"
    T1A["Circuit Audit & SPICE Modeling"] --> T1B["Dual Engine: Eco VCA & Authentic 8x PWM Chopper"]
    T1B --> T1C["Individual Modules (M462 EQ, M406 Comp, M480 Limiter)"]
    T1B --> T1D["Unified Master Channel Strip (M404 + M462 + M406 + M480)"]
    end

    subgraph "Track 2: Online Web Audio Applications"
    T2A["C++/Rust to Wasm Compilation"] --> T2B["AudioWorklet Real-Time Processing Core"]
    T2B --> T2C["Interactive Museum & Modular Console Sandbox"]
    T2B --> T2D["Web Broadcast Loudness & Alignment Tools"]
    end

    subgraph "Track 3: Cloud MicroCOM Online Intercom"
    T3A["WebRTC SFU Media Engine"] --> T3B["MicroCOM Matrix Assignment & Logic Engine"]
    T3B --> T3C["Web/Mobile Virtual Panels (M7880, Turrets, Producer)"]
    T3B --> T3D["Hardware Bridge (AES67 / Dante / SIP / 4-Wire)"]
    end
```

---

## 2. Integrated Master Gantt Schedule

```mermaid
gantt
    title WBSps.ca 2026–2027 Development Schedule
    dateFormat  YYYY-MM-DD
    axisFormat  %b %Y

    section Track 1: VST & DSP Suite
    M404/M462/M406 Schematics & SPICE Verification :t1_1, 2026-11-15, 30d
    Dual-Core DSP: ZDF State Variable & PWM Chopper:t1_2, after t1_1, 45d
    JUCE Desktop Framework & Vector GUI Creation   :t1_3, after t1_2, 35d
    Modular Plugins Release (M462, M406, M480)    :t1_4, after t1_3, 25d
    Unified Master Channel Strip Release          :t1_5, after t1_4, 20d

    section Track 2: Online Web Audio Apps
    Wasm AudioWorklet Engine Port                 :t2_1, 2027-01-01, 40d
    Interactive Console Sandbox & Patchbay        :t2_2, after t2_1, 45d
    In-Browser Audio Analysis & Metering Tools    :t2_3, after t2_2, 30d
    Deployment to WBSps.ca Live Archive           :t2_4, after t2_3, 15d

    section Track 3: Cloud Intercom (MicroCOM)
    WebRTC SFU Server Architecture & Latency Test :t3_1, 2027-02-01, 35d
    Matrix Logic (Party-line, IFB, Ducking, Crosspoint):t3_2, after t3_1, 40d
    Virtual Panels UI (M7880 & Talent Turret)     :t3_3, after t3_2, 30d
    AES67 / Dante / SIP Hardware Gateway Bridge   :t3_4, after t3_3, 35d
    Production Field Test & Beta Release          :t3_5, after t3_4, 20d
```

---

## 3. Project Track Breakdown & Documentation

Detailed task specifications, deliverables, and acceptance criteria for each track are documented in their respective plan files:

* 🎛️ **[Track 1: Audio Plugins & DSP (EQ, Compressor, Limiter)](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/gantt/track1_plugins_dsp.md)**
  * Full dual-mode DSP specs: Eco VCA mode + Authentic 8x-oversampled PWM Chopper mode.
  * Individual standalone plugin releases (M462 EQ, M406 Compressor, M480 Limiter).
  * Unified vintage Ward-Beck broadcast channel strip (VST3 / AU / AAX / CLAP).
* 🌐 **[Track 2: Online Web Audio Applications](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/gantt/track2_web_applications.md)**
  * WebAssembly AudioWorklet port of the Ward-Beck DSP core.
  * Interactive drag-and-drop console and routing sandbox for the WBSps.ca web archive.
  * Web-based broadcast compliance meters (ITU-R BS.1770 LUFS, phase correlation, PPM).
* 🎙️ **[Track 3: Cloud Intercom (MicroCOM Next-Gen)](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/gantt/track3_cloud_intercom.md)**
  * Scalable WebRTC SFU streaming engine (<40ms latency, Opus voice codec).
  * True broadcast matrix crosspoint routing (party lines, point-to-point, IFB program ducking).
  * Remote production (REMI) bridge to physical broadcast networks (AES67, Dante, SIP).

---

## 4. Key Milestones & Review Gates

| Gate | Target Date | Criteria / Deliverable | Status |
|---|---|---|---|
| **Gate 1: Core DSP Benchmark** | February 2027 | M462 ZDF EQ and M406 PWM Chopper match original Ward-Beck calibration plots within ±0.2 dB. | Scheduled |
| **Gate 2: Modular & Strip Alpha** | April 2027 | VST3/AU builds running stably in Pro Tools, Logic, and Reaper. | Scheduled |
| **Gate 3: Web Audio Interactive** | May 2027 | Zero-install interactive console running smoothly in Chromium, Safari, and Firefox. | Scheduled |
| **Gate 4: MicroCOM Cloud Intercom** | July 2027 | Multi-panel low-latency talkback session with sub-40ms round-trip audio and IFB ducking. | Scheduled |
