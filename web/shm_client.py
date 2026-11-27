#!/usr/bin/env python3
"""
Ward-Beck Systems (WBSps.ca) - 2030 DSP Suite
=============================================
Shared Memory Telemetry Client for Linux
---------------------------------------------
Directly maps /dev/shm/wbs_plugins_shm to read real-time plugin parameters,
meters, and send remote parameter commands with zero latency.
"""

import os
import mmap
import ctypes
import time
from typing import List, Dict, Any, Optional

SHM_NAME = "/dev/shm/wbs_plugins_shm"
MAGIC_VALID = 0x57425331  # 'WBS1'
MAGIC_HEADER = 0x57425348 # 'WBSH'
MAX_SLOTS = 32
MAX_PARAMS = 64
MAX_CMD_QUEUE = 32

class ShmParam(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("id", ctypes.c_uint32),
        ("name", ctypes.c_char * 32),
        ("module", ctypes.c_char * 32),
        ("unit", ctypes.c_char * 16),
        ("minVal", ctypes.c_float),
        ("maxVal", ctypes.c_float),
        ("defVal", ctypes.c_float),
        ("flags", ctypes.c_uint32),
        ("currentValue", ctypes.c_float),
        ("formattedValue", ctypes.c_char * 32),
    ]

class ShmCommandEntry(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("paramId", ctypes.c_uint32),
        ("targetValue", ctypes.c_float),
    ]

class ShmCommandQueue(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("writeSeq", ctypes.c_uint32),
        ("readSeq", ctypes.c_uint32),
        ("entries", ShmCommandEntry * MAX_CMD_QUEUE),
    ]

class ShmPluginSlot(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("magic", ctypes.c_uint32),
        ("active", ctypes.c_uint32),
        ("instanceId", ctypes.c_uint32),
        ("pid", ctypes.c_int32),
        ("moduleIndex", ctypes.c_uint32),
        ("pluginTitle", ctypes.c_char * 64),
        ("modelCode", ctypes.c_char * 16),
        ("hostName", ctypes.c_char * 32),
        ("sampleRate", ctypes.c_double),
        ("blockSize", ctypes.c_uint32),
        ("latencySamples", ctypes.c_uint32),
        ("updateSeq", ctypes.c_uint64),
        ("lastTimestampNs", ctypes.c_uint64),
        ("peakInL", ctypes.c_float),
        ("peakInR", ctypes.c_float),
        ("peakOutL", ctypes.c_float),
        ("peakOutR", ctypes.c_float),
        ("gainReductionDb", ctypes.c_float),
        ("vuL", ctypes.c_float),
        ("vuR", ctypes.c_float),
        ("ppmL", ctypes.c_float),
        ("ppmR", ctypes.c_float),
        ("correlation", ctypes.c_float),
        ("isLocked", ctypes.c_uint32),
        ("paramCount", ctypes.c_uint32),
        ("params", ShmParam * MAX_PARAMS),
        ("commands", ShmCommandQueue),
    ]

class ShmRegistryHeader(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("headerMagic", ctypes.c_uint32),
        ("version", ctypes.c_uint32),
        ("maxSlots", ctypes.c_uint32),
        ("slotSize", ctypes.c_uint32),
        ("serverHeartbeat", ctypes.c_uint64),
        ("slots", ShmPluginSlot * MAX_SLOTS),
    ]

