#!/usr/bin/env python3
"""
Ward-Beck Systems (WBSps.ca) - Module Hardware & Schematic Catalog
=================================================================
Technical specifications, hardware descriptions, and circuit diagrams
for all 10 Ward-Beck console modules.
"""

MODULE_CATALOG = [
    {
        "index": 0,
        "code": "M404",
        "title": "M404 / M464 Cutoff Filter",
        "category": "Filters",
        "description": "18 dB/oct cascaded active filters with Hammond transformer core saturation",
        "circuitSummary": "Three-pole cascaded Sallen-Key LC network with selectable cutoff corners. Features input buffer, high-pass stage, low-pass stage, and mu-metal shielded output transformer.",
        "nodes": [
            {"id": "in", "label": "Balanced In", "type": "input", "x": 50, "y": 80},
            {"id": "t1", "label": "T1 Input Xfmr", "type": "transformer", "x": 160, "y": 80},
            {"id": "hpf", "label": "18dB/oct HPF", "type": "filter", "x": 300, "y": 80},
            {"id": "lpf", "label": "18dB/oct LPF", "type": "filter", "x": 450, "y": 80},
            {"id": "iron", "label": "Iron Saturation", "type": "nonlinear", "x": 590, "y": 80},
            {"id": "out", "label": "Console Out", "type": "output", "x": 710, "y": 80}
        ],
        "wires": [
            {"from": "in", "to": "t1"},
            {"from": "t1", "to": "hpf"},
            {"from": "hpf", "to": "lpf"},
            {"from": "lpf", "to": "iron"},
            {"from": "iron", "to": "out"}
        ]
    },
    {
        "index": 1,
        "code": "M402",
        "title": "M402 Stepped Equalizer",
        "category": "Equalizers",
        "description": "Stepped inductor-based console EQ with Daven fluted knobs and 60 Hz hum notch",
        "circuitSummary": "Discrete multi-tap toroid inductors with polystyrene capacitors switched via Daven collet rotary steps. Includes switchable 60 Hz twin-T active notch.",
        "nodes": [
            {"id": "in", "label": "Balanced In", "type": "input", "x": 50, "y": 80},
            {"id": "notch", "label": "60Hz Twin-T", "type": "filter", "x": 170, "y": 80},
            {"id": "lf", "label": "LF Inductor Tank", "type": "inductor", "x": 300, "y": 80},
            {"id": "mf", "label": "MF Inductor Tank", "type": "inductor", "x": 450, "y": 80},
            {"id": "hf", "label": "HF Inductor Tank", "type": "inductor", "x": 590, "y": 80},
            {"id": "out", "label": "Balanced Out", "type": "output", "x": 710, "y": 80}
        ],
        "wires": [
            {"from": "in", "to": "notch"},
            {"from": "notch", "to": "lf"},
            {"from": "lf", "to": "mf"},
            {"from": "mf", "to": "hf"},
            {"from": "hf", "to": "out"}
        ]
    },
    {
        "index": 2,
        "code": "M462A",
        "title": "M462A Channel Equalizer",
        "category": "Equalizers",
        "description": "Dual-band broadcast console channel equalizer with shelf/bell mode switches",
        "circuitSummary": "Ward-Beck broadcast channel strip EQ providing high and low active Baxandall curves switchable between shelving and resonant bell shapes with transformer isolation.",
        "nodes": [
            {"id": "in", "label": "Line In", "type": "input", "x": 60, "y": 80},
            {"id": "in_amp", "label": "Discrete Buffer", "type": "amp", "x": 190, "y": 80},
            {"id": "lf_sec", "label": "LF Active Shelf/Bell", "type": "filter", "x": 350, "y": 80},
            {"id": "hf_sec", "label": "HF Active Shelf/Bell", "type": "filter", "x": 520, "y": 80},
            {"id": "out", "label": "Insert Send", "type": "output", "x": 690, "y": 80}
        ],
        "wires": [
            {"from": "in", "to": "in_amp"},
            {"from": "in_amp", "to": "lf_sec"},
            {"from": "lf_sec", "to": "hf_sec"},
            {"from": "hf_sec", "to": "out"}
        ]
    },
    {
        "index": 3,
        "code": "M462B",
        "title": "M462B Parametric Equalizer",
        "category": "Equalizers",
        "description": "4-Band fully parametric equalizer with state-variable active filter topologies",
        "circuitSummary": "Precision state-variable active topology with independent frequency, Q, and cut/boost on 4 overlapping bands with constant-Q bandwidth preservation.",
        "nodes": [
            {"id": "in", "label": "Balanced In", "type": "input", "x": 50, "y": 80},
            {"id": "b1", "label": "Band 1 SVF (LF)", "type": "filter", "x": 160, "y": 80},
            {"id": "b2", "label": "Band 2 SVF (LMF)", "type": "filter", "x": 300, "y": 80},
            {"id": "b3", "label": "Band 3 SVF (HMF)", "type": "filter", "x": 450, "y": 80},
            {"id": "b4", "label": "Band 4 SVF (HF)", "type": "filter", "x": 590, "y": 80},
            {"id": "out", "label": "Clean Output", "type": "output", "x": 710, "y": 80}
        ],
        "wires": [
            {"from": "in", "to": "b1"},
            {"from": "b1", "to": "b2"},
            {"from": "b2", "to": "b3"},
            {"from": "b3", "to": "b4"},
            {"from": "b4", "to": "out"}
        ]
    },
    {
        "index": 4,
        "code": "M522B",
        "title": "M522B ST Broadcast EQ",
        "category": "Equalizers",
        "description": "Stereo broadcast mastering equalizer with ultra-low phase distortion",
        "circuitSummary": "Master control room stereo equalizer with ganged precision rotary potentiometers, high-voltage dual-rail discrete op-amps, and transparent phase coherence.",
        "nodes": [
            {"id": "in_l", "label": "Stereo In (L/R)", "type": "input", "x": 60, "y": 80},
            {"id": "matched", "label": "Matched Dual Buffer", "type": "amp", "x": 210, "y": 80},
            {"id": "st_eq", "label": "Stereo 4-Band Core", "type": "filter", "x": 410, "y": 80},
            {"id": "line_drv", "label": "Class-A Driver", "type": "amp", "x": 590, "y": 80},
            {"id": "out_l", "label": "Stereo Bus Out", "type": "output", "x": 710, "y": 80}
        ],
        "wires": [
            {"from": "in_l", "to": "matched"},
            {"from": "matched", "to": "st_eq"},
            {"from": "st_eq", "to": "line_drv"},
            {"from": "line_drv", "to": "out_l"}
        ]
    },
    {
        "index": 5,
        "code": "M406",
        "title": "M406 PWM Compressor",
        "category": "Dynamics",
        "description": "100 kHz pulse-width modulation chopper shunt gain cell with CA3080 OTA",
        "circuitSummary": "Classic broadcast dynamics processor utilizing 100 kHz triangle carrier slicing and Intersil CA3080 OTA variable transconductance for ultra-fast, coloration-free transparent leveling.",
        "nodes": [
            {"id": "in", "label": "Audio In", "type": "input", "x": 50, "y": 50},
            {"id": "sidechain", "label": "Sidechain Detector", "type": "detector", "x": 200, "y": 120},
            {"id": "carrier", "label": "100kHz Carrier Gen", "type": "oscillator", "x": 350, "y": 120},
            {"id": "chopper", "label": "PWM Chopper Shunt", "type": "vca", "x": 350, "y": 50},
            {"id": "filter_100k", "label": "Carrier Trap Filter", "type": "filter", "x": 520, "y": 50},
            {"id": "out", "label": "Comp Out", "type": "output", "x": 690, "y": 50}
        ],
        "wires": [
            {"from": "in", "to": "chopper"},
            {"from": "in", "to": "sidechain"},
            {"from": "sidechain", "to": "carrier"},
            {"from": "carrier", "to": "chopper"},
            {"from": "chopper", "to": "filter_100k"},
            {"from": "filter_100k", "to": "out"}
        ]
    },
    {
        "index": 6,
        "code": "M480",
        "title": "M480 Broadcast Limiter",
        "category": "Dynamics",
        "description": "High-speed peak limiter with inter-sample peak protection & broadcast clipping",
        "circuitSummary": "Ultra-fast broadcast peak limiter with 50 microsecond attack time, soft-knee FET clamping, and diode saturation brickwall broadcast protection.",
        "nodes": [
            {"id": "in", "label": "Program In", "type": "input", "x": 50, "y": 80},
            {"id": "peak_det", "label": "Fast Peak Detector (50us)", "type": "detector", "x": 220, "y": 80},
            {"id": "fet_atten", "label": "Matched JFET Attenuator", "type": "vca", "x": 400, "y": 80},
            {"id": "soft_clip", "label": "Diode Soft Clipper", "type": "nonlinear", "x": 560, "y": 80},
            {"id": "out", "label": "TX Transmitter Feed", "type": "output", "x": 710, "y": 80}
        ],
        "wires": [
            {"from": "in", "to": "peak_det"},
            {"from": "peak_det", "to": "fet_atten"},
            {"from": "fet_atten", "to": "soft_clip"},
            {"from": "soft_clip", "to": "out"}
        ]
    },
    {
        "index": 7,
        "code": "4-141",
        "title": "4-141 Power Summing Amp",
        "category": "Console Utility",
        "description": "Virtual-earth bus summing amplifier with Hammond mu-metal transformer",
        "circuitSummary": "Console summing junction amplifier using discrete transistors in an inverting virtual-earth configuration, providing > 80 dB crosstalk rejection and +28 dBu headroom.",
        "nodes": [
            {"id": "bus_in", "label": "32-Ch Bus In", "type": "input", "x": 50, "y": 80},
            {"id": "vearth", "label": "Virtual-Earth Junction", "type": "summing", "x": 220, "y": 80},
            {"id": "discrete_op", "label": "Discrete Op-Amp Core", "type": "amp", "x": 400, "y": 80},
            {"id": "xfmr", "label": "Hammond Mu-Metal Xfmr", "type": "transformer", "x": 570, "y": 80},
            {"id": "out", "label": "Master Stereo Bus", "type": "output", "x": 710, "y": 80}
        ],
        "wires": [
            {"from": "bus_in", "to": "vearth"},
            {"from": "vearth", "to": "discrete_op"},
            {"from": "discrete_op", "to": "xfmr"},
            {"from": "xfmr", "to": "out"}
        ]
    },
    {
        "index": 8,
        "code": "POD22",
        "title": "POD22 Stereo Loudness Meter",
        "category": "Metering",
        "description": "57-segment precision LED bargraph with dual VU/PPM and phase correlation",
        "circuitSummary": "Broadcast standard monitoring unit with simultaneous true-VU (300ms) and PPM (5ms) ballistics, peak overload sticky hold, and 7-segment phase correlation meter.",
        "nodes": [
            {"id": "in", "label": "Stereo In (L/R)", "type": "input", "x": 50, "y": 80},
            {"id": "ballistics", "label": "Dual Ballistics Engine", "type": "detector", "x": 220, "y": 80},
            {"id": "phase", "label": "Vector Correlation Det", "type": "detector", "x": 390, "y": 80},
            {"id": "led_driver", "label": "57-Segment LED Ladder", "type": "display", "x": 560, "y": 80},
            {"id": "out", "label": "Direct Thru", "type": "output", "x": 710, "y": 80}
        ],
        "wires": [
            {"from": "in", "to": "ballistics"},
            {"from": "ballistics", "to": "phase"},
            {"from": "phase", "to": "led_driver"},
            {"from": "led_driver", "to": "out"}
        ]
    },
    {
        "index": 9,
        "code": "STRIP",
        "title": "Master Channel Strip",
        "category": "Channel Strip",
        "description": "Complete Ward-Beck Console Strip: Input -> Filter -> Parametric EQ -> PWM Compressor -> Output Amp",
        "circuitSummary": "Full console channel module routing audio through the M404 active filters, M462B 4-band parametric equalizer, and M406 PWM chopper dynamics section into the 4-141 output amplifier.",
        "nodes": [
            {"id": "mic_in", "label": "Mic/Line In", "type": "input", "x": 40, "y": 80},
            {"id": "flt", "label": "M404 Cutoff Filter", "type": "filter", "x": 170, "y": 80},
            {"id": "eq", "label": "M462B Parametric EQ", "type": "filter", "x": 330, "y": 80},
            {"id": "comp", "label": "M406 PWM Compressor", "type": "vca", "x": 490, "y": 80},
            {"id": "fader", "label": "Console Fader & Out", "type": "amp", "x": 640, "y": 80},
            {"id": "out", "label": "Bus Send", "type": "output", "x": 730, "y": 80}
        ],
        "wires": [
            {"from": "mic_in", "to": "flt"},
            {"from": "flt", "to": "eq"},
            {"from": "eq", "to": "comp"},
            {"from": "comp", "to": "fader"},
            {"from": "fader", "to": "out"}
        ]
    },
    {
        "index": 10,
        "code": "M7880",
        "title": "M7880 Intercom Panel & IFB Station",
        "category": "Communications",
        "description": "10-channel broadcast intercom station with IFB program ducking, call chime, and station speaker resonance",
        "circuitSummary": "Multi-channel broadcast communications master with discrete mic preamplifier, bandpass presence filter, 10 talk/listen keys with tally lamps, program ducking VCA, and internal speech synthesizer.",
        "nodes": [
            {"id": "mic_in", "label": "Comms Mic", "type": "input", "x": 40, "y": 80},
            {"id": "pre", "label": "Mic Preamp", "type": "amp", "x": 160, "y": 80},
            {"id": "gate", "label": "Noise Gate", "type": "vca", "x": 280, "y": 80},
            {"id": "bp", "label": "Telecom Bandpass", "type": "filter", "x": 410, "y": 80},
            {"id": "duck", "label": "IFB Program Duck", "type": "vca", "x": 540, "y": 80},
            {"id": "spk", "label": "Station Speaker", "type": "amp", "x": 660, "y": 80},
            {"id": "out", "label": "Intercom Bus Out", "type": "output", "x": 760, "y": 80}
        ],
        "wires": [
            {"from": "mic_in", "to": "pre"},
            {"from": "pre", "to": "gate"},
            {"from": "gate", "to": "bp"},
            {"from": "bp", "to": "duck"},
            {"from": "duck", "to": "spk"},
            {"from": "spk", "to": "out"}
        ]
    },
    {
        "index": 19,
        "code": "R257",
        "title": "R257-1 Announce Turret",
        "category": "Communications",
        "description": "Desktop radio announce / talent turret with clickless mic switching, IFB ducking, and POD-6 headphone amplification",
        "circuitSummary": "Desktop announcer control surface communicating via RS422/tally with console utility frames. Features silent optical mic relays, 80Hz rumble filtering, 8-source selection matrix, auto-ducking IFB headphone amplifier, and studio loudspeaker feedback interlock.",
        "nodes": [
            {"id": "mic_in", "label": "Mic In", "type": "input", "x": 40, "y": 80},
            {"id": "pre", "label": "Mic Pre & 80Hz HPF", "type": "filter", "x": 160, "y": 80},
            {"id": "relay", "label": "Optical FET Switch", "type": "vca", "x": 290, "y": 80},
            {"id": "mux", "label": "8x1 Pgm Selector", "type": "filter", "x": 420, "y": 80},
            {"id": "duck", "label": "IFB Ducking VCA", "type": "vca", "x": 550, "y": 80},
            {"id": "pod6", "label": "POD-6 Headset Amp", "type": "amp", "x": 670, "y": 80},
            {"id": "spk_cut", "label": "Speaker Cut Relay", "type": "amp", "x": 670, "y": 140},
            {"id": "out", "label": "Studio Out", "type": "output", "x": 780, "y": 80}
        ],
        "wires": [
            {"from": "mic_in", "to": "pre"},
            {"from": "pre", "to": "relay"},
            {"from": "relay", "to": "out"},
            {"from": "mux", "to": "duck"},
            {"from": "duck", "to": "pod6"},
            {"from": "relay", "to": "spk_cut"}
        ]
    },
    {
        "index": 21,
        "code": "M405D",
        "title": "M405D Extended Range Meter",
        "category": "Metering",
        "description": "Dual movement analog VU and peak program meter with 40-step precision attenuator (-50 to +30 dBm in 2 dB steps)",
        "circuitSummary": "Accommodates audio input levels from -50 dBm to +30 dBm in 2 dB steps using a 40-step stepped range attenuator. Passes signal through an active 4-pole 24 dB/oct Butterworth high-pass filter (250 Hz, >40 dB 60Hz hum rejection). Directly drives ANSI C16.5 VU ballistic movement (300ms) and BS 5428 / BBC PPM movement (10ms attack, 2.8s fall), alongside an isolated 150-ohm headset monitor amplifier.",
        "nodes": [
            {"id": "in_sel", "label": "Rear A/B / Front PJ339A", "type": "input", "x": 40, "y": 80},
            {"id": "pad", "label": "Range Pad (-50..+30 dBm)", "type": "filter", "x": 180, "y": 80},
            {"id": "hpf", "label": "Active HPF 250Hz 24dB/oct", "type": "filter", "x": 330, "y": 80},
            {"id": "vu", "label": "ANSI C16.5 VU Movement", "type": "amp", "x": 490, "y": 50},
            {"id": "ppm", "label": "BS 5428 PPM Movement", "type": "amp", "x": 490, "y": 110},
            {"id": "hdst", "label": "150Ω Monitor Amp", "type": "output", "x": 650, "y": 80}
        ],
        "wires": [
            {"from": "in_sel", "to": "pad"},
            {"from": "pad", "to": "hpf"},
            {"from": "hpf", "to": "vu"},
            {"from": "hpf", "to": "ppm"},
            {"from": "hpf", "to": "hdst"}
        ]
    }
]

def get_module_by_index(index: int):
    for m in MODULE_CATALOG:
        if m["index"] == index:
            return m
    return MODULE_CATALOG[0]
