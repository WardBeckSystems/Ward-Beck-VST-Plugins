#!/usr/bin/env python3
"""
Ward-Beck Systems (WBSps.ca) - 2030 DSP Suite
=============================================
FastAPI & WebSocket Real-Time Telemetry Web Server
-------------------------------------------------
Displays and controls all parameters and audio meters for running plugins
in REAPER and the Standalone application via POSIX Shared Memory.

Usage:
  python3 server.py                # Starts on http://127.0.0.1:8030
  python3 server.py --port 8080    # Custom port
"""

import sys
import os
import time
import asyncio
import json
import argparse
import subprocess
import signal
from pathlib import Path

try:
    signal.signal(signal.SIGCHLD, signal.SIG_IGN)
except Exception:
    pass
from typing import List, Set

from fastapi import FastAPI, WebSocket, WebSocketDisconnect, HTTPException
from fastapi.responses import HTMLResponse, FileResponse, JSONResponse
from fastapi.staticfiles import StaticFiles
from fastapi.middleware.cors import CORSMiddleware
import uvicorn

# Add current directory to path for imports
SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))

from shm_client import WbsShmClient
from module_catalog import MODULE_CATALOG, get_module_by_index

app = FastAPI(
    title="Ward-Beck Systems (WBSps.ca) - Plugin Telemetry & Remote Surface",
    description="Live parameter display, metering, and circuit schematic server for WBS audio plugins.",
    version="1.0.0"
)

# Enable CORS for local cross-origin development if needed
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# Mount static directory
STATIC_DIR = SCRIPT_DIR / "static"
if not STATIC_DIR.exists():
    STATIC_DIR.mkdir(parents=True, exist_ok=True)

app.mount("/static", StaticFiles(directory=str(STATIC_DIR)), name="static")

# Shared Memory Client
shm_client = WbsShmClient()

# Active WebSocket Connections Set
active_connections: Set[WebSocket] = set()

# In-memory Console Buckets Configuration
console_buckets_state = {
    "buckets": [
        {
            "id": "bucket-1",
            "name": "Bucket 1: Preamp & Filters",
            "color": "#e27d60",
            "slots": [
                {"slotId": 0, "moduleIndex": 0, "code": "M404", "title": "M404 Cutoff Filters", "bypassed": False},
                {"slotId": 1, "moduleIndex": 1, "code": "M402", "title": "M402 Stepped EQ", "bypassed": False}
            ]
        },
        {
            "id": "bucket-2",
            "name": "Bucket 2: Channel Equalization",
            "color": "#41b3a3",
            "slots": [
                {"slotId": 0, "moduleIndex": 3, "code": "M462B", "title": "M462B Parametric EQ", "bypassed": False},
                {"slotId": 1, "moduleIndex": 4, "code": "M522B", "title": "M522B Broadcast EQ", "bypassed": False}
            ]
        },
        {
            "id": "bucket-3",
            "name": "Bucket 3: Dynamics & Limiting",
            "color": "#c38d9e",
            "slots": [
                {"slotId": 0, "moduleIndex": 5, "code": "M406", "title": "M406 PWM Compressor", "bypassed": False},
                {"slotId": 1, "moduleIndex": 6, "code": "M480", "title": "M480 Peak Limiter", "bypassed": False}
            ]
        },
        {
            "id": "bucket-4",
            "name": "Bucket 4: Summing & Master",
            "color": "#e8a87c",
            "slots": [
                {"slotId": 0, "moduleIndex": 7, "code": "4-141", "title": "4-141 Power Summing", "bypassed": False},
                {"slotId": 1, "moduleIndex": 8, "code": "POD22", "title": "POD22 Dual Loudness Meter", "bypassed": False}
            ]
        }
    ],
    "patches": [
        {"from": "input:default", "to": "bucket-1:slot-0"},
        {"from": "bucket-1:slot-0", "to": "bucket-1:slot-1"},
        {"from": "bucket-1:slot-1", "to": "bucket-2:slot-0"},
        {"from": "bucket-2:slot-0", "to": "bucket-3:slot-0"},
        {"from": "bucket-3:slot-0", "to": "bucket-4:slot-0"},
        {"from": "bucket-4:slot-0", "to": "bucket-4:slot-1"},
        {"from": "bucket-4:slot-1", "to": "output:default"}
    ]
}

