# Ward-Beck Systems &mdash; MXL DSP Micro-Server Host

Implementation of a broadcast DSP micro-service engine integrated with the **Dynamic Media Facility: Media Exchange Layer (DMF-MXL)** specification ([https://github.com/dmf-mxl/mxl](https://github.com/dmf-mxl/mxl)).

---

## 1. Overview & Architecture

Modern broadcast facilities (governed by EBU, SMPTE ST 2110, and AMWA NMOS) are transitioning away from monolithic hardware frames and SDI/RTP network loopbacks toward containerized, low-overhead microservices.

**MXL (Media Exchange Layer)** provides zero-copy, shared-memory inter-process communication (IPC) for uncompressed media across containers and host processes.

`wbs_mxl_host` turns the Ward-Beck Systems (WBS) audio DSP plugin engine into an autonomous **micro-server**:
1. **Flow Ingestion (Reader)**: Discovers and consumes incoming continuous audio flows (`audio/float32`, 48000 Hz, stereo/multichannel) from an MXL domain (e.g., `/dev/shm/mxl`) with zero-copy memory mapping and kernel futex synchronization.
2. **Real-Time DSP Processing Engine**: Routes audio through any of the 13 authentic Ward-Beck analog hardware emulation plugins (M402 Stepped EQ, M404/M464 Cutoff Filters, M406 PWM Compressor, M462A/B Channel EQs, M480 Peak Limiter, M4141 Summing, POD22 Loudness, etc.) or through a multi-module console rack chain.
3. **Flow Transmission (Writer)**: Formats and publishes processed audio as an MXL output flow complete with NMOS IS-04 JSON descriptors (`flow_def.json`), shared memory headers, and lock-free ring buffers for downstream consumers.
4. **Embedded Micro-Server Control Plane**:
   - **HTTP REST API**: Health checks, dynamic flow subscription, DSP module selection, parameter control, and live metering.
   - **Interactive Web Dashboard**: Built-in HTML5/CSS3 control surface accessible via any web browser.
   - **POSIX Shared Memory Telemetry**: Integrates with `PluginTelemetryBroker` for system-wide monitoring.

---

## 2. Directory Layout & Key Components

```
2030.env/vst/mxl/
├── MxlFlowTypes.hpp            # Complete DMF-MXL ABI structs (mxlFlowInfo, futex, timing)
├── MxlDomainManager.hpp        # Domain scanner, flow discovery, NMOS parsing & GC
├── MxlContinuousFlowReader.hpp # Low-latency lock-free reader for audio/float32 flows
├── MxlContinuousFlowWriter.hpp # Producer publishing NMOS JSON + shared memory ring buffers
├── MxlAudioBridge.hpp          # Real-time bridge connecting Reader -> DSP -> Writer
├── MxlMicroServer.hpp          # HTTP REST API server & embedded HTML5 dashboard
└── README.md                   # This documentation

2030.env/vst/standalone/
├── wbs_mxl_host.cpp           # Standalone micro-server daemon executable
└── test_mxl_pipeline.cpp      # Comprehensive 8-stage verification test harness
```

---

## 3. MXL Shared-Memory Filesystem Layout

In any designated MXL domain directory (default: `/dev/shm/mxl`):

```
${mxlDomain}/
└── ${flowId}.mxl-flow/
    ├── flow_def.json          # AMWA NMOS IS-04 Flow Resource descriptor
    ├── data                   # 2048-byte mxlFlowInfo binary header + FlowState (futex sync)
    ├── channels               # Planar audio channel sample ring buffers (float32)
    └── access                 # Reader heartbeat notification file
```

---

## 4. Running the Host

### Start in Interactive Mode (with Live Terminal Meters):
```bash
./wbs_mxl_host --domain /dev/shm/mxl --module 6 --port 8040
```

### Start in Headless Daemon Mode (for Containers / Systemd / Kubernetes):
```bash
./wbs_mxl_host --domain /dev/shm/mxl --in-flow <UUID> --daemon --port 8040
```

### Enumerate Flows in MXL Domain:
```bash
./wbs_mxl_host --domain /dev/shm/mxl --list-flows
```

### Garbage Collect Inactive Flows:
```bash
./wbs_mxl_host --domain /dev/shm/mxl --gc
```

### Launch via the Deployment Script:
```bash
python3 "2030.env/build and deploy.py" --mxl --module 6
```

---

## 5. Micro-Server REST API Endpoints

| Method | Endpoint | Description |
|---|---|---|
| `GET` | `/health` or `/ready` | Kubernetes/container health check (`{"status":"ok","healthy":true}`) |
| `GET` | `/api/status` | Current host state, flow IDs, DSP module, meters, frames processed |
| `GET` | `/api/mxl/flows` | List all discovered flows in MXL domain with NMOS metadata |
| `POST` | `/api/mxl/subscribe` | Hot-swap input flow: `{"flowId": "<uuid>"}` |
| `POST` | `/api/mxl/testgen` | Toggle internal reference test tone generator: `{"active": 1, "freq": 1000}` |
| `GET` | `/api/dsp/modules` | Enumerate all 13 Ward-Beck DSP modules |
| `POST` | `/api/dsp/select` | Switch active module or toggle rack mode: `{"moduleIndex": 1}` or `{"rack": 1}` |
| `POST` | `/api/dsp/bypass` | Bypass DSP processing: `{"bypass": 1}` |
| `GET` | `/api/dsp/meters` | Real-time input/output peak, RMS, and gain reduction levels |
| `GET` | `/` | Responsive HTML5 Web Dashboard |