class WbsShmClient:
    def __init__(self, shm_path: str = SHM_NAME):
        self.shm_path = shm_path
        self.fd: Optional[int] = None
        self.mm: Optional[mmap.mmap] = None
        self.hdr: Optional[ShmRegistryHeader] = None

    def _ensure_open(self) -> bool:
        if self.hdr is not None:
            return True

        if not os.path.exists(self.shm_path):
            return False

        try:
            self.fd = os.open(self.shm_path, os.O_RDWR)
            size = ctypes.sizeof(ShmRegistryHeader)
            file_size = os.fstat(self.fd).st_size
            if file_size < size:
                return False

            self.mm = mmap.mmap(self.fd, size)
            self.hdr = ShmRegistryHeader.from_buffer(self.mm)
            if self.hdr.headerMagic != MAGIC_HEADER:
                self.close()
                return False
            return True
        except Exception:
            self.close()
            return False

    def close(self):
        if self.mm is not None:
            try:
                self.mm.close()
            except Exception:
                pass
            self.mm = None
        if self.fd is not None:
            try:
                os.close(self.fd)
            except Exception:
                pass
            self.fd = None
        self.hdr = None

    def is_process_alive(self, pid: int) -> bool:
        if pid <= 0:
            return False
        try:
            os.kill(pid, 0)
            proc_status = f"/proc/{pid}/status"
            if os.path.exists(proc_status):
                with open(proc_status, "r") as f:
                    for line in f:
                        if line.startswith("State:"):
                            if "Z" in line:  # Zombie process
                                return False
                            break
            return True
        except OSError:
            return False

    def update_heartbeat(self):
        if self._ensure_open() and self.hdr:
            self.hdr.serverHeartbeat = int(time.time() * 1000)

    def get_active_instances(self) -> List[Dict[str, Any]]:
        if not self._ensure_open() or not self.hdr:
            return []

        active_list = []
        for i in range(MAX_SLOTS):
            slot = self.hdr.slots[i]
            if slot.active and slot.magic == MAGIC_VALID:
                # Check if host process died
                if not self.is_process_alive(slot.pid):
                    slot.active = 0
                    slot.magic = 0
                    continue

                params = []
                for p_idx in range(min(slot.paramCount, MAX_PARAMS)):
                    p = slot.params[p_idx]
                    p_name = p.name.decode("utf-8", errors="ignore").rstrip("\x00")
                    p_mod = p.module.decode("utf-8", errors="ignore").rstrip("\x00")
                    p_unit = p.unit.decode("utf-8", errors="ignore").rstrip("\x00")
                    p_fmt = p.formattedValue.decode("utf-8", errors="ignore").rstrip("\x00")
                    if not p_fmt:
                        p_fmt = f"{p.currentValue:.2f} {p_unit}".strip()

                    params.append({
                        "index": p_idx,
                        "id": int(p.id),
                        "name": p_name,
                        "module": p_mod,
                        "unit": p_unit,
                        "min": float(p.minVal),
                        "max": float(p.maxVal),
                        "default": float(p.defVal),
                        "flags": int(p.flags),
                        "value": round(float(p.currentValue), 4),
                        "formatted": p_fmt
                    })

                title = slot.pluginTitle.decode("utf-8", errors="ignore").rstrip("\x00")
                model = slot.modelCode.decode("utf-8", errors="ignore").rstrip("\x00")
                host = slot.hostName.decode("utf-8", errors="ignore").rstrip("\x00")

                active_list.append({
                    "slotIndex": i,
                    "instanceId": int(slot.instanceId),
                    "pid": int(slot.pid),
                    "moduleIndex": int(slot.moduleIndex),
                    "title": title,
                    "modelCode": model,
                    "hostName": host,
                    "sampleRate": float(slot.sampleRate),
                    "blockSize": int(slot.blockSize),
                    "latencySamples": int(slot.latencySamples),
                    "updateSeq": int(slot.updateSeq),
                    "lastTimestampNs": int(slot.lastTimestampNs),
                    "meters": {
                        "peakInL": round(float(slot.peakInL), 4),
                        "peakInR": round(float(slot.peakInR), 4),
                        "peakOutL": round(float(slot.peakOutL), 4),
                        "peakOutR": round(float(slot.peakOutR), 4),
                        "gainReductionDb": round(float(slot.gainReductionDb), 2),
                        "vuL": round(float(slot.vuL), 1),
                        "vuR": round(float(slot.vuR), 1),
                        "ppmL": round(float(slot.ppmL), 1),
                        "ppmR": round(float(slot.ppmR), 1),
                        "correlation": round(float(slot.correlation), 3),
                        "isLocked": bool(slot.isLocked)
                    },
                    "paramCount": len(params),
                    "parameters": params
                })

        return active_list

    def send_parameter_command(self, instance_id: int, param_id: int, target_value: float) -> bool:
        if not self._ensure_open() or not self.hdr:
            return False

        for i in range(MAX_SLOTS):
            slot = self.hdr.slots[i]
            if slot.active and slot.magic == MAGIC_VALID and slot.instanceId == instance_id:
                # Push command to ring buffer
                q = slot.commands
                w_seq = q.writeSeq
                idx = w_seq % MAX_CMD_QUEUE
                q.entries[idx].paramId = param_id
                q.entries[idx].targetValue = target_value
                q.writeSeq = w_seq + 1

                # Update the cached parameter value in SHM directly
                for p_idx in range(min(slot.paramCount, MAX_PARAMS)):
                    if slot.params[p_idx].id == param_id:
                        slot.params[p_idx].currentValue = target_value
                        slot.updateSeq += 1
                        break
                return True

        return False