def get_soundcard_devices():
    def parse_alsa(cmd):
        devs = []
        try:
            out = subprocess.check_output([cmd, "-L"], text=True)
            current = None
            for line in out.splitlines():
                if not line.startswith(" "):
                    name = line.strip()
                    if name and not any(skip in name for skip in ["dmix", "dsnoop", "lavrate", "speexrate", "samplerate", "upmix", "vdownmix", "speex"]):
                        current = {"id": name, "name": name, "desc": ""}
                        devs.append(current)
                elif current:
                    current["desc"] += (" " + line.strip()) if current["desc"] else line.strip()
        except Exception:
            pass
        return devs

    inputs = parse_alsa("arecord")
    outputs = parse_alsa("aplay")

    built_in_inputs = [
        {"id": "hw:CARD=Generic_1,DEV=0", "name": "Analog Microphone / Line In", "desc": "ALC897 Analog Hardware Capture", "type": "hardware"},
        {"id": "default", "name": "Default Sound Card In", "desc": "PipeWire Audio Capture", "type": "system"},
        {"id": "hw:CARD=AES67,DEV=0", "name": "AES67 Loopback In", "desc": "Broadcast Stream Loopback 1/2", "type": "loopback"},
        {"id": "gen:sine_1k", "name": "1 kHz Test Tone (-18 dBFS)", "desc": "Reference Broadcast Sine Oscillator", "type": "generator"},
        {"id": "gen:pink", "name": "Pink Noise Reference", "desc": "Acoustic Tuning Noise Generator", "type": "generator"}
    ]

    built_in_outputs = [
        {"id": "default", "name": "Default Sound Card Out", "desc": "PipeWire Speakers / Headphones", "type": "system"},
        {"id": "hw:CARD=Generic_1,DEV=0", "name": "ALC897 Analog Stereo Out", "desc": "Direct Hardware Front Speakers", "type": "hardware"},
        {"id": "hw:CARD=AES67,DEV=0", "name": "AES67 Loopback Out", "desc": "Broadcast Loopback Out", "type": "loopback"},
        {"id": "hw:CARD=NVidia,DEV=3", "name": "HDMI Digital Audio", "desc": "Display / Monitor HDMI Playback", "type": "digital"}
    ]

    seen_in = set()
    final_inputs = []
    for item in built_in_inputs + inputs:
        if item["id"] not in seen_in:
            seen_in.add(item["id"])
            final_inputs.append(item)

    seen_out = set()
    final_outputs = []
    for item in built_in_outputs + outputs:
        if item["id"] not in seen_out:
            seen_out.add(item["id"])
            final_outputs.append(item)

    return {"inputs": final_inputs[:8], "outputs": final_outputs[:8]}

STANDALONE_BINARY_PATHS = [
    SCRIPT_DIR.parent / "wbs_standalone",
    SCRIPT_DIR.parent / "vst" / "build" / "wbs_standalone",
]

def find_standalone_binary() -> Path:
    for p in STANDALONE_BINARY_PATHS:
        if p.exists() and os.access(p, os.X_OK):
            return p
    return STANDALONE_BINARY_PATHS[0]

@app.get("/", response_class=HTMLResponse)
async def get_index():
    index_file = STATIC_DIR / "index.html"
    if index_file.exists():
        return FileResponse(str(index_file))
    return HTMLResponse("<h1>Ward-Beck Systems Web Server</h1><p>Static index.html not found.</p>")

@app.get("/api/status")
async def get_status():
    instances = shm_client.get_active_instances()
    return {
        "status": "online",
        "shmPath": shm_client.shm_path,
        "shmConnected": shm_client.hdr is not None,
        "activeCount": len(instances),
        "instances": [{"id": i["instanceId"], "title": i["title"], "host": i["hostName"], "pid": i["pid"]} for i in instances]
    }

