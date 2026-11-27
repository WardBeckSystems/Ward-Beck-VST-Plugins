import os
import sys
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.enum.shapes import MSO_SHAPE

# 16:9 Widescreen dimensions
SLIDE_WIDTH = Inches(13.333)
SLIDE_HEIGHT = Inches(7.5)

# Color Palette
DARK_BG = RGBColor(0x1a, 0x1a, 0x1c)
DARK_CARD = RGBColor(0x25, 0x27, 0x2a)
PANEL_BORDER = RGBColor(0x3d, 0x41, 0x48)
CREAM = RGBColor(0xec, 0xe6, 0xd2)
WHITE = RGBColor(0xff, 0xff, 0xff)
MUTED = RGBColor(0x9a, 0xa0, 0xa6)
ACCENT_BLUE = RGBColor(0x2a, 0x75, 0xd3)
ACCENT_RED = RGBColor(0xd9, 0x38, 0x3a)
ACCENT_YELLOW = RGBColor(0xf5, 0xa6, 0x23)
ACCENT_GREEN = RGBColor(0x2e, 0xcc, 0x71)

def create_deck(filename):
    prs = Presentation()
    prs.slide_width = SLIDE_WIDTH
    prs.slide_height = SLIDE_HEIGHT
    blank_layout = prs.slide_layouts[6] # blank layout
    return prs, blank_layout

def apply_background(slide):
    # Add dark background rectangle
    bg = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, SLIDE_WIDTH, SLIDE_HEIGHT)
    bg.fill.solid()
    bg.fill.fore_color.rgb = DARK_BG
    bg.line.fill.background()
    return bg

def add_header(slide, title_text, category_text="WARD-BECK SYSTEMS 2030"):
    # Header container
    header_box = slide.shapes.add_textbox(Inches(0.8), Inches(0.5), Inches(11.733), Inches(1.1))
    tf = header_box.text_frame
    tf.word_wrap = True
    tf.margin_left = tf.margin_top = tf.margin_right = tf.margin_bottom = 0
    
    # Category / Brand
    p_cat = tf.paragraphs[0]
    p_cat.text = category_text.upper()
    p_cat.font.name = "Arial"
    p_cat.font.size = Pt(11)
    p_cat.font.bold = True
    p_cat.font.color.rgb = ACCENT_YELLOW
    
    # Slide Title
    p_title = tf.add_paragraph()
    p_title.text = title_text
    p_title.font.name = "Arial"
    p_title.font.size = Pt(24)
    p_title.font.bold = True
    p_title.font.color.rgb = CREAM
    
    # Accent rule
    rule = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(0.8), Inches(1.65), Inches(11.733), Inches(0.02))
    rule.fill.solid()
    rule.fill.fore_color.rgb = PANEL_BORDER
    rule.line.fill.background()

def add_card(slide, left, top, width, height, title, body_bullets, accent_color=ACCENT_BLUE):
    # Card Background
    card = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, left, top, width, height)
    card.fill.solid()
    card.fill.fore_color.rgb = DARK_CARD
    card.line.color.rgb = PANEL_BORDER
    card.line.width = Pt(1.5)
    
    # Accent top border
    accent_bar = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, left, top, width, Inches(0.08))
    accent_bar.fill.solid()
    accent_bar.fill.fore_color.rgb = accent_color
    accent_bar.line.fill.background()
    
    # Text Frame
    tb = slide.shapes.add_textbox(left + Inches(0.25), top + Inches(0.2), width - Inches(0.5), height - Inches(0.3))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.margin_left = tf.margin_top = tf.margin_right = tf.margin_bottom = 0
    
    # Title
    p_title = tf.paragraphs[0]
    p_title.text = title
    p_title.font.name = "Arial"
    p_title.font.size = Pt(15)
    p_title.font.bold = True
    p_title.font.color.rgb = CREAM
    p_title.space_after = Pt(10)
    
    # Bullets
    for bullet in body_bullets:
        p = tf.add_paragraph()
        p.text = "• " + bullet
        p.font.name = "Arial"
        p.font.size = Pt(12)
        p.font.color.rgb = MUTED
        p.space_after = Pt(6)

