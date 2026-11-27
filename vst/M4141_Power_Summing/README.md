# Ward-Beck Systems 4-141 Power Summing Amplifier & Bus Matrix VST/AU Plugin

**Hardware Unit:** Ward-Beck Systems 4-141 Summing Amplifier (Drawing `B 4-141-02-001`, ca. 1974)  
**Format:** VST3, AU, AAX (C++20 / JUCE 7)  
**Core Shared Engine:** [`wbs_core`](file:///home/anthony/Documents/GitProjects/WBSps.ca/2030.env/vst/core/README.md)

---

## Technical Specifications
- **Virtual-Earth Summing Bus:** Emulates dynamic noise gain and bandwidth variation across $8, 16, 24,$ and $32$ channel configurations.
- **Power Rail Sag Engine:** Models central DC power supply droop on $\pm15\text{V}, \pm22\text{V},$ or $\pm25\text{V}$ rails during multi-track bass transients, producing natural "analog glue."
- **Motherboard Capacitive Crosstalk:** $+6\text{ dB/octave}$ inter-trace high-frequency stereo coupling.
- **Output Iron Driver:** Models custom Ward-Beck line output transformer saturation.
