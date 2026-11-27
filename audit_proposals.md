# Technical Audit Proposals: VST Plugins, Online Web Applications & Cloud Intercom

**Ward-Beck Systems Preservation Society (WBSps.ca) — 2030 Roadmap Initiative**  
**Author:** AI Technical Advisor & Engineering Pair  
**Date:** November 2026  
**Status:** Proposal / Review  

---

## Executive Overview

This document presents three comprehensive technical audit proposals designed to transition the historical engineering archives and ongoing simulation work of the Ward-Beck Systems Preservation Society into modern, scalable digital audio software:

```mermaid
graph TD
    A["Ward-Beck Historical Archives & Engineering Data"] --> B["Proposal 1: VST/AU/AAX Audio Plugins"]
    A --> C["Proposal 2: Online Web Audio Applications"]
    A --> D["Proposal 3: Cloud WebRTC Intercom (MicroCOM Next-Gen)"]
    
    B --> E["DAW In-the-Box Analog Emulations (M470 EQ, Preamps, Console Buses)"]
    C --> F["Interactive Museum, Wasm Channel Strips & Educational Sandboxes"]
    D --> G["Low-Latency Production Comms, Multi-User Matrix & Hardware Bridges"]
```

---

# Proposal 1: Technical Audit & Development Plan — VST/AU/AAX Audio Plugins

### 1.1 Executive Summary
Ward-Beck Systems (WBS) audio consoles, preamplifiers, and equalizers (notably the M460, M470, and M480 series) earned an indelible reputation throughout the CBC, BBC, and commercial broadcast stations for their high-headroom discrete circuitry, transformer-balanced inputs/outputs, and musical analog filtering. While other vintage brands (Neve, SSL, API, Helios) are ubiquitous in plugin form, the distinct "Canadian Sound" of Ward-Beck remains almost entirely unrepresented in digital audio workstations (DAWs).

This audit evaluates the feasibility, DSP modeling methods, licensing, framework selection, and deployment roadmap for a suite of professional audio plugins.

### 1.2 Audit Scope & Target Hardware
1. **Preamplifiers & Input Stages:**
   - Discrete transistor designs and transformer saturation (Jensen / Ward-Beck custom iron).
   - Harmonic distortion profiles under varying drive and load conditions.
2. **Equalizers & Filters:**
   - **M470 EQ:** 3-band sweepable/stepped inductors, gyrator circuits, high/low-pass shelving, and filter resonances.
   - **M462 Distribution / Buffer Amplifiers:** Phase response and coloration.
3. **Dynamics & Consoles:**
   - **M480 Series Compressor/Limiter:** Optical/VCA response curves, attack/release ballistics, program-dependent release.
   - **M460 Summing Bus:** Summing non-linearities, crosstalk, stereo field width, and headroom characteristics.

### 1.3 Technical Architecture & DSP Modeling Methodologies
The audit will compare three primary DSP modeling approaches:

| Approach | Fidelity & Characteristics | CPU Footprint | Development Complexity |
|---|---|---|---|
| **Wave Digital Filters (WDF) & Nodal Analysis** | Exact circuit emulation; preserves non-linear component interactions and component-level adjustments. | Moderate to High | High (symbolic derivation or SPICE parsing required). |
| **Neural Circuit Modeling (NAM / RTNeural / Micro-LSTM)** | Exceptionally accurate for static non-linear saturation; fast prototyping with real hardware impulse/training datasets. | Moderate (SIMD/AVX accelerated) | Medium (requires hardware capture sessions and clean dataset training). |
| **Algorithmic Biquad + Polynomial Saturation** | Low CPU usage, clean digital filtering with modeled harmonic curves (2nd/3rd harmonics). | Very Low | Low to Medium. |

### 1.4 Software Framework & Platform Matrix
- **DSP Framework:** **JUCE (C++)** vs. **NIH-plug (Rust)** vs. **iPlug2**.
  - *Recommendation:* JUCE for enterprise compatibility (VST3, AU, AAX, Standalone) and mature UI layout systems, or Rust/NIH-plug for safety and modern DSP toolchains.
- **Target OS:**
  - macOS (Apple Silicon Universal Binary, macOS 11+)
  - Windows (x64, VST3, AAX)
  - Linux (VST3, CLAP)
- **GUI Engine:** Vector-based UI recreating the industrial aesthetic of classic Ward-Beck consoles (brushed aluminum, Bourns pots, bakelite knobs, vintage Sifam VU meters).