@app.get("/api/catalog")
async def get_catalog():
    return JSONResponse(MODULE_CATALOG)

@app.get("/api/catalog/{module_index}")
async def get_catalog_module(module_index: int):
    return JSONResponse(get_module_by_index(module_index))

@app.get("/api/render_svg")
@app.get("/api/module_svg")
async def render_svg(module: int = 0, theme: str = "real", signal: int = 0, variant: str = ""):
    mod_idx = max(0, min(13, module))
    mode = "signal" if signal == 1 else ("cad" if theme == "cad" else "real")
    if mod_idx == 8 and variant in ("stereo", "51", "32", "64", "config"):
        svg_file = STATIC_DIR / "svg" / f"module_8_{variant}_{mode}.svg"
        if not svg_file.exists():
            svg_file = STATIC_DIR / "svg" / f"module_8_{variant}_real.svg"
    else:
        svg_file = STATIC_DIR / "svg" / f"module_{mod_idx}_{mode}.svg"
    if svg_file.exists():
        return FileResponse(str(svg_file), media_type="image/svg+xml")
    raise HTTPException(status_code=404, detail="SVG not found for requested module")

@app.get("/pod22a", response_class=HTMLResponse)
@app.get("/pod22", response_class=HTMLResponse)
@app.get("/{slug:path}", response_class=HTMLResponse)
async def get_slug_page(slug: str = ""):
    if slug.startswith("api/") or slug.startswith("static/") or slug.startswith("ws"):
        raise HTTPException(status_code=404, detail="Not Found")
    index_file = STATIC_DIR / "index.html"
    if index_file.exists():
        return FileResponse(str(index_file))
    return HTMLResponse("<h1>Ward-Beck Systems Web Server</h1><p>Static index.html not found.</p>")

@app.get("/api/instances")
async def get_instances():
    return JSONResponse(shm_client.get_active_instances())

@app.get("/api/instances/{instance_id}")
async def get_instance_detail(instance_id: int):
    instances = shm_client.get_active_instances()
    for inst in instances:
        if inst["instanceId"] == instance_id:
            return JSONResponse(inst)
    raise HTTPException(status_code=404, detail="Plugin instance not found")

@app.post("/api/instances/{instance_id}/parameters/{param_id}")
async def set_parameter(instance_id: int, param_id: int, payload: dict):
    if "value" not in payload:
        raise HTTPException(status_code=400, detail="Missing 'value' in request payload")

    val = float(payload["value"])
    ok = shm_client.send_parameter_command(instance_id, param_id, val)
    if not ok:
        raise HTTPException(status_code=404, detail="Instance or parameter not found in shared memory")
    return {"status": "ok", "instanceId": instance_id, "paramId": param_id, "targetValue": val}

@app.post("/api/launch_standalone")
async def launch_standalone(payload: dict):
    mod_idx = int(payload.get("moduleIndex", 0))
    standalone_bin = find_standalone_binary()
    if not standalone_bin.exists():
        raise HTTPException(status_code=500, detail=f"Standalone binary not found at {standalone_bin}")

    env = os.environ.copy()
    if "DISPLAY" not in env:
        env["DISPLAY"] = ":1"

    proc = subprocess.Popen(
        [str(standalone_bin), "--module", str(mod_idx)],
        env=env,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        start_new_session=True
    )
    return {"status": "ok", "pid": proc.pid, "moduleIndex": mod_idx, "binary": str(standalone_bin)}