def add_title_slide(prs, blank_layout, track_label, main_title, subtitle, bullets):
    slide = prs.slides.add_slide(blank_layout)
    apply_background(slide)
    
    # Main Box
    tb = slide.shapes.add_textbox(Inches(1.0), Inches(1.5), Inches(11.333), Inches(4.5))
    tf = tb.text_frame
    tf.word_wrap = True
    
    # Tag
    p_tag = tf.paragraphs[0]
    p_tag.text = track_label.upper()
    p_tag.font.name = "Arial"
    p_tag.font.size = Pt(14)
    p_tag.font.bold = True
    p_tag.font.color.rgb = ACCENT_YELLOW
    p_tag.space_after = Pt(12)
    
    # Title
    p_title = tf.add_paragraph()
    p_title.text = main_title
    p_title.font.name = "Arial"
    p_title.font.size = Pt(36)
    p_title.font.bold = True
    p_title.font.color.rgb = CREAM
    p_title.space_after = Pt(14)
    
    # Subtitle
    p_sub = tf.add_paragraph()
    p_sub.text = subtitle
    p_sub.font.name = "Arial"
    p_sub.font.size = Pt(18)
    p_sub.font.color.rgb = WHITE
    p_sub.space_after = Pt(24)
    
    # Highlights
    for b in bullets:
        p_b = tf.add_paragraph()
        p_b.text = "— " + b
        p_b.font.name = "Arial"
        p_b.font.size = Pt(13)
        p_b.font.color.rgb = MUTED
        p_b.space_after = Pt(4)

