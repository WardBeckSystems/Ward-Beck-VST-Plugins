#pragma once

#include "GuiTypes.hpp"

namespace wbs::gui {

inline CircuitDiagramModel getCircuitDiagramForModule(uint32_t moduleIndex) {
    CircuitDiagramModel d;

    switch (moduleIndex) {
        case 0: // M404 / M464 Filter
            d.modelCode = "M404";
            d.circuitTitle = "Ward-Beck M404/M464 Cutoff Filter Circuit";
            d.theoreticalExplanation =
                "Balanced audio drives a 600-ohm:10k-ohm Jensen transformer for iron saturation. "
                "The signal passes through cascaded 18 dB/oct (3rd-order) active filters: a Butterworth "
                "HPF (2nd-order active + 1st-order passive pole) and a Bessel linear-phase LPF, with zero phase distortion.";
            d.nodes = {
                { "IN",   "Jensen In",   "600:10k Iron",  { 20, 20, 90, 48 }, true, Palette::CopperWire },
                { "HPF",  "HPF 18dB/o",  "Butterworth",   { 130, 20, 100, 48 }, true, Palette::CircuitBorder },
                { "LPF",  "LPF 18dB/o",  "Bessel Phase",  { 250, 20, 100, 48 }, true, Palette::CircuitBorder },
                { "IRON", "Iron Core",   "80-Series Sat", { 370, 20, 90, 48 }, true, Palette::CopperWire },
                { "OUT",  "Line Out",    "+28 dBu Driver",{ 480, 20, 90, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "HPF", "Input Drive" },
                { "HPF", "LPF", "High-Pass Sig" },
                { "LPF", "IRON", "Band-Limited" },
                { "IRON", "OUT", "Harmonic Iron" }
            };
            break;

        case 1: // M402 Stepped EQ
            d.modelCode = "M402";
            d.circuitTitle = "Ward-Beck M402 Stepped Inductor EQ Circuit";
            d.theoreticalExplanation =
                "Classic 1968 Rodger Beck discrete passive L-C tank equalizer. Precision tapped toroidal inductors "
                "provide stepped musical resonance, preceded by a Twin-T 60/120 Hz hum notch, terminating into a single-ended Class-A amp.";
            d.nodes = {
                { "IN",    "Line In",     "Transformer",   { 15, 20, 85, 48 }, true, Palette::CopperWire },
                { "NOTCH", "Hum Notch",   "60/120Hz Twin-T",{ 115, 20, 95, 48 }, true, Palette::CircuitBorder },
                { "LF",    "LF Inductor", "50/100/200Hz L-C",{ 225, 12, 105, 36 }, true, Palette::TextGold },
                { "MID",   "Mid Tank",    "0.7k-5k Ferrite", { 225, 52, 105, 36 }, true, Palette::TextGold },
                { "HF",    "HF Stepped",  "7k/10k/15k Shelf",{ 345, 20, 100, 48 }, true, Palette::TextGold },
                { "OUT",   "Class-A Out", "Daven Output",   { 465, 20, 100, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "NOTCH", "Balanced" },
                { "NOTCH", "LF", "Hum Reject" },
                { "NOTCH", "MID", "Parallel Tank" },
                { "LF", "HF", "Summed Bands" },
                { "MID", "HF", "Presence Feed" },
                { "HF", "OUT", "Class-A Amp" }
            };
            break;

        case 2: // M462A Channel EQ
            d.modelCode = "M462A";
            d.circuitTitle = "Ward-Beck M462A 3-Band Broadcast Channel EQ";
            d.theoreticalExplanation =
                "Broadcast console channel strip EQ. Features selectable 50/150 Hz LF and 3k/10k HF Baxandall shelving filters, "
                "paired with a continuous Kerwin-Huelsman-Newcomb (KHN) state-variable bandpass filter (200 Hz - 7 kHz, Q 0.6 - 2.5).";
            d.nodes = {
                { "IN",  "Active In",   "Diff Amp",       { 20, 20, 90, 48 }, true, Palette::CircuitBorder },
                { "LF",  "Baxandall LF","50 / 150 Hz",    { 130, 20, 100, 48 }, true, Palette::TextGold },
                { "MID", "KHN Swept",   "200Hz-7kHz Q",   { 250, 20, 110, 48 }, true, Palette::CircuitHighlight },
                { "HF",  "Baxandall HF","3k / 10k Hz",    { 380, 20, 100, 48 }, true, Palette::TextGold },
                { "OUT", "Op-Amp Out",  "Discrete Driver",{ 500, 20, 90, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "LF", "Audio In" },
                { "LF", "MID", "LF Shaped" },
                { "MID", "HF", "Mid Peak" },
                { "HF", "OUT", "Summed" }
            };
            break;

        case 3: // M462B Parametric EQ
            d.modelCode = "M462B";
            d.circuitTitle = "Ward-Beck M462B 4-Band Fully Parametric Console EQ";
            d.theoreticalExplanation =
                "Flagship 4-band Zero-Delay Feedback (ZDF) state-variable equalizer. Continuous frequency, gain, and Q control "
                "on LMF and HMF, with switchable bell/shelf on LF and HF. Powered by dynamic console power rail voltage modeling (±15V / ±22V / ±25V).";
            d.nodes = {
                { "IN",  "Line In",     "Transformer",   { 15, 20, 80, 48 }, true, Palette::CopperWire },
                { "LF",  "LF Param",    "30-400Hz Sh/Bl",{ 105, 20, 95, 48 }, true, Palette::TextGold },
                { "LMF", "LMF Param",   "100-1600Hz Q",  { 210, 20, 95, 48 }, true, Palette::TextGold },
                { "HMF", "HMF Param",   "800-12800Hz Q", { 315, 20, 95, 48 }, true, Palette::TextGold },
                { "HF",  "HF Param",    "1.5k-18kHz Sh/Bl",{ 420, 20, 95, 48 }, true, Palette::TextGold },
                { "OUT", "Rail Out",    "±15/22/25V PSU", { 525, 20, 85, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "LF", "" },
                { "LF", "LMF", "" },
                { "LMF", "HMF", "" },
                { "HMF", "HF", "" },
                { "HF", "OUT", "Rail Clip" }
            };
            break;

        case 4: // M522B ST Broadcast EQ
            d.modelCode = "M522B";
            d.circuitTitle = "Ward-Beck M522B ST-Series High-Headroom Console EQ";
            d.theoreticalExplanation =
                "ST-Series high-headroom broadcast equalizer (+28 dBu output capability). Cascaded 18 dB/oct Butterworth high-pass cutoff "
                "filter precedes four precision swept EQ bands with dual-Q switching, driving high-speed discrete Bi-FET op-amps.";
            d.nodes = {
                { "IN",   "Bi-FET In",   "High-Z Buffer",  { 15, 20, 85, 48 }, true, Palette::CircuitBorder },
                { "HPF",  "18dB/o HPF",  "Butterworth",    { 110, 20, 95, 48 }, true, Palette::CircuitBorder },
                { "LF",   "LF Band",     "40-500Hz",       { 215, 12, 90, 36 }, true, Palette::TextGold },
                { "MF1",  "MF1 Swept",   "150-2500Hz",     { 215, 52, 90, 36 }, true, Palette::TextGold },
                { "MF2",  "MF2 Swept",   "1k-14kHz",       { 315, 12, 90, 36 }, true, Palette::TextGold },
                { "HF",   "HF Band",     "2k-18kHz",       { 315, 52, 90, 36 }, true, Palette::TextGold },
                { "OUT",  "Bi-FET Out",  "+28 dBu Line",   { 420, 20, 110, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "HPF", "" },
                { "HPF", "LF", "" },
                { "HPF", "MF1", "" },
                { "LF", "MF2", "" },
                { "MF1", "HF", "" },
                { "MF2", "OUT", "Summed" },
                { "HF", "OUT", "" }
            };
            break;

        case 5: // M406 PWM Compressor
            d.modelCode = "M406";
            d.circuitTitle = "Ward-Beck M406 100 kHz PWM Chopper Dynamics Circuit";
            d.theoreticalExplanation =
                "Rodger Beck's revolutionary 1968 Pulse-Width Modulation audio compressor. Audio is chopped at 100 kHz by a high-speed "
                "linear comparator. Modulating the duty-cycle shunts signal to ground, delivering distortion-free, optical-smooth compression.";
            d.nodes = {
                { "IN",     "Line In",       "Transformer In", { 15, 20, 85, 48 }, true, Palette::CopperWire },
                { "SIDE",   "Detector",      "Attack/Release", { 115, 52, 100, 36 }, true, Palette::CircuitBorder },
                { "SAW",    "100kHz Saw",    "Ramp Gen",       { 115, 12, 100, 36 }, true, Palette::TextGold },
                { "CHOP",   "PWM Chopper",   "JFET Modulator", { 230, 20, 110, 48 }, true, Palette::CircuitHighlight },
                { "RECON",  "LC Low-Pass",   "100kHz Sieve",   { 355, 20, 105, 48 }, true, Palette::CircuitBorder },
                { "MAKEUP", "Class-A Makeup","+24 dB Gain",    { 475, 20, 95, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "CHOP", "Audio Stream" },
                { "IN", "SIDE", "Sidechain Pickoff" },
                { "SIDE", "CHOP", "Modulation Voltage" },
                { "SAW", "CHOP", "100 kHz Carrier" },
                { "CHOP", "RECON", "Chopped Audio" },
                { "RECON", "MAKEUP", "Demodulated Audio" }
            };
            break;

        case 6: // M480 Broadcast Limiter
            d.modelCode = "M480";
            d.circuitTitle = "Ward-Beck M480 Broadcast Limiter & FM Pre-Emphasis Circuit";
            d.theoreticalExplanation =
                "High-speed broadcast protection peak limiter. Incorporates FM transmission 50µs/75µs pre-emphasis curve filters "
                "and dual-time constant automatic recovery: fast 50µs peak clamping combined with slow 500ms program density leveler.";
            d.nodes = {
                { "IN",     "Line In",       "Transformer In", { 15, 20, 85, 48 }, true, Palette::CopperWire },
                { "PRE",    "FM Pre-Emph",   "50 / 75 µs Curve",{ 115, 20, 100, 48 }, true, Palette::TextGold },
                { "DUAL",   "Dual Release",  "Fast/Slow Tank", { 230, 20, 110, 48 }, true, Palette::CircuitHighlight },
                { "ZENER",  "Zener Diode",   "Brickwall Clamp",{ 355, 20, 105, 48 }, true, Palette::LedAmber },
                { "OUT",    "Line Driver",   "+24 dBu FM Feed",{ 475, 20, 95, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "PRE", "Audio In" },
                { "PRE", "DUAL", "High Boost" },
                { "DUAL", "ZENER", "Gain Controlled" },
                { "ZENER", "OUT", "Peak Limited" }
            };
            break;

        case 7: // M4141 Power Summing
            d.modelCode = "M4141";
            d.circuitTitle = "Ward-Beck 4-141 Virtual-Earth Console Summing Matrix";
            d.theoreticalExplanation =
                "Simulates the physical backplane of the Ward-Beck 4-141 virtual-earth summing amplifier. "
                "Emulates dynamic power rail sag under intense multi-track summing loads (8-32 channels) and capacitive inter-trace crosstalk.";
            d.nodes = {
                { "IN",     "Bus Feeds",     "8-32 Channels",  { 15, 20, 95, 48 }, true, Palette::CircuitBorder },
                { "CROSST", "Crosstalk",     "Backplane Matrix",{ 125, 20, 105, 48 }, true, Palette::TextGold },
                { "SUM",    "Virtual Earth", "4-141 Sum Node", { 245, 20, 110, 48 }, true, Palette::CircuitHighlight },
                { "PSU",    "Rail Sag",      "PSU Reservoir",  { 370, 20, 100, 48 }, true, Palette::LedAmber },
                { "OUT",    "Summing Iron",  "+28 dBu Output", { 485, 20, 100, 48 }, true, Palette::CopperWire }
            };
            d.wires = {
                { "IN", "CROSST", "Multitrack In" },
                { "CROSST", "SUM", "Coupled Traces" },
                { "SUM", "PSU", "Current Demand" },
                { "PSU", "OUT", "Sagged Output" }
            };
            break;

        case 8: // POD22 Stereo Loudness Meter
            d.modelCode = "POD22";
            d.circuitTitle = "Ward-Beck POD22 Dual Loudness & Correlation Meter";
            d.theoreticalExplanation =
                "Hardware-faithful recreation of Ward-Beck Systems POD22 broadcast display. Full-wave precision rectifiers feed parallel "
                "ballistics filters (ANSI C16.5 VU and IEC Type I/II PPM) with 57 discrete LED segment decoders and 7-segment phase correlation.";
            d.nodes = {
                { "IN",    "Audio In",     "L & R Balanced", { 15, 20, 85, 48 }, true, Palette::CircuitBorder },
                { "RECT",  "Rectifier",    "Full-Wave RMS",  { 115, 20, 95, 48 }, true, Palette::CircuitBorder },
                { "VU",    "VU Ballistics","300ms Averager", { 225, 12, 105, 36 }, true, Palette::LedGreen },
                { "PPM",   "PPM Fast",     "10ms Peak Dot",  { 225, 52, 105, 36 }, true, Palette::LedAmber },
                { "CORR",  "Correlator",   "L*R Phase Mult", { 345, 20, 105, 48 }, true, Palette::CircuitHighlight },
                { "LED57", "57-Seg Ladder","Dual Bargraphs", { 465, 20, 105, 48 }, true, Palette::TextGold }
            };
            d.wires = {
                { "IN", "RECT", "Stereo In" },
                { "RECT", "VU", "VU Drive" },
                { "RECT", "PPM", "PPM Drive" },
                { "IN", "CORR", "L / R Phase" },
                { "VU", "LED57", "Solid Bar" },
                { "PPM", "LED57", "Floating Dot" }
            };
            break;

        case 9: // Master Channel Strip
            d.modelCode = "MASTER";
            d.circuitTitle = "Ward-Beck Master Channel Console Architecture";
            d.theoreticalExplanation =
                "Integrated flagship console strip combining all core circuits: input transformer preamp, M404 cutoff filters, "
                "selectable EQ architecture (M402 / M462A / M462B / M522B), M406 100 kHz PWM chopper dynamics, and Daven master fader.";
            d.nodes = {
                { "PRE",  "Preamp Iron",  "Class-A Drive",   { 10, 20, 85, 48 }, true, Palette::CopperWire },
                { "FILT", "M404 Cutoff",  "HPF / LPF",       { 105, 20, 90, 48 }, true, Palette::CircuitBorder },
                { "EQ",   "Selectable EQ","4 Console Models",{ 205, 20, 105, 48 }, true, Palette::TextGold },
                { "DYN",  "PWM Dynamics", "100kHz Chopper",  { 320, 20, 105, 48 }, true, Palette::CircuitHighlight },
                { "FADER","Master Fader", "Daven Conductive",{ 435, 20, 95, 48 }, true, Palette::CircuitBorder },
                { "OUT",  "Line Driver",  "+28 dBu Balanced",{ 540, 20, 85, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "PRE", "FILT", "Iron Saturated" },
                { "FILT", "EQ", "Cutoff Clean" },
                { "EQ", "DYN", "Routing Order" },
                { "DYN", "FADER", "Compressed" },
                { "FADER", "OUT", "Output" }
            };
            break;

        case 10: // M7880 Intercom Panel & IFB Station
            d.modelCode = "M7880";
            d.circuitTitle = "Ward-Beck MicroCOM M7880 Broadcast Intercom Station";
            d.theoreticalExplanation =
                "Hardware recreation of the iconic Ward-Beck MicroCOM II M7880 10-key broadcast station. Combines speech bandpass filtering, "
                "noise gate expansion, speech leveling compression, automatic IFB program ducking, call alert chime, and station speaker resonance.";
            d.nodes = {
                { "MIC_IN", "Mic Preamp",   "Gain & Sat",     { 10, 20, 85, 48 }, true, Palette::CopperWire },
                { "GATE",   "Noise Gate",   "Expander Slew",  { 105, 20, 90, 48 }, true, Palette::CircuitBorder },
                { "BP_EQ",  "Comms Filter", "300Hz-3.4kHz",   { 205, 20, 95, 48 }, true, Palette::CircuitHighlight },
                { "KEYPAD", "M7880 Matrix", "10 PTT Keys",    { 310, 20, 95, 48 }, true, Palette::TextGold },
                { "IFB",    "IFB Ducker",   "-20dB Auto-Duck",{ 415, 20, 95, 48 }, true, Palette::LedAmber },
                { "SPK",    "Acoustic Cab", "980Hz Resonator",{ 520, 20, 90, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "MIC_IN", "GATE", "Voice Preamp" },
                { "GATE", "BP_EQ", "Rumble Free" },
                { "BP_EQ", "KEYPAD", "Speech Comms" },
                { "KEYPAD", "IFB", "PTT Key Engage" },
                { "IFB", "SPK", "Ducked Cue" }
            };
            break;

        case 11: // M467 Noise Gate & Meter Module
            d.modelCode = "M467";
            d.circuitTitle = "Ward-Beck M467 Noise Gate & Dynamic Expander";
            d.theoreticalExplanation =
                "Solid-state console noise gate featuring differential phase-cancellation FET attenuation, "
                "frequency-selective sidechain keying with continuous HPF, anti-click Fourier cosine attack shaper, "
                "and authentic dual vertical edgewise meters displaying gate attenuation and audio level.";
            d.nodes = {
                { "KEY_HPF", "Sidechain HPF", "20-1000Hz Cutoff", { 15, 20, 95, 48 }, true, Palette::CircuitBorder },
                { "DET",     "FET Slew Det",  "Envelope S-Curve", { 125, 20, 95, 48 }, true, Palette::TextGold },
                { "GATE_VCA","VCA Atten",     "-50dB FET Bridge", { 235, 20, 95, 48 }, true, Palette::CircuitHighlight },
                { "METER_ATT","Atten Meter",  "Edgewise 0..-50dB",{ 345, 12, 95, 36 }, true, Palette::LedAmber },
                { "METER_VU", "Output VU",    "Edgewise Level",   { 345, 52, 95, 36 }, true, Palette::LedGreen },
                { "OUT_AMP", "Line Driver",   "Discrete Driver",  { 455, 20, 90, 48 }, true, Palette::CopperWire }
            };
            d.wires = {
                { "KEY_HPF", "DET", "Filtered Key" },
                { "DET", "GATE_VCA", "Control Voltage" },
                { "GATE_VCA", "METER_ATT", "Gain Reduction" },
                { "GATE_VCA", "OUT_AMP", "Gated Audio" },
                { "OUT_AMP", "METER_VU", "Output Level" }
            };
            break;

        case 12: // XTM-4 Extended Range Test Meter
            d.modelCode = "XTM4";
            d.circuitTitle = "Ward-Beck XTM-4 Extended Range Test Meter Monitor";
            d.theoreticalExplanation =
                "Precision 2RU broadcast test monitor. Dual balanced inputs (CHA, CHB, AES) feed a calibrated precision attenuator "
                "(-60 to +30 dBu), driving dual ANSI C16.5 Simpson VU movements, IEC peak detectors, 9-LED phase correlator, and green VFD.";
            d.nodes = {
                { "IN",     "Line In",       "CHA / CHB / AES",{ 15, 20, 90, 48 }, true, Palette::CircuitBorder },
                { "ATTEN",  "Attenuator",    "-60..+30 dBu",   { 120, 20, 95, 48 }, true, Palette::TextGold },
                { "VU_A",   "VU Needle",     "Simpson ANSI",   { 230, 12, 95, 36 }, true, Palette::CircuitHighlight },
                { "RANGE",  "Range Needle",  "Ext Range ±12",  { 230, 52, 95, 36 }, true, Palette::CircuitHighlight },
                { "PHASE",  "Phase Bar",     "9-LED 0..180°",  { 345, 20, 95, 48 }, true, Palette::LedGreen },
                { "VFD",    "VFD Readout",   "Dot-Matrix VFD", { 460, 20, 95, 48 }, true, Palette::WbsGreen }
            };
            d.wires = {
                { "IN", "ATTEN", "Balanced Test In" },
                { "ATTEN", "VU_A", "Scaled Signal" },
                { "ATTEN", "RANGE", "Range Offset" },
                { "IN", "PHASE", "Stereo Correlation" },
                { "ATTEN", "VFD", "dB Cal Level" }
            };
            break;

        case 13: // XTM 5.1 Precision Surround Test Meter
            d.modelCode = "XTM51";
            d.circuitTitle = "Ward-Beck XTM 5.1 Multichannel Surround Test & Alignment Meter";
            d.theoreticalExplanation =
                "Multichannel 5.1 broadcast surround test instrument. Dedicated stems (L, R, C, LFE, Ls, Rs) pass through a precision calibration pad, "
                "sub-audible HPF, and 120Hz LFE band-limiting filter, driving 6 electromechanical needle movements, pairwise phase correlation, and central VFD supervisory readout.";
            d.nodes = {
                { "IN_51",   "5.1 Bus In",    "L, R, C, LFE, Ls, Rs", { 15, 20, 105, 48 }, true, Palette::CircuitBorder },
                { "CAL_PAD", "Cal Pad",       "-60..+30 dBu",         { 135, 20, 90, 48 }, true, Palette::TextGold },
                { "FRONT",   "Front L/R",     "Dual Needles",         { 240, 6, 90, 36 },  true, Palette::CircuitHighlight },
                { "CENTER",  "Center & LFE",  "Single C + Sub",       { 240, 48, 90, 36 }, true, Palette::CircuitHighlight },
                { "SURR",    "Surrounds",     "Ls & Rs Needles",      { 345, 6, 90, 36 },  true, Palette::CircuitHighlight },
                { "PHASE_M", "Phase Bar",     "9-LED Correlator",     { 345, 48, 90, 36 }, true, Palette::LedGreen },
                { "VFD_51",  "VFD Matrix",    "8-Char Display",       { 450, 20, 95, 48 }, true, Palette::WbsGreen }
            };
            d.wires = {
                { "IN_51", "CAL_PAD", "Multi-Stem Feed" },
                { "CAL_PAD", "FRONT", "L & R Channels" },
                { "CAL_PAD", "CENTER", "C & 120Hz Sub" },
                { "CAL_PAD", "SURR", "Ls & Rs Stems" },
                { "FRONT", "PHASE_M", "Selected Pair" },
                { "CAL_PAD", "VFD_51", "Cal Reference" }
            };
            break;

        case 14: // R6400 Broadcast Crosspoint Matrix Router
            d.modelCode = "R6400";
            d.circuitTitle = "Ward-Beck R6400 Broadcast Audio Crosspoint Matrix Signal Flow";
            d.theoreticalExplanation =
                "Solid-state broadcast routing switcher with 64 balanced differential input receivers, "
                "4,096 electronic CMOS analog crosspoints, anti-click 5ms equal-power S-curve crossfade switching, "
                "and active high-current line drivers with multi-panel TCP/IP, RS-422 and Web Remote arbitration.";
            d.nodes = {
                { "DIFF_IN",  "Diff Receivers", "64x Balanced In",     { 15, 20, 100, 48 }, true, Palette::CircuitBorder },
                { "XPOINT",   "CMOS Matrix",    "4,096 Crosspoint Bus", { 130, 20, 115, 48 }, true, Palette::TextGold },
                { "XFADE",    "S-Curve X-Fade", "5ms Raised-Cosine",    { 260, 20, 110, 48 }, true, Palette::CircuitHighlight },
                { "TRIM",     "Master Trim",    "-24 to +12 dB",        { 385, 20, 95, 48 },  true, Palette::TextGold },
                { "DRV_OUT",  "Line Drivers",   "+28 dBu Low-Z Out",    { 495, 20, 100, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "DIFF_IN", "XPOINT", "64-Chan Source Bus" },
                { "XPOINT", "XFADE", "Selected Crosspoints" },
                { "XFADE", "TRIM", "Click-Free Audio" },
                { "TRIM", "DRV_OUT", "Calibrated Output" }
            };
            break;

        case 19: // R257-1 Announce Turret & POD-6
            d.modelCode = "R257";
            d.circuitTitle = "Ward-Beck R257-1 Announce Turret & POD-6 Interlock Signal Flow";
            d.theoreticalExplanation =
                "The R257-1 Desktop Announce Turret communicates with the console via RS422 or discrete DC tallies. "
                "Features an ultra-quiet microphone preamp with 80 Hz rumble filter, silent optical FET switching (~5ms ramp), "
                "8-source monitor matrix, POD-6 high-current headphone amplifier with IFB talkback ducking (-20 dB), "
                "and an automatic studio loudspeaker feedback interlock (-60 dB cut) whenever the announcer mic is live.";
            d.nodes = {
                { "MIC_IN",   "Mic Pre & HPF",  "80Hz Rumble Cut",      { 15, 20, 95, 48 },  true, Palette::CircuitBorder },
                { "OPT_FET",  "Optical Relay",  "Silent ~5ms Switching",{ 125, 20, 105, 48 }, true, Palette::LedRed },
                { "SRC_MUX",  "8x1 Pgm Matrix", "8 Selectable Inputs",  { 245, 20, 105, 48 }, true, Palette::TextGold },
                { "IFB_DUCK", "IFB Ducking VCA","-20 dB Pgm Ducking",   { 365, 20, 105, 48 }, true, Palette::CircuitHighlight },
                { "POD6_AMP", "POD-6 Headset",  "+24 dBu Low-Z Drive",  { 485, 20, 105, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "MIC_IN", "OPT_FET", "Announcer Mic" },
                { "OPT_FET", "POD6_AMP", "Sidetone Feed" },
                { "SRC_MUX", "IFB_DUCK", "Audition Audio" },
                { "IFB_DUCK", "POD6_AMP", "Ducked Program" }
            };
            break;

        default:
            d.modelCode = "WBS";
            d.circuitTitle = "Ward-Beck Systems Broadcast Audio Signal Path";
            d.theoreticalExplanation = "Ward-Beck discrete analog console architecture.";
            d.nodes = {
                { "IN",  "Audio In",  "Balanced", { 20, 20, 100, 48 }, true, Palette::CircuitBorder },
                { "DSP", "Processing", "Analog",  { 200, 20, 100, 48 }, true, Palette::TextGold },
                { "OUT", "Line Out", "+28 dBu",   { 380, 20, 100, 48 }, true, Palette::LedGreen }
            };
            d.wires = {
                { "IN", "DSP", "Input" },
                { "DSP", "OUT", "Output" }
            };
            break;
    }

    return d;
}

} // namespace wbs::gui
