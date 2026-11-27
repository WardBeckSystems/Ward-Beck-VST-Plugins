# Track 2 Detailed Plan: Online Web Audio Applications

**Initiative:** Track 2 — Zero-Install Web Audio & Interactive Museum Sandbox  
**Platforms:** Modern Web Browsers (Chrome, Firefox, Safari, Edge) via WebAssembly & Web Audio  
**Parent Document:** [2030.env/gantt/README.md](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/gantt/README.md)  

---

## 1. Objectives & Scope

Track 2 translates the Ward-Beck Systems archive into an interactive, educational, and functional web application hosted statically on [WBSps.ca](file:///home/anthony/Documents/GitProjects/WBSps.ca):

1. **Interactive Broadcast Console Sandbox**:
   - Web-based modular rack allowing users to insert M404, M462, M406, and M480 modules.
   - Patchable routing matrix with real-time audio playback, microphone input, and test-tone oscillators.
   - 60 fps VU and PPM meters driven by real-time `AudioWorklet` shared memory buffers.
2. **Online Broadcast Compliance & Calibration Suite**:
   - Web tool for audio archivists and engineers:
     - ITU-R BS.1770 / EBU R128 Integrated, Short-term, and Momentary LUFS loudness meter.
     - Phase correlation meter and Lissajous X-Y stereo scope.
     - Vintage BBC/CBC PPM ballistics comparator.
3. **Interactive Schematic Explorer**:
   - Clickable circuit schematics linked directly to live DSP nodes (e.g. adjust capacitor values or filter components to hear simulated real-time audio changes).

---

## 2. Technical Stack & Architecture

```mermaid
flowchart LR
    subgraph Browser Web Client
    A["Audio Input / Sample Player"] --> B["AudioWorkletNode"]
    
    subgraph AudioWorkletGlobalScope
    B --> C["Wasm DSP Core (C++/Rust compiled via Emscripten)"]
    C --> D["M462 EQ / M406 Comp / M480 Limiter"]
    end
    
    D --> E["AudioContext Destination"]
    
    C -.->|SharedArrayBuffer + Atomics| F["Web Workers / Main UI Thread"]
    F --> G["Canvas2D / WebGL 60fps Meters & Knobs"]
    end
```

* **Audio Thread**: Zero memory allocation during playback; isolated in `AudioWorkletGlobalScope`.
* **Memory Management**: Custom lock-free circular ring buffers communicating audio visualization data across worker threads.
* **Hosting**: 100% static hosting compatible with GitHub Pages and Cloudflare Pages.

---

## 3. Work Breakdown Structure (WBS) & Tasks

```mermaid
gantt
    title Track 2: Web Audio Development Tasks
    dateFormat  YYYY-MM-DD

    section Work Package 1: Wasm Core
    Compile C++ DSP core to WebAssembly via Emscripten     :wp1_1, 2027-01-01, 20d
    Implement AudioWorklet processor wrapper & ring buffers :wp1_2, after wp1_1, 20d

    section Work Package 2: Interactive Sandbox UI
    Build HTML5 Canvas / WebGL console channel strip UI    :wp2_1, 2027-01-20, 25d
    Implement drag-and-drop module rack and patch cords    :wp2_2, after wp2_1, 20d
    Integrate sample library (drums, voice, broadcast stem) :wp2_3, after wp2_2, 15d

    section Work Package 3: Archival Metering Tools
    Implement ITU-R BS.1770 LUFS metering algorithm in Wasm :wp3_1, 2027-02-15, 20d
    Build phase correlation & Lissajous stereo scope widget :wp3_2, after wp3_1, 15d

    section Work Package 4: Deployment & Integration
    Integrate sandbox into WBSps.ca website layout          :wp4_1, 2027-03-20, 15d
    Cross-browser validation (Chrome, Safari iOS, Firefox)  :wp4_2, after wp4_1, 15d
```

---

## 4. Key Deliverables & Acceptance Criteria

1. **Zero-Latency Audio**: Glitch-free real-time audio output under normal browser loads with buffer sizes down to 128 samples.
2. **Mobile / Touch Support**: Fully interactive knob turning and fader dragging on iPad/iOS Safari and Android tablets.
3. **Standalone Static Operation**: Operates purely client-side without any server requirements or backend APIs.