# -------------------------------------------------------------
# BUILD PRESENTATION 1: VST PLUGINS & DSP
# -------------------------------------------------------------
def build_deck_track1(output_dir):
    prs, layout = create_deck("track1_vst_plugins_dsp.pptx")
    
    # Slide 1: Title
    add_title_slide(
        prs, layout,
        "Track 1 Technical Proposal",
        "Ward-Beck Systems: VST/AU/AAX Audio Plugins",
        "Digital Modeling of Vintage Broadcast EQ, PWM Dynamics & Channel Strips",
        [
            "Targeting the distinctive 'Canadian Broadcast Sound' developed from 1968 onward",
            "M404 Filter, M462 4-Band State Variable EQ, M406 PWM Compressor, M480 Peak Limiter",
            "Dual-engine architecture: Eco VCA Mode & 8x-Oversampled PWM Chopper Emulation",
            "Cross-platform delivery via C++20 / JUCE for modern digital audio workstations"
        ]
    )
    
    # Slide 2: Market Opportunity & Brand Heritage
    s2 = prs.slides.add_slide(layout)
    apply_background(s2)
    add_header(s2, "The Heritage & Untapped Market Opportunity", "Track 1: Market Analysis")
    add_card(s2, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8), 
             "1. The Vintage Landscape",
             [
                 "Market saturated with Neve, API, SSL, and Helios channel strips.",
                 "Ward-Beck Systems (WBS) remains completely unrepresented in major DAWs.",
                 "Cult reputation among analog aficionados, broadcast engineers, and historians.",
                 "Pioneering discrete transistor circuits and custom iron transformers (Jensen/Hammond)."
             ], ACCENT_BLUE)
    add_card(s2, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8), 
             "2. The Sonic Pedigree",
             [
                 "Installed across CBC, BBC, Pathé-Humphries, and premier broadcast facilities.",
                 "Famous for ultra-clean transient punch, musical inductor/state-variable filters.",
                 "Enormous dynamic headroom (+24 dBu standard broadcast line level).",
                 "Non-linear transformer drive that thickens audio without brittle distortion."
             ], ACCENT_YELLOW)
    add_card(s2, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8), 
             "3. Commercial Viability",
             [
                 "Broad appeal across rock, hip-hop, voiceover, and broadcast post-production.",
                 "Direct integration with WBSps.ca preservation mission and archive.",
                 "Packaging strategy: Unified Master Strip + 3 Standalone Modular Plugins.",
                 "Zero barrier to entry with web-based interactive trials."
             ], ACCENT_GREEN)
             
    # Slide 3: Hardware Lineup
    s3 = prs.slides.add_slide(layout)
    apply_background(s3)
    add_header(s3, "Target Hardware Modules for Digital Emulation", "Track 1: Circuit Audit")
    add_card(s3, Inches(0.8), Inches(2.0), Inches(5.6), Inches(2.3),
             "M404 Active Hi-Lo Filter (1968)",
             [
                 "18 dB/octave (3-pole) active filter with unity-gain flat bypass.",
                 "Cascaded passive RC + dual-FET high-impedance isolation amplifier with feedback.",
                 "Switched precision metal-film resistors maintaining absolute stereo phase coherence."
             ], ACCENT_BLUE)
    add_card(s3, Inches(6.8), Inches(2.0), Inches(5.6), Inches(2.3),
             "M462B 4-Band Parametric EQ (1974)",
             [
                 "Dual-integrator state-variable active filter core (Kerwin-Huelsman-Newcomb KHN).",
                 "Continuous frequency sweeps (20 Hz - 20 kHz), variable Q (0.5 to 3.0), ±15 dB boost/cut.",
                 "Switchable shelf/bell on low and high frequency bands."
             ], ACCENT_YELLOW)
    add_card(s3, Inches(0.8), Inches(4.6), Inches(5.6), Inches(2.3),
             "M406 PWM Chopper Compressor (1968)",
             [
                 "Rodger Beck's discrete pulse-width modulation design with linear ramp comparator.",
                 "Ultra-linear low-ratio compression (2:1 and 3:1) without diode-bridge or FET distortion.",
                 "Variable duty-cycle switching gate (3% to 97%) providing 30 dB of linear compression."
             ], ACCENT_RED)
    add_card(s3, Inches(6.8), Inches(4.6), Inches(5.6), Inches(2.3),
             "M480 / M605 Broadcast Peak Limiter",
             [
                 "Absolute transmitter protection with sub-50 microsecond attack time.",
                 "Dual time-constant automatic program-dependent release: prevents vocal pumping.",
                 "Brickwall ceiling with soft-knee transition and discrete output transformer drive."
             ], ACCENT_GREEN)

    # Slide 3b: Filter & Equalizer Family Comparison (M402 vs M462A vs M462B vs M522)
    s3b = prs.slides.add_slide(layout)
    apply_background(s3b)
    add_header(s3b, "The Filter Lineage: M402 -> M462A/B -> M522 Series", "Track 1: Equalizer Evolution")
    add_card(s3b, Inches(0.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "M402 Series (1968)",
             [
                 "Stepped 'Effects Equalizer':",
                 "  • Discrete rotary switches with click detents.",
                 "  • 5 presence points (0.7, 1, 1.5, 3, 5 kHz).",
                 "  • High/Low stepped shelves.",
                 "  • 60 Hz hum notch filter.",
                 "  • Transient-free cue punch-in switch.",
                 "  • Paired with M404 18 dB/oct filter for telephone bandpass cues."
             ], ACCENT_BLUE)
    add_card(s3b, Inches(3.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "M462A (1974)",
             [
                 "Broadcast Channel Workhorse:",
                 "  • Built on 4-126 state-variable filter board (KHN core).",
                 "  • HF: 1.6–25 kHz continuous shelf.",
                 "  • MF: 400 Hz–6.4 kHz sweep with continuous variable Q.",
                 "  • LF: 25–400 Hz continuous shelf.",
                 "  • Fast tracking with musical warmth."
             ], ACCENT_YELLOW)
    add_card(s3b, Inches(6.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "M462B (1974)",
             [
                 "4-Band Comprehensive Parametric:",
                 "  • 4 fully overlapping continuous sweep bands (100 Hz–12.8 kHz mids).",
                 "  • Continuous variable Q (0.5 to 3.0) on all 4 bands.",
                 "  • Pushbutton Peaking (Bell) vs. Shelving on LF & HF.",
                 "  • Exceeded graphic EQs in flexibility and phase clarity."
             ], ACCENT_GREEN)
    add_card(s3b, Inches(9.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "M522 / M522B (1984)",
             [
                 "ST Stereo Television Consoles:",
                 "  • Built for ST2442 & ST3642 desks.",
                 "  • Massive +/-25V rails (+28 dBu headroom).",
                 "  • M522: 3-band with switched High/Low Q mid.",
                 "  • M522B: 4-band with dual mids, each with independent High/Low Q switches.",
                 "  • Precision stereo-ganged tracking."
             ], ACCENT_RED)

    # Slide 4: Rodger Beck's PWM Chopper Compressor
    s4 = prs.slides.add_slide(layout)
    apply_background(s4)
    add_header(s4, "Deep-Dive: Rodger Beck's PWM Chopper Compressor", "Track 1: DSP Engineering")
    add_card(s4, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "The Problem in 1968",
             [
                 "Early FETs and diode bridges suffered severe non-linearities at low ratios (2:1, 3:1).",
                 "Opto attenuators (LDRs) were too sluggish for broadcast transients.",
                 "Vari-mu tubes required frequent calibration and drifted with temperature.",
                 "Broadcasters required transparent compression on live voice and film dialogue."
             ], ACCENT_RED)
    add_card(s4, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "The PWM Chopper Solution",
             [
                 "High-frequency linear ramp voltage compared with smoothed audio DC control voltage.",
                 "Produces a variable duty cycle pulse from 3% to 97%.",
                 "Electronic switch shunts the audio signal to ground during each pulse.",
                 "Attenuates signal in exact proportion to the pulse duty cycle.",
                 "Active low-pass filter strips out switching pulses, leaving pristine audio."
             ], ACCENT_YELLOW)
    add_card(s4, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Digital Modeling Approach",
             [
                 "Run in an 8x-oversampled processing space (384 kHz).",
                 "Model the high-speed differential comparator and linear ramp generator.",
                 "Recreate the active multi-pole Bessel reconstruction filter.",
                 "Captures authentic transient bite, micro-sidebands, and musical punch."
             ], ACCENT_GREEN)

    # Slide 5: Distortion & 4-141 Power Summing Sounds
    s5_sum = prs.slides.add_slide(layout)
    apply_background(s5_sum)
    add_header(s5_sum, "Distortion & 4-141 Power Summing Sounds", "Track 1: Analog Non-Linearities")
    add_card(s5_sum, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Transformer Iron & Discrete Saturation",
             [
                 "Jensen & Ward-Beck 80-series custom transformers with magnetic hysteresis.",
                 "Frequency-dependent non-linear saturation generating rich 3rd harmonics in bass.",
                 "Discrete 2N3904 / 2N3906 Class-AB transistor buffers generating musical 2nd harmonics.",
                 "Dynamic input drive control allowing everything from +24 dBu clean to driven color."
             ], ACCENT_BLUE)
    add_card(s5_sum, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "WBS 4-141 Virtual-Earth Summing",
             [
                 "Based on Ward-Beck schematic B 4-141-02-001 (Summing Amplifier, Nov 1974).",
                 "Current summation into inverting virtual-earth junction using LM201 & discrete buffers.",
                 "Gentle high-frequency compression and soft-knee rounding under heavy bus load.",
                 "Selectable console frame size: 8, 16, 24, or 32 channels with impedance scaling."
             ], ACCENT_YELLOW)
    add_card(s5_sum, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Power Rail Sag & Bus Crosstalk ('Glue')",
             [
                 "Power Rail Sag: Multitrack transient peaks pull down central ±15V / ±22V supply rails.",
                 "Produces organic dynamic glue and inter-channel transient bonding.",
                 "Motherboard Crosstalk: Capacitive / inductive bus coupling deepens stereo width.",
                 "Transforms sterile digital DAW summation into an authentic analog console experience."
             ], ACCENT_GREEN)

    # Slide 5: Dual DSP Engine & Packaging
    s5 = prs.slides.add_slide(layout)
    apply_background(s5)
    add_header(s5, "Dual DSP Engines & Packaging Strategy", "Track 1: Software Architecture")
    add_card(s5, Inches(0.8), Inches(2.0), Inches(5.6), Inches(4.8),
             "Dual DSP Engine Modes",
             [
                 "Mode A: Eco / Pristine Broadcast Mode",
                 "  • Solves the continuous mathematical VCA transfer function.",
                 "  • Zero latency, minimum CPU overhead (~0.2% per core).",
                 "  • Perfect for 64+ channel session tracking and live broadcast.",
                 "Mode B: Authentic Hardware PWM Mode",
                 "  • 8x polyphase oversampling (384 kHz) with SIMD acceleration.",
                 "  • Discrete chopper switching, transformer core hysteresis, and op-amp drive.",
                 "  • Perfect for mastering, mix bus, and premium vocal stems."
             ], ACCENT_BLUE)
    add_card(s5, Inches(6.8), Inches(2.0), Inches(5.6), Inches(4.8),
             "Packaging Matrix ('All of the Above')",
             [
                 "1. WBS Master Channel Strip:",
                 "  • Unified vintage broadcast console faceplate.",
                 "  • M404 Filter -> M462 EQ -> M406 Comp -> M480 Limiter -> Iron Saturation.",
                 "  • Flexible routing: Pre/Post EQ compressor switch, sidechain filter.",
                 "2. Standalone Modular Plugins:",
                 "  • WBS M462 4-Band Parametric EQ.",
                 "  • WBS M406 PWM Chopper Compressor.",
                 "  • WBS M480 Broadcast Peak Limiter.",
                 "  • Allows mixing and matching across DAW tracks."
             ], ACCENT_YELLOW)

    # Slide 6: Roadmap
    s6 = prs.slides.add_slide(layout)
    apply_background(s6)
    add_header(s6, "Track 1 Milestone Roadmap & Release Gates", "Track 1: Execution Plan")
    add_card(s6, Inches(0.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 1: Schematics",
             [
                 "Nov 15 - Dec 15, 2026",
                 "Collate complete schematics from WBS archive.",
                 "LTspice circuit simulation of M404, M462, and M406.",
                 "Extract transfer functions and component tolerances."
             ], ACCENT_BLUE)
    add_card(s6, Inches(3.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 2: DSP Core",
             [
                 "Dec 15 - Feb 01, 2027",
                 "Implement ZDF State Variable Filters in C++20.",
                 "Implement Eco VCA & 8x PWM Chopper engines.",
                 "Develop transformer hysteresis saturation curves."
             ], ACCENT_YELLOW)
    add_card(s6, Inches(6.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 3: GUI & Wrap",
             [
                 "Feb 01 - Mar 15, 2027",
                 "Render vintage brushed aluminum vector UI.",
                 "JUCE 7/8 plugin wrapper for VST3, AU, AAX, CLAP.",
                 "Build state management, undo/redo, preset banks."
             ], ACCENT_RED)
    add_card(s6, Inches(9.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 4: Release",
             [
                 "Mar 15 - Apr 30, 2027",
                 "DAW QA in Pro Tools, Logic, Reaper, Ableton.",
                 "pluginval strictness level 10 validation.",
                 "v1.0 Commercial & Preservation Society Launch."
             ], ACCENT_GREEN)

    prs.save(os.path.join(output_dir, "track1_vst_plugins_dsp.pptx"))

# -------------------------------------------------------------
# BUILD PRESENTATION 2: ONLINE WEB AUDIO APPLICATIONS
# -------------------------------------------------------------
def build_deck_track2(output_dir):
    prs, layout = create_deck("track2_web_audio_applications.pptx")
    
    # Slide 1: Title
    add_title_slide(
        prs, layout,
        "Track 2 Technical Proposal",
        "Online Possibilities for Web Audio Applications",
        "Zero-Install Interactive Console Sandboxes, Wasm DSP & Archival Tools",
        [
            "Bringing the Ward-Beck Systems archive to life directly in standard web browsers",
            "Leveraging Web Audio API, AudioWorklet, WebAssembly (Wasm), and WebGL",
            "Interactive modular console rack, signal routing sandbox, and archival calibration suite",
            "100% serverless, static hosting on GitHub Pages and Cloudflare Pages"
        ]
    )
    
    # Slide 2: Modern Web Audio Capabilities
    s2 = prs.slides.add_slide(layout)
    apply_background(s2)
    add_header(s2, "Modern Browser Capabilities & Technical Foundation", "Track 2: Web Tech Stack")
    add_card(s2, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "AudioWorklet Thread",
             [
                 "High-priority real-time audio thread executing outside main UI context.",
                 "Guarantees glitch-free audio processing even during heavy page animations.",
                 "Handles sample rates up to 96 kHz with buffer sizes down to 128 samples.",
                 "Eliminates the legacy ScriptProcessorNode latency and stuttering."
             ], ACCENT_BLUE)
    add_card(s2, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "WebAssembly (Wasm)",
             [
                 "Near-native execution speed for C++20 and Rust DSP algorithms.",
                 "Direct compilation from Track 1 desktop DSP core via Emscripten.",
                 "SIMD acceleration (128-bit vectorization) supported in all modern browsers.",
                 "Single shared codebase powering both VST plugins and web browser applications."
             ], ACCENT_YELLOW)
    add_card(s2, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Zero-Install Delivery",
             [
                 "No plugin installers, security permissions, or license dongles required.",
                 "Instant access for historians, students, and engineers globally.",
                 "Static hosting directly on WBSps.ca via GitHub Pages.",
                 "Zero server maintenance overhead or ongoing cloud compute costs."
             ], ACCENT_GREEN)

    # Slide 3: Interactive Modular Console Sandbox
    s3 = prs.slides.add_slide(layout)
    apply_background(s3)
    add_header(s3, "Interactive Console Sandbox & Virtual Rack", "Track 2: Feature Matrix")
    add_card(s3, Inches(0.8), Inches(2.0), Inches(5.6), Inches(4.8),
             "Virtual Broadcast Rack Features",
             [
                 "Drag-and-Drop Console Bays:",
                 "  • Insert M404 filters, M462 parametric EQs, and M406 compressors.",
                 "  • Reorder signal flow dynamically (e.g. EQ before vs after compressor).",
                 "Flexible Audio Sources:",
                 "  • Simulated broadcast speech formants, test tones (1 kHz, 10 kHz), pink noise.",
                 "  • Ingest local user WAV/MP3 files via simple drag-and-drop.",
                 "  • Live microphone input support via WebRTC getUserMedia API.",
                 "Authentic Tactile Control:",
                 "  • Smooth rotary knob drag physics with mouse and touchscreen support.",
                 "  • Animated 60 fps Sifam retro VU meters rendered on HTML5 Canvas."
             ], ACCENT_BLUE)
    add_card(s3, Inches(6.8), Inches(2.0), Inches(5.6), Inches(4.8),
             "Educational & Archival Value",
             [
                 "Interactive Signal Flow Learning:",
                 "  • Students explore gain staging, frequency carving, and dynamic limiting.",
                 "  • Visual frequency response curve showing real-time filter shapes.",
                 "A/B Sound Comparison:",
                 "  • Instantly toggle between flat digital audio and Ward-Beck analog coloration.",
                 "Preset Sharing & Preservation:",
                 "  • Save and load custom console setups via URL parameters or JSON files.",
                 "  • Curated historical presets modeled after famous 1970s CBC radio setups."
             ], ACCENT_YELLOW)

    # Slide 4: Broadcast Compliance & Metering Tools
    s4 = prs.slides.add_slide(layout)
    apply_background(s4)
    add_header(s4, "Archival Audio Inspection & Broadcast Compliance", "Track 2: Professional Tools")
    add_card(s4, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "ITU-R BS.1770 LUFS",
             [
                 "Integrated, short-term, and momentary loudness measurement.",
                 "Calibrated to CBC and EBU R128 broadcast delivery standards.",
                 "Loudness Range (LRA) calculation for archival digitized recordings."
             ], ACCENT_RED)
    add_card(s4, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Phase & Stereo Scope",
             [
                 "Real-time Phase Correlation meter (-1.0 to +1.0).",
                 "Lissajous X-Y vector display detecting stereo phase cancellation and tape head azimuth errors.",
                 "Mono compatibility verification tool for archival speech."
             ], ACCENT_YELLOW)
    add_card(s4, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Vintage Ballistics",
             [
                 "Authentic BBC PPM (Peak Programme Meter) ballistic response (4 ms attack, 1.5 s release).",
                 "Side-by-side comparison between standard ANSI VU, BBC PPM, and True-Peak digital meters."
             ], ACCENT_GREEN)

    # Slide 5: Roadmap
    s5 = prs.slides.add_slide(layout)
    apply_background(s5)
    add_header(s5, "Track 2 Milestone Roadmap & Delivery", "Track 2: Execution Plan")
    add_card(s5, Inches(0.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 1: Wasm Core",
             [
                 "Jan 01 - Jan 25, 2027",
                 "Port C++ DSP algorithms to WebAssembly via Emscripten.",
                 "Implement AudioWorklet processor and lock-free ring buffers.",
                 "Verify zero audio dropouts."
             ], ACCENT_BLUE)
    add_card(s5, Inches(3.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 2: Sandbox UI",
             [
                 "Jan 25 - Mar 01, 2027",
                 "Build HTML5 Canvas / WebGL console interface.",
                 "Implement rotary knob physics and module drag-and-drop.",
                 "Connect real-time VU and PPM meters."
             ], ACCENT_YELLOW)
    add_card(s5, Inches(6.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 3: Tools & Presets",
             [
                 "Mar 01 - Apr 01, 2027",
                 "Implement ITU-R BS.1770 LUFS and phase meters.",
                 "Develop preset management and audio file drag-and-drop.",
                 "Build interactive schematic viewer."
             ], ACCENT_RED)
    add_card(s5, Inches(9.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 4: Launch",
             [
                 "Apr 01 - Apr 30, 2027",
                 "Cross-browser testing (Chrome, Safari, iOS, Firefox).",
                 "Deploy static build to WBSps.ca web root.",
                 "Publish documentation and interactive tour."
             ], ACCENT_GREEN)

    prs.save(os.path.join(output_dir, "track2_web_audio_applications.pptx"))

# -------------------------------------------------------------
# BUILD PRESENTATION 3: CLOUD MICROCOM INTERCOM
# -------------------------------------------------------------
def build_deck_track3(output_dir):
    prs, layout = create_deck("track3_online_microcom_intercom.pptx")
    
    # Slide 1: Title
    add_title_slide(
        prs, layout,
        "Track 3 Technical Proposal",
        "Cloud MicroCOM: Next-Gen Online Broadcast Intercom",
        "Sub-40ms Low-Latency WebRTC Comms, Matrix Routing & Broadcast Gateways",
        [
            "Evolving the 1988 Ward-Beck MicroCOM II/III matrix into a cloud-native intercom system",
            "Ultra-low latency audio streaming via WebRTC Selective Forwarding Units (SFUs)",
            "Point-to-point, party lines, IFB auto-ducking, and virtual M7880 keypanels",
            "Physical studio gateway bridging cloud talkback into AES67, Dante, and SIP networks"
        ]
    )
    
    # Slide 2: Historical Legacy to Modern Cloud
    s2 = prs.slides.add_slide(layout)
    apply_background(s2)
    add_header(s2, "From 1988 MicroCOM II to Cloud Production Comms", "Track 3: The Evolution")
    add_card(s2, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "The 1988 Milestone",
             [
                 "Ward-Beck MicroCOM II was one of the world's first microprocessor-controlled intercom matrices.",
                 "Controlled via 8086 MS-DOS assignment software (MCOM.EXE).",
                 "Supported up to 2048 crosspoints across 32 productions.",
                 "Standardized broadcast talkback across North American television networks."
             ], ACCENT_BLUE)
    add_card(s2, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "The microcom-sim Step",
             [
                 "Preserved the 8086 DOS software running in browser via TypeScript emulation.",
                 "Local multi-tab matrix audio running in a browser SharedWorker.",
                 "Proved browser feasibility for matrix assignment and panel routing.",
                 "Limited to a single computer without remote network participation."
             ], ACCENT_YELLOW)
    add_card(s2, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "The Cloud MicroCOM Vision",
             [
                 "True multi-user cloud intercom for distributed broadcast crews.",
                 "Global remote production (REMI), live streaming, and esports.",
                 "Zero proprietary hardware required for field operators.",
                 "Seamless bridge to existing studio broadcast matrices."
             ], ACCENT_GREEN)

    # Slide 3: WebRTC Architecture & SFU
    s3 = prs.slides.add_slide(layout)
    apply_background(s3)
    add_header(s3, "WebRTC Streaming Architecture: Why SFU?", "Track 3: Network Topologies")
    add_card(s3, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Mesh Topology (Rejected)",
             [
                 "Direct peer-to-peer connections between every browser.",
                 "Bandwidth scales at O(N^2) upstream/downstream per station.",
                 "Collapses beyond 4 to 6 simultaneous participants.",
                 "Unacceptable for 32+ station broadcast productions."
             ], ACCENT_RED)
    add_card(s3, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "MCU Mixing (Rejected)",
             [
                 "Server decodes, mixes, and re-encodes a single audio stream per user.",
                 "Enormous server CPU load and added encoding latency (+30 ms).",
                 "Destroys individual crosspoint listening and selective muting.",
                 "Incompatible with broadcast IFB and private director talkback."
             ], ACCENT_YELLOW)
    add_card(s3, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "WebRTC SFU (Recommended)",
             [
                 "Selective Forwarding Unit (e.g. LiveKit / Mediasoup).",
                 "Each station sends 1 upstream audio feed; server routes packets without transcoding.",
                 "Sub-40ms glass-to-glass latency across broadband.",
                 "Scales effortlessly to 64+ stations with individual crosspoint control."
             ], ACCENT_GREEN)

    # Slide 4: Broadcast Matrix Features
    s4 = prs.slides.add_slide(layout)
    apply_background(s4)
    add_header(s4, "Broadcast Matrix Features & Talkback Logic", "Track 3: Operational Workflows")
    add_card(s4, Inches(0.8), Inches(2.0), Inches(5.6), Inches(4.8),
             "Crosspoint Switching & Calls",
             [
                 "Point-to-Point (Private Call):",
                 "  • Full-duplex private line between specific stations (e.g. Director <-> Camera 1).",
                 "Party Lines & Conference Rings:",
                 "  • Shared party lines (e.g. Video Ops, Audio Crew, Lighting).",
                 "  • Users can listen to multiple party lines while talking to one.",
                 "Latching vs. Momentary Push-to-Talk (PTT):",
                 "  • Tap to latch talkback ON/OFF; hold for momentary talk.",
                 "  • USB/Bluetooth foot-pedal API and customizable keyboard hotkeys.",
                 "Legacy MCOM File Support:",
                 "  • Direct ingestion and export of historical .MTX, .TMA, and .EPC matrix files."
             ], ACCENT_BLUE)
    add_card(s4, Inches(6.8), Inches(2.0), Inches(5.6), Inches(4.8),
             "IFB & Hardware Integration",
             [
                 "Interruptible Foldback (IFB) Ducking:",
                 "  • Talent hears live program audio feed continuously.",
                 "  • Director or producer talkback automatically ducks program feed by -20 dB or mute.",
                 "  • Smooth release restoration prevents abrupt audio cuts.",
                 "Physical Broadcast Gateway Bridge:",
                 "  • Headless Docker container running PipeWire/GStreamer.",
                 "  • Bridges WebRTC cloud channels directly into physical AES67 / Dante / SIP streams.",
                 "  • Connects mobile phone talkback directly to legacy Ward-Beck analog racks."
             ], ACCENT_YELLOW)

    # Slide 5: Roadmap
    s5 = prs.slides.add_slide(layout)
    apply_background(s5)
    add_header(s5, "Track 3 Milestone Roadmap & Delivery", "Track 3: Execution Plan")
    add_card(s5, Inches(0.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 1: SFU Core",
             [
                 "Feb 01 - Mar 01, 2027",
                 "Deploy LiveKit / Mediasoup WebRTC SFU server.",
                 "Benchmark Opus voice packetization and latency under packet loss.",
                 "Achieve sub-40ms round-trip target."
             ], ACCENT_BLUE)
    add_card(s5, Inches(3.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 2: Matrix Router",
             [
                 "Mar 01 - Apr 10, 2027",
                 "Implement matrix crosspoint switching logic in TypeScript.",
                 "Build IFB program audio auto-ducking engine.",
                 "Implement legacy .MTX/.TMA file parser."
             ], ACCENT_YELLOW)
    add_card(s5, Inches(6.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 3: Virtual Panels",
             [
                 "Apr 10 - May 15, 2027",
                 "Design responsive M7880 rackmount and turret UI.",
                 "Implement mobile PWA with Push-To-Talk and tally LEDs.",
                 "Integrate browser Acoustic Echo Cancellation (AEC)."
             ], ACCENT_RED)
    add_card(s5, Inches(9.8), Inches(2.0), Inches(2.7), Inches(4.8),
             "Phase 4: Broadcast Trial",
             [
                 "May 15 - Jun 30, 2027",
                 "Deploy Dockerized AES67/Dante hardware bridge.",
                 "Live production field trial on remote multi-cam broadcast.",
                 "Public beta release on WBSps.ca."
             ], ACCENT_GREEN)

    prs.save(os.path.join(output_dir, "track3_online_microcom_intercom.pptx"))

# -------------------------------------------------------------
# BUILD PRESENTATION 4: MASTER 2030 ROADMAP
# -------------------------------------------------------------
def build_deck_master(output_dir):
    prs, layout = create_deck("master_2030_roadmap.pptx")
    
    # Slide 1: Title
    add_title_slide(
        prs, layout,
        "Ward-Beck Systems 2030",
        "Master Strategic Roadmap: Audio Engineering & Preservation",
        "A Unified Tri-Track Initiative: VST Plugins · Web Audio Applications · Cloud Intercom",
        [
            "Preserving Canadian broadcast heritage through modern, cutting-edge software",
            "Synthesizing archival engineering notes, circuit schematics, and digital DSP",
            "Deploying professional studio plugins, zero-install web tools, and low-latency intercom"
        ]
    )
    
    # Slide 2: Tri-Track Architecture
    s2 = prs.slides.add_slide(layout)
    apply_background(s2)
    add_header(s2, "Tri-Track Master Strategic Framework", "2030 Master Strategy")
    add_card(s2, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Track 1: VST/AU/AAX Plugins",
             [
                 "M404 Filter, M462 4-Band Parametric EQ, M406 PWM Compressor, M480 Limiter.",
                 "Dual-engine: Eco VCA Mode & 8x Oversampled PWM Chopper Mode.",
                 "Unified Master Channel Strip + 3 Standalone Modular Plugins.",
                 "Targeting DAWs: Pro Tools, Logic Pro, Reaper, Ableton Live."
             ], ACCENT_BLUE)
    add_card(s2, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Track 2: Online Web Apps",
             [
                 "Web Audio API, AudioWorklet, and WebAssembly compilation.",
                 "Interactive console sandbox & patchbay on WBSps.ca.",
                 "Archival broadcast compliance tools (ITU-R BS.1770 LUFS, phase scopes).",
                 "100% static, zero-cost serverless hosting."
             ], ACCENT_YELLOW)
    add_card(s2, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Track 3: Cloud MicroCOM",
             [
                 "WebRTC SFU streaming architecture (<40ms latency).",
                 "MicroCOM II/III matrix crosspoint switching and IFB auto-ducking.",
                 "Virtual M7880 rackmount panels, talent turrets, and mobile PTT.",
                 "Hardware gateway bridging to AES67, Dante, and SIP broadcast gear."
             ], ACCENT_GREEN)

    # Slide 3: Coordinated Gantt Schedule
    s3 = prs.slides.add_slide(layout)
    apply_background(s3)
    add_header(s3, "Coordinated Master Development Timeline", "2030 Master Schedule")
    add_card(s3, Inches(0.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Q4 2026 - Q1 2027",
             [
                 "Circuit schematic audit & LTspice modeling (M404, M462, M406).",
                 "Core DSP development in C++20 (ZDF filters & PWM chopper).",
                 "WebAssembly compilation pipeline setup."
             ], ACCENT_BLUE)
    add_card(s3, Inches(4.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Q1 2027 - Q2 2027",
             [
                 "JUCE desktop plugin shells & vector UI layout.",
                 "Web AudioWorklet console sandbox launch on WBSps.ca.",
                 "WebRTC SFU deployment and latency validation."
             ], ACCENT_YELLOW)
    add_card(s3, Inches(8.8), Inches(2.0), Inches(3.6), Inches(4.8),
             "Q2 2027 - Q3 2027",
             [
                 "VST3/AU/AAX commercial & preservation release.",
                 "Full MicroCOM cloud matrix beta with IFB ducking.",
                 "AES67 / Dante hardware bridge production deployment."
             ], ACCENT_GREEN)

    prs.save(os.path.join(output_dir, "master_2030_roadmap.pptx"))

if __name__ == "__main__":
    out_dir = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out_dir, exist_ok=True)
    print("Building Track 1 Deck...")
    build_deck_track1(out_dir)
    print("Building Track 2 Deck...")
    build_deck_track2(out_dir)
    print("Building Track 3 Deck...")
    build_deck_track3(out_dir)
    print("Building Master Deck...")
    build_deck_master(out_dir)
    print("All PowerPoint presentations generated successfully in:", out_dir)
