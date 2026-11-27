# Ward-Beck Systems POD 22 / POD 22A Stereo Loudness & VU Meter

The **POD 22 / POD 22A** VST plugin is a faithful emulation of the Ward-Beck Systems half-rack broadcast loudness, VU, and phase correlation meter.

---

## 1. Key Features

- **57-Segment High-Resolution Stereo Bargraphs:**
  - **Simultaneous VU & PPM Display:** Solid LED bargraph renders ANSI C16.5 / IEC 60268-17 VU response (300 ms integration, 2nd-order critically damped ballistics) while a floating dot displays Peak Program Meter (PPM) readings.
  - **Dual PPM Ballistics:** Configurable via DIP switch 3 between **PPM Type 1** (Nordic / DIN: 5 ms attack, 1.5 s / 24 dB decay) and **PPM Type 2** (BBC / EBU: 10 ms attack, 3.0 s / 24 dB decay).
  - **Peak Hold Indicator:** Holds peaks above nominal for 3.0 seconds (DIP switch 4).
  - **Sticky™ Peak LEDs:** Instantaneous clipping detection holding peaks above $-3\text{ dBFS}$ (or $+21\text{ dBu}$) for 3.0 seconds.
- **7-Segment Phase Correlation Meter:**
  - Real-time Pearson cross-correlation normalized between $-1.0$ (out-of-phase / mono cancellation) and $+1.0$ (coherent mono).
- **Domain & Calibration Modes:**
  - **Digital Domain:** $-54\text{ dBFS}$ to $0\text{ dBFS}$ with switchable $0\text{ VU}$ reference ($-20$, $-18$, $-16$, or $-14\text{ dBFS}$).
  - **Analog Domain:** $-33\text{ dBu}$ to $+24\text{ dBu}$ with $0\text{ VU} = +4\text{ dBu}$.
- **Transparent DSP Utilities:**
  - Zero-latency transparent audio pass-through (`OversamplingRate::None`).
  - Output trim gain ($\pm12\text{ dB}$).
  - Broadcast frame delay ($0 - 100\text{ ms}$).
  - Left / Right phase reversal and mute.
- **Status Annunciators:**
  - Sampling Rate indicators ($32\text{ kHz}, 44.1\text{ kHz}, 48\text{ kHz}, 96\text{ kHz}$).
  - Signal `LOCK` and numeric `ERROR` detection.
