# Track 3 Detailed Plan: Cloud Intercom (MicroCOM Next-Gen)

**Initiative:** Track 3 — Low-Latency Multi-User Online Intercom & Matrix Routing  
**Platforms:** Modern Browsers, Mobile Web (PWA), and Broadcast Hardware Bridges  
**Parent Document:** [2030.env/gantt/README.md](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/gantt/README.md)  
**Historical Basis:** Ward-Beck MicroCOM II & MicroCOM III Matrix Architectures  

---

## 1. Objectives & Scope

Track 3 builds upon the work established in [microcom-sim](file:///home/anthony/Documents/GitProjects/WBSps.ca/microcom-sim), expanding from a local browser simulator into a production-grade, distributed broadcast intercom system:

1. **Sub-40ms Low-Latency WebRTC Communications**:
   - Full-duplex broadcast audio using the Opus codec (16–64 kbps, dynamic FEC, in-band stereo/mono).
   - SFU (Selective Forwarding Unit) media server architecture supporting 64+ simultaneous talkback stations per production.
2. **True Broadcast Intercom Matrix Logic**:
   - **Point-to-Point**: Private full-duplex talkback between director, producer, audio engineer, and cameramen.
   - **Party Lines / Conferences**: Shared talk loops (e.g., Camera Ops, Audio, Production).
   - **IFB (Interruptible Foldback)**: Program audio feeds with configurable auto-ducking (e.g. -20 dB or mute) during talkback transmission.
   - **Latching vs. Momentary PTT**: Push-to-talk keyboard shortcuts, USB/Bluetooth foot-pedal triggers, and UI toggles.
3. **MicroCOM Assignment File Compatibility**:
   - Import and export matrix routing setups using Ward-Beck `.MTX`, `.TMA`, and `.EPC` assignment formats.
4. **Physical Broadcast Integration Bridge**:
   - Headless bridge container linking cloud WebRTC talkback to physical studio networks (AES67 / Dante / SIP / 4-wire analog).

---

## 2. System Architecture

```mermaid
graph TD
    subgraph "Remote Production Clients (Web / PWA)"
    C1["Director Station (M7880 Panel UI)"]
    C2["Producer Station (Tablet UI)"]
    C3["Talent Turret (Mobile IFB)"]
    C4["Camera Operator (Mobile PWA + PTT Headset)"]
    end

    subgraph "Cloud Intercom Server (SFU + Matrix Engine)"
    SFU["WebRTC SFU (LiveKit / Mediasoup)"]
    MAT["Matrix Control Service (WebSockets / JSON-RPC)"]
    CROS["Crosspoint, IFB & Ducking Router"]
    end

    subgraph "Physical Studio / On-Premise Gateway"
    BR["Docker Audio Bridge (PipeWire / GStreamer)"]
    AES["AES67 / Dante / SMPTE ST 2110-30"]
    HW["Legacy Ward-Beck MicroCOM Matrix Hardware"]
    end

    C1 <--> SFU
    C2 <--> SFU
    C3 <--> SFU
    C4 <--> SFU

    C1 -.-> MAT
    C2 -.-> MAT
    MAT --> CROS
    CROS --> SFU

    SFU <--> BR
    BR <--> AES
    AES <--> HW
```

---

## 3. Work Breakdown Structure (WBS) & Tasks

```mermaid
gantt
    title Track 3: Cloud MicroCOM Development Tasks
    dateFormat  YYYY-MM-DD

    section Work Package 1: Media Server & SFU
    Deploy lightweight WebRTC SFU node (LiveKit / Mediasoup):wp1_1, 2027-02-01, 20d
    Benchmark round-trip voice latency & Opus packetization :wp1_2, after wp1_1, 15d

    section Work Package 2: Matrix Routing & Logic
    Implement crosspoint matrix routing engine              :wp2_1, 2027-02-20, 25d
    Implement IFB program audio injection and auto-ducking  :wp2_2, after wp2_1, 15d
    Parser for legacy MicroCOM assignment files (.MTX/.TMA) :wp2_3, after wp2_2, 15d

    section Work Package 3: Virtual Panels & UI
    Design responsive M7880 rackmount virtual panel UI      :wp3_1, 2027-03-15, 25d
    Implement push-to-talk hotkeys, MIDI & foot-pedal API   :wp3_2, after wp3_1, 15d
    Talent turret mobile PWA interface with tally LEDs      :wp3_3, after wp3_2, 15d

    section Work Package 4: Hardware Bridge & Testing
    Build Dockerized AES67 / Dante / SIP audio bridge       :wp4_1, 2027-04-15, 25d
    Integration testing with physical audio interfaces      :wp4_2, after wp4_1, 15d
    Live broadcast field trial and public beta release      :wp4_3, after wp4_2, 15d
```

---

## 4. Key Deliverables & Acceptance Criteria

1. **Audio Latency**: Glass-to-glass latency under 45ms over domestic broadband connections.
2. **Acoustic Echo Cancellation (AEC) & Noise Suppression**: Integrated browser AEC ensuring clean talkback even when monitoring on open speaker stations.
3. **Hardware Gateway**: Reliable continuous 24/7 RTP/AES67 audio streaming without buffer overruns or packet drift.