### 1.5 Milestone Roadmap
1. **Phase 1 (Month 1): Circuit & Archive Audit:** Collate complete schematics from `site/DOCUMENTS`, `site/Engineering`, and bench test data. Determine component tolerances.
2. **Phase 2 (Month 2): DSP Prototyping:** Implement an M470 EQ prototype in Faust / Python / JUCE; run frequency and phase response validation against real-world test benches.
3. **Phase 3 (Month 3): UI/UX Design & Framework Integration:** Build cross-platform plugin shell with real-time metering, oversampling (2x/4x/8x), and undo/redo history.
4. **Phase 4 (Month 4): DAW Validation & Beta Testing:** Test across Pro Tools, Logic Pro, Reaper, Ableton Live, and Cubase.

---

# Proposal 2: Technical Audit & Strategic Plan — Online Web Audio Applications

### 2.1 Executive Summary
Modern web browsers provide enterprise-grade multimedia capabilities via the **Web Audio API**, **AudioWorklet**, **WebAssembly (Wasm)**, and **WebGPU**. This audit outlines how to bring the Ward-Beck Systems archive to life as zero-install, cloud-accessible, high-performance web applications.

### 2.2 Application Opportunities
1. **Interactive Virtual Console & Signal Routing Sandbox:**
   - An interactive web-based modular broadcast console (M460/M470 modular bays).
   - Allows students, historians, and audio engineers to patch audio sources, route signals through preamps and EQs, adjust pan pots, engage talkback, and monitor on simulated VU/PPM meters in real time.
2. **Web-Based Archival Audio Restoration & Calibration Suite:**
   - Online audio inspection tool tailored to broadcast media digitization.
   - Real-time Phase Correlation, Loudness Metering (ITU-R BS.1770 / EBU R128), and Azimuth/Tape alignment visualization directly in the browser.
3. **Interactive Schematic & Component Explorer:**
   - Linking KiCad / SVG schematics directly to audio listening tests (e.g., toggle capacitor types or op-amp revisions to hear simulated frequency and distortion changes).

### 2.3 System Architecture
```mermaid
flowchart LR
    A["Audio Input (Microphone / File / Test Tone)"] --> B["AudioWorklet Node (High Priority Thread)"]
    B --> C["C++/Rust DSP Engine (Compiled via Emscripten / Wasm)"]
    C --> D["Web Audio Output Node (Destination)"]
    C -.->|RingBuffer / SharedArrayBuffer| E["UI Thread (WebGL / Canvas VU Meters & Sliders)"]
```

- **Thread Isolation:** Audio processing executes completely in `AudioWorkletGlobalScope`, ensuring zero glitching or stuttering from DOM or UI rendering.
- **Shared Memory:** Low-latency visualization via `SharedArrayBuffer` and `Atomics` for smooth 60fps VU meters and FFT spectrum displays.
- **Deployment:** 100% static client-side deployment via GitHub Pages / Cloudflare Pages (zero backend maintenance costs).

### 2.4 Milestone Roadmap
1. **Phase 1 (Weeks 1–4): Core Wasm Audio Engine:** Port core Ward-Beck DSP modules (gain, filtering, summing) to WebAssembly using Rust or C++.
2. **Phase 2 (Weeks 5–8): Interactive Modular UI:** Build responsive HTML5 Canvas/WebGL interface replicating console channel strips and patchbays.
3. **Phase 3 (Weeks 9–12): Audio File Sandbox & Preset Storage:** Implement drag-and-drop WAV/MP3 ingestion, audio loopers, IndexedDB preset management, and A/B comparison switches.

---

# Proposal 3: Technical Audit & Architecture Plan — Next-Generation Online Intercom (Cloud MicroCOM)

### 3.1 Executive Summary
Ward-Beck's **MicroCOM II / MicroCOM III** systems were pioneers in broadcast matrix communications. While the current `microcom-sim` repository successfully emulates the 8086 assignment software and local SharedWorker routing, live television and streaming productions today demand distributed, low-latency, cloud-native intercom systems.

This proposal audits the transition from a local simulator into a full-scale, low-latency online intercom platform that can be used for live video productions, esports, podcasts, and remote broadcast operations.

### 3.2 Key System Requirements
- **Audio Latency:** Sub-50ms glass-to-glass latency over standard public internet connections.
- **Audio Quality:** Full-bandwidth speech (Opus codec, 24–48 kHz sampling, dynamically adaptive bitrates between 16 kbps and 64 kbps per stream).
- **Matrix Switching:** Point-to-point, party line (conference), IFB (Interruptible Foldback / program ducking), and group calls.
- **Keypanel Emulation:** Realistic software reproductions of Ward-Beck M7880 rackmount panels, talent turrets, and mobile/producer interfaces.

