# Ward-Beck Systems VST Core Engine (`wbs_core`)

The **WBS VST Core Engine** is the high-performance, real-time shared DSP framework utilized by all Ward-Beck Systems VST3, AU, and AAX audio plugins.

---

## 1. Core Principles & Real-Time Safety

1. **Zero Heap Allocation on Audio Thread:** All buffer vectors, oversampler FIR states, and parameter interpolation queues are statically allocated during `prepareToPlay()`.
2. **Denormal Protection:** Managed via `ScopedDenormalFlags` enforcing Flush-To-Zero (FTZ) and Denormals-Are-Zero (DAZ) at the start of every render buffer.
3. **SIMD Vector Alignment:** Buffers and coefficient arrays are 64-byte aligned for AVX2 / AVX-512 / ARM NEON vector instructions.
4. **Block Slicing:** Continuous parameter transitions are divided into 64-sample inner slices (`kInnerSliceSize`) with single-pole exponential smoothing, eliminating zipper noise while maintaining low CPU load.

---

## 2. Shared Engine Components

- **`EngineTypes.hpp`:** Fundamental types, `AudioBlock` view, denormal scope guard, and topology enumerations.
- **`OversamplingEngine.hpp`:** Multi-stage polyphase half-band FIR upsampler and downsampler ($1\times, 2\times, 4\times, 8\times$). Linear phase with exact group-delay latency reporting.
- **`ParameterEngine.hpp`:** Sample-accurate parameter smoother with single-pole lowpass dynamics ($\tau = 5\text{ ms} - 20\text{ ms}$).
- **`NonLinearCore.hpp`:** Jensen/WBS 80-series iron transformer core saturation, low-frequency flux hysteresis, and asymmetric bipolar transistor clipping.
- **`StateVariableCore.hpp`:** Zero-Delay Feedback (ZDF) Kerwin-Huelsman-Newcomb (KHN) 4-126 state-variable filter core. Unconditionally stable under fast automation sweeps.
- **`PwmChopperCore.hpp`:** Rodger Beck 1968 Pulse-Width Modulation chopper engine ($100\text{ kHz}$ linear ramp, comparator slicer, active reconstruction filter, Eco-VCA option).
- **`PowerSummingEngine.hpp`:** 4-141 virtual-earth bus summing amplifier, console power rail sag ($\pm15\text{V}/\pm22\text{V}/\pm25\text{V}$), and backplane capacitive crosstalk.
- **`SharedPluginFrame.hpp` / `SharedPluginFrame.cpp`:** Abstract base class unifying DAW host lifecycle, oversampling slicing, latency reporting, and parameter dispatch.
