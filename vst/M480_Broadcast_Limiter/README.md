# Ward-Beck Systems M480 Master Broadcast Limiter VST/AU Plugin

**Hardware Unit:** Ward-Beck Systems M480 Dual Channel Limiter (Drawing `1202-01-002`, ca. 1976)  
**Format:** VST3, AU, AAX (C++20 / JUCE 7)  
**Core Shared Engine:** [`wbs_core`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/README.md)

---

## Technical Specifications
- **Peak Attack:** Sub-50 microsecond transient acquisition.
- **Dual Time-Constant Release:** Fast transient release ($30\text{ ms}$) + slow program envelope recovery ($1.5\text{ s}$) to prevent pumping/breathing.
- **FM Pre-Emphasis:** Switchable $50\,\mu\text{s}$ (European) / $75\,\mu\text{s}$ (North American) sidechain pre-emphasis for high-frequency broadcast protection.
- **Zener Diode Clamp:** Discrete hardware-modeled safety clipping for absolute ceiling compliance.