### 3.3 Media Architecture & Network Topologies
The audit will evaluate three streaming backends:

```mermaid
graph TD
    subgraph "Option A: Full Mesh WebRTC"
    A1["Browser Client 1"] <--> A2["Browser Client 2"]
    A1 <--> A3["Browser Client 3"]
    A2 <--> A3
    end

    subgraph "Option B: SFU (Selective Forwarding Unit - Recommended)"
    B1["Browser Client 1"] --> SFU["LiveKit / Mediasoup SFU"]
    B2["Browser Client 2"] --> SFU
    SFU --> B1
    SFU --> B2
    SFU --> B3["Browser Client 3"]
    end

    subgraph "Option C: Broadcast Gateway Bridge"
    SFU --> Bridge["AES67 / Dante / SIP Gateway"]
    Bridge --> HW["Physical MicroCOM / Clear-Com / RTS Hardware"]
    end
```

| Topology | Latency | Bandwidth Scaling | Server Overhead | Verdict |
|---|---|---|---|---|
| **Peer-to-Peer Mesh** | Lowest | Poor ($O(N^2)$ streams per client; max ~4-6 stations) | Zero server | Only suitable for small 4-person shoots. |
| **SFU (e.g., LiveKit / Mediasoup)** | Very Low (<40ms) | Excellent (Single upstream per client; selective subscription) | Low to Moderate | **Recommended for multi-panel broadcast matrix.** |
| **MCU (Server-side Mixing)** | Moderate | Low client downstream, high server CPU | High | Inflexible for individual crosspoint listening. |

### 3.4 Matrix Routing & Logic Engine
- **Cross-Point Control:** WebSockets or WebTransport channel transmitting JSON-RPC or Protocol Buffers commands (Talk, Listen, Latch, Momentary, Ducking amount).
- **MicroCOM II/III Heritage Integration:** Ability to load historical assignment matrix configurations from MCOM files (`.MTX`, `.EPC`, `.TMA`).
- **Hardware Interop (AES67 / Dante / SIP Bridge):** A headless Linux/Docker container running GStreamer/PipeWire to bridge online WebRTC intercom channels into physical Dante/AES67 audio streams or legacy 4-wire Ward-Beck analog hardware.

### 3.5 Milestone Roadmap
1. **Phase 1 (Month 1): SFU & Signaling Prototype:** Set up a lightweight WebRTC SFU (LiveKit or mediasoup); benchmark round-trip latency and Opus voice quality under packet-loss simulation.
2. **Phase 2 (Month 2): Virtual Matrix Engine:** Implement matrix switching logic (party-line busing, point-to-point private calls, priority interrupt/ducking).
3. **Phase 3 (Month 3): Multi-Device UI:** Develop responsive PTT panels for desktop browsers, tablets, and smartphones, integrating push-to-talk hotkeys, MIDI foot-pedal support, and tally LEDs.
4. **Phase 4 (Month 4): Hardware Gateway & Production Testing:** Deploy a Dockerized SIP / AES67 bridge for testing with external production setups.

---

## Comparative Matrix & Prioritization Recommendation

| Project | Primary User Base | Tech Stack | Estimated Time to MVP | Preservation Impact |
|---|---|---|---|---|
| **1. VST Plugins** | Music producers, mixing engineers, DAW users | C++ (JUCE) / Rust, DSP, WDF | 3–4 Months | High commercial viability; puts WBS sound in modern productions. |
| **2. Online Web Apps** | Broadcast students, audio archivists, web visitors | Web Audio, AudioWorklet, Wasm, HTML5 | 2–3 Months | Maximum accessibility; zero friction for visitors to WBSps.ca. |
| **3. Online Intercom** | Live stream crews, REMI broadcast ops, theater techs | WebRTC, LiveKit/SFU, WebSockets, TypeScript | 3–4 Months | Direct modern continuation of Ward-Beck MicroCOM product line. |

---

## Next Steps & Decisions Required
1. **Prioritization:** Which proposal aligns best with the immediate 2026/2030 roadmap?
2. **Source Material Audit:** Should we begin by pulling specific schematics from `site/DOCUMENTS` for the M470 EQ / M460 console modules?
3. **Gantt Chart Setup:** Would you like these phases structured as tasks in [2030.env/gantt](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/gantt)?
