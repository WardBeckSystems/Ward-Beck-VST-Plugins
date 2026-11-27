# Ward-Beck Systems (WBSps.ca) - Real-Time Telemetry & Parameter Web Server

An authentic Canadian broadcast hardware remote control surface and real-time telemetry dashboard for the Ward-Beck Systems 2030 DSP audio suite.

## Architecture & Real-Time Performance
- **Zero Audio Thread Latency**: Audio DSP threads communicate directly with `/dev/shm/wbs_plugins_shm` using lock-free atomic shared memory and a ring-buffer command queue.
- **Bi-Directional Parameter Sync**: When knobs are adjusted in REAPER (or via host automation), the web dashboard reflects the change instantly. When knobs or buttons are adjusted in the browser, the command is dispatched directly to the running plugin DSP with sub-millisecond response.
- **Live 57-Segment VU & PPM Metering**: Dual channel ballistics (true-VU 300ms, PPM 5ms peak integration, and vector correlation phase meter) stream continuously at 30–60 FPS via WebSockets.
- **Functional Circuit Schematics**: Dynamic SVG schematics explaining circuit topology and active signal flow with animated traveling pulse indicators.

---

## Quickstart

### 1. Launch via Build & Deployer
```bash
python3 "/home/anthony/Documents/GitProjects/WBSps.ca/2030.env/build and deploy.py" --web
```

### 2. Or Launch Standalone Server Script
```bash
python3 "/home/anthony/Documents/GitProjects/WBSps.ca/2030.env/web/server.py" --port 8030
```

Open your browser to:
- **Web Dashboard**: [http://127.0.0.1:8030](http://127.0.0.1:8030)
- **Interactive REST API Docs (Swagger UI)**: [http://127.0.0.1:8030/docs](http://127.0.0.1:8030/docs)
- **Live WebSocket Endpoint**: `ws://127.0.0.1:8030/ws`

---

## REST Endpoints
| Method | Endpoint | Description |
|---|---|---|
| `GET` | `/` | Web Dashboard HTML5/Canvas interface |
| `GET` | `/api/status` | Server and Shared Memory status |
| `GET` | `/api/catalog` | Hardware specs and circuit schematics for all 10 modules |
| `GET` | `/api/instances` | List of all active plugins currently running in REAPER or Standalone |
| `GET` | `/api/instances/{id}` | Detailed real-time parameter state of a specific plugin instance |
| `POST` | `/api/instances/{id}/parameters/{param_id}` | Remotely adjust a parameter value |
| `POST` | `/api/launch_standalone` | Launch a standalone audio module (0–9) directly from the browser |
| `POST` | `/api/rescan_reaper` | Clear REAPER cache and trigger plugin rescan |
| `WS` | `/ws` | High-speed bidirectional telemetry and parameter synchronization stream |