@app.post("/api/rescan_reaper")
async def rescan_reaper():
    reaper_bin = Path.home() / "opt" / "REAPER" / "reaper"
    if not reaper_bin.exists():
        reaper_bin = Path("/usr/bin/reaper")

    try:
        if reaper_bin.exists():
            subprocess.Popen([str(reaper_bin), "-action", "41847"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            return {"status": "ok", "message": "Dispatched Clear & Rescan (Action 41847) to REAPER."}
    except Exception as e:
        return {"status": "error", "message": str(e)}

    return {"status": "error", "message": "REAPER binary not located."}

@app.get("/api/audio/devices")
async def get_audio_devices():
    return JSONResponse(get_soundcard_devices())

@app.get("/api/buckets")
async def get_console_buckets():
    return JSONResponse(console_buckets_state)

@app.post("/api/buckets")
async def update_console_buckets(payload: dict):
    global console_buckets_state
    if "buckets" in payload:
        console_buckets_state["buckets"] = payload["buckets"]
    if "patches" in payload:
        console_buckets_state["patches"] = payload["patches"]
    return {"status": "ok", "state": console_buckets_state}

@app.websocket("/ws")
async def websocket_telemetry_endpoint(websocket: WebSocket):
    await websocket.accept()
    active_connections.add(websocket)

    try:
        while True:
            # Receive client messages (parameter tweaks from web UI)
            data_text = await websocket.receive_text()
            try:
                data = json.loads(data_text)
                if data.get("type") == "set_parameter":
                    inst_id = int(data.get("instanceId", 0))
                    param_id = int(data.get("paramId", 0))
                    val = float(data.get("value", 0.0))
                    shm_client.send_parameter_command(inst_id, param_id, val)
            except Exception as e:
                print(f"Error handling WS message: {e}")

    except WebSocketDisconnect:
        active_connections.discard(websocket)
    except Exception:
        active_connections.discard(websocket)

async def telemetry_broadcast_loop():
    """
    High-frequency broadcast loop (30 FPS) sending real-time parameter & meter
    updates from Shared Memory to all connected web clients.
    """
    while True:
        try:
            shm_client.update_heartbeat()
            if active_connections:
                instances = shm_client.get_active_instances()
                msg = json.dumps({
                    "type": "telemetry",
                    "timestamp": time.time(),
                    "instances": instances
                })
                # Broadcast to all connected WebSocket clients
                disconnected = set()
                for ws in active_connections:
                    try:
                        await ws.send_text(msg)
                    except Exception:
                        disconnected.add(ws)
                for ws in disconnected:
                    active_connections.discard(ws)
        except Exception as e:
            print(f"Error in telemetry broadcast: {e}")

        await asyncio.sleep(0.033) # ~30 Hz update rate

from contextlib import asynccontextmanager

@asynccontextmanager
async def lifespan(app: FastAPI):
    task = asyncio.create_task(telemetry_broadcast_loop())
    yield
    task.cancel()

app.router.lifespan_context = lifespan

def main():
    parser = argparse.ArgumentParser(description="Ward-Beck Systems 2030 Telemetry Web Server")
    parser.add_argument("--host", default="0.0.0.0", help="Binding host interface (default: 0.0.0.0)")
    parser.add_argument("--port", type=int, default=8030, help="HTTP/WebSocket port (default: 8030)")
    parser.add_argument("--reload", action="store_true", help="Enable auto-reload on code change")
    args = parser.parse_args()

    print("\n" + "=" * 76)
    print(" 🚀 WARD-BECK SYSTEMS (WBSps.ca) - PLUGIN TELEMETRY WEB SERVER 🚀")
    print("=" * 76)
    print(f"  Web Dashboard:  http://127.0.0.1:{args.port}/")
    print(f"  Network Host:   http://{args.host}:{args.port}/")
    print(f"  REST API Docs:  http://127.0.0.1:{args.port}/docs")
    print(f"  WebSocket:      ws://127.0.0.1:{args.port}/ws")
    print(f"  Shared Memory:  /dev/shm/wbs_plugins_shm")
    print("=" * 76)
    print("  Displays real-time parameters and audio meters for all running plugins.")
    print("  Adjust knobs and toggles in browser to control running DSP in real-time.\n")

    uvicorn.run("server:app", host=args.host, port=args.port, reload=args.reload, log_level="warning")

if __name__ == "__main__":
    main()
