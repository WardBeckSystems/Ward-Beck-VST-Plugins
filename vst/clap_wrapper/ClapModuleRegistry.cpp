#include "ClapModuleRegistry.hpp"
#include "ClapGuiAdapter.hpp"

#include "../M404_M464_Filter/PluginProcessor.hpp"
#include "../M402_Stepped_EQ/PluginProcessor.hpp"
#include "../M462A_Channel_EQ/PluginProcessor.hpp"
#include "../M462B_Parametric_EQ/PluginProcessor.hpp"
#include "../M522B_ST_Console_EQ/PluginProcessor.hpp"
#include "../M406_PWM_Compressor/PluginProcessor.hpp"
#include "../M480_Broadcast_Limiter/PluginProcessor.hpp"
#include "../M4141_Power_Summing/PluginProcessor.hpp"
#include "../POD22_Stereo_Loudness_Meter/PluginProcessor.hpp"
#include "../Master_Channel_Strip/PluginProcessor.hpp"
#include "../M7880_Intercom_Panel/PluginProcessor.hpp"
#include "../M467_Noise_Gate/PluginProcessor.hpp"
#include "../XTM4_Extended_Test_Meter/PluginProcessor.hpp"
#include "../XTM_5_1_Surround_Meter/PluginProcessor.hpp"
#include "../R6400_Crosspoint_Matrix/PluginProcessor.hpp"
#include "../M466_Compressor_Limiter/PluginProcessor.hpp"
#include "../M468_De_Esser/PluginProcessor.hpp"
#include "../XTM32_Matrix_Meter/PluginProcessor.hpp"
#include "../XTM64_Matrix_Meter/PluginProcessor.hpp"
#include "../R257_Announce_Turret/PluginProcessor.hpp"
#include "../M405D_Extended_Range_Meter/PluginProcessor.hpp"

namespace wbs::clap {

namespace {

// Feature tags
static const char* const kFilterFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_FILTER,
    CLAP_PLUGIN_FEATURE_EQUALIZER,
    CLAP_PLUGIN_FEATURE_STEREO,
    nullptr
};

static const char* const kGateFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_GATE,
    CLAP_PLUGIN_FEATURE_STEREO,
    nullptr
};

static const char* const kEqFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_EQUALIZER,
    CLAP_PLUGIN_FEATURE_STEREO,
    nullptr
};

static const char* const kCompressorFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_COMPRESSOR,
    CLAP_PLUGIN_FEATURE_STEREO,
    nullptr
};

static const char* const kLimiterFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_LIMITER,
    CLAP_PLUGIN_FEATURE_STEREO,
    nullptr
};

static const char* const kMixingFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_MIXING,
    CLAP_PLUGIN_FEATURE_STEREO,
    nullptr
};

static const char* const kAnalyzerFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_UTILITY,
    CLAP_PLUGIN_FEATURE_STEREO,
    nullptr
};

static const char* const kRoutingFeatures[] = {
    CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
    CLAP_PLUGIN_FEATURE_UTILITY,
    CLAP_PLUGIN_FEATURE_MIXING,
    nullptr
};

// 1. M404 / M464 Filter
static const clap_plugin_descriptor_t s_desc_m404 = {
    CLAP_VERSION,
    "ca.wbsps.m404_m464_filter",
    "Ward-Beck M404/M464 Cutoff Filters",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Classic 18 dB/oct high-pass and low-pass cutoff filter with transformer iron saturation",
    kFilterFeatures
};

// 2. M402 Stepped EQ
static const clap_plugin_descriptor_t s_desc_m402 = {
    CLAP_VERSION,
    "ca.wbsps.m402_stepped_eq",
    "Ward-Beck M402 Stepped Equalizer",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Stepped inductor-based console equalizer with Daven fluted knobs and hum notch",
    kEqFeatures
};

// 3. M462A Channel EQ
static const clap_plugin_descriptor_t s_desc_m462a = {
    CLAP_VERSION,
    "ca.wbsps.m462a_channel_eq",
    "Ward-Beck M462A Channel Equalizer",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "3-band channel strip equalizer with switchable shelving and sweepable mid",
    kEqFeatures
};

// 4. M462B Parametric EQ
static const clap_plugin_descriptor_t s_desc_m462b = {
    CLAP_VERSION,
    "ca.wbsps.m462b_parametric_eq",
    "Ward-Beck M462B Parametric Equalizer",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Fully parametric 4-band broadcast console equalizer with rail voltage sag modeling",
    kEqFeatures
};

// 5. M522B ST Broadcast EQ
static const clap_plugin_descriptor_t s_desc_m522b = {
    CLAP_VERSION,
    "ca.wbsps.m522b_st_console_eq",
    "Ward-Beck M522B ST Broadcast EQ",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "High-headroom ST-series 4-band console EQ with Bi-FET discrete op-amp saturation",
    kEqFeatures
};

// 6. M406 PWM Compressor
static const clap_plugin_descriptor_t s_desc_m406 = {
    CLAP_VERSION,
    "ca.wbsps.m406_pwm_compressor",
    "Ward-Beck M406 PWM Compressor",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Legendary Rodger Beck 100 kHz pulse-width modulation chopper optical-smooth dynamics compressor",
    kCompressorFeatures
};

// 7. M480 Broadcast Limiter
static const clap_plugin_descriptor_t s_desc_m480 = {
    CLAP_VERSION,
    "ca.wbsps.m480_broadcast_limiter",
    "Ward-Beck M480 Broadcast Limiter",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Broadcast peak limiter with dual-time constant release and FM pre-emphasis protection",
    kLimiterFeatures
};

// 8. M4141 Power Summing
static const clap_plugin_descriptor_t s_desc_m4141 = {
    CLAP_VERSION,
    "ca.wbsps.m4141_power_summing",
    "Ward-Beck 4-141 Power Summing",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Virtual-earth summing amplifier console backplane with power rail sag and capacitive crosstalk",
    kMixingFeatures
};

// 9. POD22 Stereo Loudness Meter
static const clap_plugin_descriptor_t s_desc_pod22 = {
    CLAP_VERSION,
    "ca.wbsps.pod22_loudness_meter",
    "Ward-Beck POD22 Dual Loudness Meter",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Hardware-accurate 57-segment dual-bargraph VU/PPM meter with 7-segment phase correlation",
    kAnalyzerFeatures
};

// 10. Master Channel Strip
static const clap_plugin_descriptor_t s_desc_master = {
    CLAP_VERSION,
    "ca.wbsps.master_channel_strip",
    "Ward-Beck Master Channel Strip",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "All-in-one flagship console strip: preamp drive, M404 filters, selectable EQ cores, and PWM compression",
    kMixingFeatures
};

// 11. M7880 Intercom Panel & IFB Station
static const clap_plugin_descriptor_t s_desc_m7880 = {
    CLAP_VERSION,
    "ca.wbsps.m7880_intercom_panel",
    "Ward-Beck M7880 Intercom Panel",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Iconic MicroCOM II/III broadcast intercom station with IFB auto-ducking, speech shaping, and 10-key matrix panel",
    kMixingFeatures
};

// 12. M467 Noise Gate & Meter Module
static const clap_plugin_descriptor_t s_desc_m467 = {
    CLAP_VERSION,
    "ca.wbsps.m467_noise_gate",
    "Ward-Beck M467 Noise Gate",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Differential FET noise gate with Fourier cosine attack, sidechain filter, and dual vertical edgewise meters",
    kGateFeatures
};

// 13. XTM-4 Extended Range Test Meter Monitor
static const clap_plugin_descriptor_t s_desc_xtm4 = {
    CLAP_VERSION,
    "ca.wbsps.xtm4_test_meter",
    "Ward-Beck XTM-4 Test Meter Monitor",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Precision 2RU broadcast test monitor with quad analog meters, 9-LED phase correlator, VFD, and switchable ballistics",
    kAnalyzerFeatures
};

// 14. XTM 5.1 Precision Surround Test Meter
static const clap_plugin_descriptor_t s_desc_xtm51 = {
    CLAP_VERSION,
    "ca.wbsps.xtm51_surround_meter",
    "Ward-Beck XTM 5.1 Surround Test Meter",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Precision 2RU 5.1 multichannel surround test monitor with 6 discrete analog meters, 9-LED correlator, and VFD",
    kAnalyzerFeatures
};

// 15. R6400 Crosspoint Matrix Router
static const clap_plugin_descriptor_t s_desc_r6400 = {
    CLAP_VERSION,
    "ca.wbsps.r6400_crosspoint_matrix",
    "Ward-Beck R6400 Crosspoint Matrix Router",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "64x64 broadcast crosspoint matrix router with equal-power S-curve crossfading and virtual field panel pub-sub aggregation",
    kRoutingFeatures
};

// 16. M466 Broadcast Compressor / Limiter
static const clap_plugin_descriptor_t s_desc_m466 = {
    CLAP_VERSION,
    "ca.wbsps.m466_compressor_limiter",
    "Ward-Beck M466 Compressor / Limiter",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Dual-detector broadcast compressor and brickwall peak limiter with DS sibilance sidechain control",
    kCompressorFeatures
};

// 17. M468 Precision De-Esser
static const clap_plugin_descriptor_t s_desc_m468 = {
    CLAP_VERSION,
    "ca.wbsps.m468_de_esser",
    "Ward-Beck M468 De-Esser",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Dedicated precision broadcast anti-sibilance de-esser with split-band filtering and sidechain audition listen",
    kCompressorFeatures
};

// 18. XTM-32 Precision Matrix Meter Bridge
static const clap_plugin_descriptor_t s_desc_xtm32 = {
    CLAP_VERSION,
    "ca.wbsps.xtm32_matrix_meter",
    "Ward-Beck XTM-32 Precision Matrix Meter Bridge",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "32-movement broadcast matrix meter bridge with selectable multi-input channel summing and free-form draggable canvas",
    kAnalyzerFeatures
};

// 19. XTM-64 High-Density Matrix Meter Bridge
static const clap_plugin_descriptor_t s_desc_xtm64 = {
    CLAP_VERSION,
    "ca.wbsps.xtm64_matrix_meter",
    "Ward-Beck XTM-64 Matrix Meter Bridge",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "64-movement broadcast matrix meter bridge with selectable multi-input channel summing and free-form draggable canvas",
    kAnalyzerFeatures
};

// 20. R257-1 Announce Turret
static const clap_plugin_descriptor_t s_desc_r257 = {
    CLAP_VERSION,
    "ca.wbsps.r257_announce_turret",
    "Ward-Beck R257-1 Announce Turret",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Desktop radio broadcast announce turret with clickless mic switching, IFB ducking, and POD-6 headphone amplification",
    kMixingFeatures
};

// 21. M405D Extended Range Meter
static const clap_plugin_descriptor_t s_desc_m405d = {
    CLAP_VERSION,
    "ca.wbsps.m405d_extended_range_meter",
    "Ward-Beck M405D Extended Range Meter",
    "Ward-Beck Systems Preservation Society",
    "https://wbsps.ca",
    "",
    "https://wbsps.ca/contact",
    "1.0.0",
    "Extended range dual-movement audio test meter with ANSI C16.5 VU and BS 5428 PPM movements and stepped 2 dB attenuator",
    kAnalyzerFeatures
};

static const clap_plugin_descriptor_t* s_all_descriptors[] = {
    &s_desc_m404,
    &s_desc_m402,
    &s_desc_m462a,
    &s_desc_m462b,
    &s_desc_m522b,
    &s_desc_m406,
    &s_desc_m480,
    &s_desc_m4141,
    &s_desc_pod22,
    &s_desc_master,
    &s_desc_m7880,
    &s_desc_m467,
    &s_desc_xtm4,
    &s_desc_xtm51,
    &s_desc_r6400,
    &s_desc_m466,
    &s_desc_m468,
    &s_desc_xtm32,
    &s_desc_xtm64,
    &s_desc_r257,
    &s_desc_m405d
};

// Parameter factory helpers
std::vector<ParameterInfo> buildM404Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "HPF Frequency", "Filter", 20.0, 400.0, 20.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m404::M404PluginProcessor*>(f)->setHpfFrequency(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "LPF Frequency", "Filter", 4000.0, 25000.0, 25000.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m404::M404PluginProcessor*>(f)->setLpfFrequency(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "HPF Bypass", "Filter", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m404::M404PluginProcessor*>(f)->setHpfBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    p.push_back({
        3, "LPF Bypass", "Filter", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m404::M404PluginProcessor*>(f)->setLpfBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    p.push_back({
        4, "Input Drive", "Saturation", -18.0, 18.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m404::M404PluginProcessor*>(f)->setInputDrive(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildM402Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "LF Frequency Step", "Low Band", 0.0, 2.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m402::M402PluginProcessor*>(f)->setLfFrequencyStep(static_cast<int>(val)); },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "50 Hz", "100 Hz", "200 Hz" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        1, "LF Gain", "Low Band", -12.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m402::M402PluginProcessor*>(f)->setLfGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Mid Frequency Step", "Mid Band", 0.0, 4.0, 2.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m402::M402PluginProcessor*>(f)->setMidFrequencyStep(static_cast<int>(val)); },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 4);
            const char* names[] = { "700 Hz", "1000 Hz", "1500 Hz", "3000 Hz", "5000 Hz" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        3, "Mid Gain", "Mid Band", -12.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m402::M402PluginProcessor*>(f)->setMidGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "HF Frequency Step", "High Band", 0.0, 2.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m402::M402PluginProcessor*>(f)->setHfFrequencyStep(static_cast<int>(val)); },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "7 kHz", "10 kHz", "15 kHz" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        5, "HF Gain", "High Band", -12.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m402::M402PluginProcessor*>(f)->setHfGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        6, "Hum Notch Filter", "Notch", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int idx = std::clamp(static_cast<int>(val), 0, 2);
            static_cast<m402::M402PluginProcessor*>(f)->setHumNotch(static_cast<m402::HumNotchMode>(idx));
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "Off", "60 Hz Notch", "120 Hz Notch" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        7, "Inductor Saturation", "Core", 0.0, 100.0, 25.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m402::M402PluginProcessor*>(f)->setInductorSaturation(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f %%", v); return std::string(buf); },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildM462AParams() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "LF Frequency Select", "Low Band", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setLfFrequencyToggle(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "150 Hz" : "50 Hz"; },
        nullptr
    });
    p.push_back({
        1, "LF Gain", "Low Band", -14.0, 14.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setLfGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Mid Frequency", "Mid Band", 200.0, 7000.0, 1200.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setMidFrequency(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "Mid Q", "Mid Band", 0.6, 2.5, 1.2,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setMidQ(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.2f", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "Mid Gain", "Mid Band", -14.0, 14.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setMidGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "HF Frequency Select", "High Band", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setHfFrequencyToggle(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "10 kHz" : "3 kHz"; },
        nullptr
    });
    p.push_back({
        6, "HF Gain", "High Band", -14.0, 14.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setHfGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        7, "EQ Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_BYPASS,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setEqBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    p.push_back({
        8, "OpAmp Drive", "Saturation", 0.0, 100.0, 20.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462a::M462APluginProcessor*>(f)->setOpAmpDrive(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f %%", v); return std::string(buf); },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildM462BParams() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "LF Frequency", "LF Band", 30.0, 400.0, 80.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setLfFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "LF Gain", "LF Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setLfGain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "LF Curve Shape", "LF Band", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<m462b::M462BPluginProcessor*>(f)->setLfShape(val >= 0.5 ? m462b::FilterShape::Bell : m462b::FilterShape::Shelf);
        },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bell" : "Shelf"; },
        nullptr
    });
    p.push_back({
        3, "LMF Frequency", "LMF Band", 100.0, 1600.0, 400.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setLmfFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "LMF Gain", "LMF Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setLmfGain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "LMF Q", "LMF Band", 0.5, 3.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setLmfQ(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.2f", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        6, "HMF Frequency", "HMF Band", 800.0, 12800.0, 3000.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setHmfFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        7, "HMF Gain", "HMF Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setHmfGain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        8, "HMF Q", "HMF Band", 0.5, 3.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setHmfQ(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.2f", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        9, "HF Frequency", "HF Band", 1500.0, 18000.0, 10000.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setHfFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        10, "HF Gain", "HF Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setHfGain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        11, "HF Curve Shape", "HF Band", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<m462b::M462BPluginProcessor*>(f)->setHfShape(val >= 0.5 ? m462b::FilterShape::Bell : m462b::FilterShape::Shelf);
        },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bell" : "Shelf"; },
        nullptr
    });
    p.push_back({
        12, "Rail Voltage", "Power", 15.0, 25.0, 22.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setRailVoltage(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "±%.1f V", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        13, "Master Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_BYPASS,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m462b::M462BPluginProcessor*>(f)->setMasterBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildM522BParams() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "HPF Engage", "Filter", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setHpfEngaged(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Engaged" : "Off"; },
        nullptr
    });
    p.push_back({
        1, "LF Frequency", "LF Band", 40.0, 500.0, 100.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setLfFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "LF Gain", "LF Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setLfGain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "LF Bell / Shelf", "LF Band", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setLfBell(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bell" : "Shelf"; },
        nullptr
    });
    p.push_back({
        4, "MF1 Frequency", "MF1 Band", 150.0, 2500.0, 600.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setMf1Freq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "MF1 Gain", "MF1 Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setMf1Gain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        6, "MF1 Q Mode", "MF1 Band", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setMf1Narrow(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Narrow (2.5)" : "Wide (0.8)"; },
        nullptr
    });
    p.push_back({
        7, "MF2 Frequency", "MF2 Band", 1000.0, 14000.0, 3500.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setMf2Freq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        8, "MF2 Gain", "MF2 Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setMf2Gain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        9, "MF2 Q Mode", "MF2 Band", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setMf2Narrow(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Narrow (2.5)" : "Wide (0.8)"; },
        nullptr
    });
    p.push_back({
        10, "HF Frequency", "HF Band", 2000.0, 18000.0, 10000.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setHfFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        11, "HF Gain", "HF Band", -15.0, 15.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setHfGain(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        12, "HF Bell / Shelf", "HF Band", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setHfBell(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bell" : "Shelf"; },
        nullptr
    });
    p.push_back({
        13, "Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_BYPASS,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m522b::M522BPluginProcessor*>(f)->setBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildM406Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Threshold", "Dynamics", -40.0, 10.0, -12.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m406::M406PluginProcessor*>(f)->setThresholdDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Ratio", "Dynamics", 1.5, 5.0, 2.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m406::M406PluginProcessor*>(f)->setRatio(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f:1", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Attack Time", "Dynamics", 0.2, 50.0, 5.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m406::M406PluginProcessor*>(f)->setAttackMs(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f ms", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "Release Time", "Dynamics", 50.0, 2000.0, 250.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m406::M406PluginProcessor*>(f)->setReleaseMs(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f ms", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "Makeup Gain", "Output", 0.0, 24.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m406::M406PluginProcessor*>(f)->setMakeupGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "+%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "PWM Engine Mode", "Chopper", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<m406::M406PluginProcessor*>(f)->setPwmMode(val >= 0.5 ? engine::PwmEngineMode::EcoVcaPristine : engine::PwmEngineMode::AuthenticPwmChopper);
        },
        nullptr,
        [](double v) { return v >= 0.5 ? "Eco VCA" : "Authentic PWM Chopper (100kHz)"; },
        nullptr
    });
    p.push_back({
        6, "Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_BYPASS,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m406::M406PluginProcessor*>(f)->setBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildM480Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Input Drive", "Limiter", -10.0, 20.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m480::M480PluginProcessor*>(f)->setInputDriveDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Ceiling", "Limiter", -18.0, 0.0, -0.3,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m480::M480PluginProcessor*>(f)->setCeilingDbFs(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dBFS", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Release Recovery Mode", "Timing", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int idx = std::clamp(static_cast<int>(val), 0, 2);
            static_cast<m480::M480PluginProcessor*>(f)->setReleaseMode(static_cast<m480::ReleaseRecovery>(idx));
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "Auto Dual-Time", "Fast (50ms)", "Slow (500ms)" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        3, "FM Pre-Emphasis", "Broadcast", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int idx = std::clamp(static_cast<int>(val), 0, 2);
            static_cast<m480::M480PluginProcessor*>(f)->setPreEmphasis(static_cast<m480::PreEmphasisMode>(idx));
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "Off (Flat)", "50 µs (FM Europe)", "75 µs (FM Americas)" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        4, "Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_BYPASS,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m480::M480PluginProcessor*>(f)->setBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildM4141Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Active Bus Channels", "Summing", 8.0, 32.0, 24.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m4141::M4141PluginProcessor*>(f)->setChannelCount(static_cast<int>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%d Channels", static_cast<int>(v)); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Power Rail Sag", "Console PSU", 0.0, 100.0, 40.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m4141::M4141PluginProcessor*>(f)->setRailSagAmount(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f %%", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Backplane Crosstalk", "Console Bus", 0.0, 100.0, 15.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m4141::M4141PluginProcessor*>(f)->setCrosstalkAmount(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f %%", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "Output Iron Drive", "Iron Core", -12.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m4141::M4141PluginProcessor*>(f)->setOutputIronDrive(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "Master Trim", "Master", -24.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m4141::M4141PluginProcessor*>(f)->setMasterTrimDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_BYPASS,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m4141::M4141PluginProcessor*>(f)->setBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildPOD22Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Trim Gain", "Utility", -18.0, 18.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<pod22::POD22PluginProcessor*>(f)->setTrimDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Channel Delay", "Utility", 0.0, 170.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<pod22::POD22PluginProcessor*>(f)->setDelayMs(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f ms", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Phase Invert Left", "Utility", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<pod22::POD22PluginProcessor*>(f)->setPhaseInvertL(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Inverted" : "Normal"; },
        nullptr
    });
    p.push_back({
        3, "Phase Invert Right", "Utility", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<pod22::POD22PluginProcessor*>(f)->setPhaseInvertR(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Inverted" : "Normal"; },
        nullptr
    });
    p.push_back({
        4, "Mute", "Utility", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<pod22::POD22PluginProcessor*>(f)->setMute(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Muted" : "Unmuted"; },
        nullptr
    });
    p.push_back({
        5, "Meter Domain Mode", "Calibration", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int idx = std::clamp(static_cast<int>(val), 0, 2);
            static_cast<pod22::POD22PluginProcessor*>(f)->setDomain(static_cast<engine::MeterDomain>(idx));
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "Digital (dBFS)", "Analog (+4 dBu)", "True Peak" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        6, "Reference Level", "Calibration", 0.0, 2.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int idx = std::clamp(static_cast<int>(val), 0, 2);
            static_cast<pod22::POD22PluginProcessor*>(f)->setCalibration(static_cast<engine::MeterCalibration>(idx));
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "-18 dBFS", "-20 dBFS (SMPTE)", "-24 dBFS (EBU R128)" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        7, "PPM Ballistics Standard", "Calibration", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int idx = std::clamp(static_cast<int>(val), 0, 2);
            static_cast<pod22::POD22PluginProcessor*>(f)->setPpmMode(static_cast<engine::PpmBallisticsMode>(idx));
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "IEC Type I (Nordic)", "IEC Type II (BBC)", "DIN 45406" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        8, "Peak Hold Enable", "Calibration", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<pod22::POD22PluginProcessor*>(f)->setPeakHoldEnabled(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Enabled (1.5s)" : "Disabled"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildMasterParams() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Preamp Gain", "Preamp", -12.0, 30.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setPreampGainDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Preamp Iron Drive", "Preamp", 0.0, 100.0, 20.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setPreampDrive(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f %%", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "EQ Model Circuit", "Routing", 0.0, 3.0, 2.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int idx = std::clamp(static_cast<int>(val), 0, 3);
            static_cast<master_strip::MasterChannelStripProcessor*>(f)->setEqCircuit(static_cast<master_strip::EqCircuitModel>(idx));
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 3);
            const char* names[] = { "M402 Stepped", "M462A Channel", "M462B Parametric", "M522B Broadcast" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        3, "Strip Routing Order", "Routing", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<master_strip::MasterChannelStripProcessor*>(f)->setRouting(val >= 0.5 ? master_strip::RoutingOrder::DynamicsThenEq : master_strip::RoutingOrder::EqThenDynamics);
        },
        nullptr,
        [](double v) { return v >= 0.5 ? "Dynamics -> EQ" : "EQ -> Dynamics"; },
        nullptr
    });
    p.push_back({
        4, "HPF Frequency", "Filters", 20.0, 400.0, 20.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setHpfFrequency(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "LPF Frequency", "Filters", 4000.0, 25000.0, 25000.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setLpfFrequency(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        6, "Compressor Threshold", "Dynamics", -40.0, 10.0, -12.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setCompThreshold(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        7, "Compressor Ratio", "Dynamics", 1.5, 5.0, 2.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setCompRatio(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f:1", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        8, "Compressor Makeup", "Dynamics", 0.0, 20.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setCompMakeupDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "+%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        9, "Master Fader", "Master", -60.0, 10.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setMasterFaderDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        10, "Phase Invert", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setPhaseInvert(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Inverted (180°)" : "Normal (0°)"; },
        nullptr
    });
    p.push_back({
        11, "Master Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_BYPASS,
        [](engine::SharedPluginFrame* f, double val) { static_cast<master_strip::MasterChannelStripProcessor*>(f)->setBypass(val >= 0.5); },
        nullptr,
        [](double v) { return v >= 0.5 ? "Bypassed" : "Active"; },
        nullptr
    });

    // Aux Sends 1..4 (Param IDs 20..23)
    for (uint32_t a = 0; a < 4; ++a) {
        char name[32];
        std::snprintf(name, sizeof(name), "Aux %u Send", a + 1);
        p.push_back({
            20 + a, name, "Aux", -60.0, 10.0, -10.0,
            CLAP_PARAM_IS_AUTOMATABLE,
            [a](engine::SharedPluginFrame* f, double val) {
                static_cast<master_strip::MasterChannelStripProcessor*>(f)->setAuxSendDb(a, static_cast<float>(val));
            },
            nullptr,
            [](double v) {
                if (v <= -59.5) return std::string("-inf dB");
                char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf);
            },
            nullptr
        });
    }

    // Aux Pre/Post (Param ID 24)
    p.push_back({
        24, "Aux Pre/Post", "Aux", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<master_strip::MasterChannelStripProcessor*>(f)->setAuxPre(val >= 0.5);
        },
        nullptr,
        [](double v) { return v >= 0.5 ? "PRE" : "POST"; },
        nullptr
    });

    // Send to Master 1 & 2 (Param IDs 25, 26)
    p.push_back({
        25, "Master 1 Bus Assign", "Bus", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<master_strip::MasterChannelStripProcessor*>(f)->setMasterAssign(0, val >= 0.5);
        },
        nullptr,
        [](double v) { return v >= 0.5 ? "MAS 1 ON" : "MAS 1 OFF"; },
        nullptr
    });
    p.push_back({
        26, "Master 2 Bus Assign", "Bus", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<master_strip::MasterChannelStripProcessor*>(f)->setMasterAssign(1, val >= 0.5);
        },
        nullptr,
        [](double v) { return v >= 0.5 ? "MAS 2 ON" : "MAS 2 OFF"; },
        nullptr
    });

    // Send to Sub 1..6 (Param IDs 27..32)
    for (uint32_t s = 0; s < 6; ++s) {
        char name[32];
        std::snprintf(name, sizeof(name), "Subgroup %u Assign", s + 1);
        p.push_back({
            27 + s, name, "Bus", 0.0, 1.0, 0.0,
            CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
            [s](engine::SharedPluginFrame* f, double val) {
                static_cast<master_strip::MasterChannelStripProcessor*>(f)->setSubAssign(s, val >= 0.5);
            },
            nullptr,
            [s](double v) {
                char buf[32]; std::snprintf(buf, sizeof(buf), "SUB %u %s", s + 1, (v >= 0.5 ? "ON" : "OFF"));
                return std::string(buf);
            },
            nullptr
        });
    }

    // Pan Pot (Param ID 33)
    p.push_back({
        33, "Pan Pot", "Master", -100.0, 100.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<master_strip::MasterChannelStripProcessor*>(f)->setPan(static_cast<float>(val));
        },
        nullptr,
        [](double v) {
            if (std::abs(v) < 0.5) return std::string("< C >");
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%s %.0f%%", (v < 0 ? "L" : "R"), std::abs(v));
            return std::string(buf);
        },
        nullptr
    });

    return p;
}

std::vector<ParameterInfo> buildM7880Params() {
    std::vector<ParameterInfo> p;
    // 0: Master Volume
    p.push_back({
        0, "Master Volume", "Monitoring", -60.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setMasterVolume(static_cast<float>(val)); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getMasterVolume()); },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    // 1: Mic Gain
    p.push_back({
        1, "Mic Gain", "Input", -20.0, 30.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setMicGain(static_cast<float>(val)); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getMicGain()); },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    // 2: Sidetone Level
    p.push_back({
        2, "Sidetone Level", "Monitoring", -60.0, 0.0, -18.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setSidetoneLevel(static_cast<float>(val)); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getSidetoneLevel()); },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    // 3: IFB Duck Depth
    p.push_back({
        3, "IFB Duck Depth", "Ducking", -60.0, 0.0, -20.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setDuckingDepth(static_cast<float>(val)); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getDuckingDepth()); },
        [](double v) { return (v <= -59.0) ? "Mute" : (std::to_string(static_cast<int>(v)) + " dB"); },
        nullptr
    });
    // 4: Duck Release
    p.push_back({
        4, "Duck Release", "Ducking", 50.0, 2000.0, 350.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setDuckingRelease(static_cast<float>(val)); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getDuckingRelease()); },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f ms", v); return std::string(buf); },
        nullptr
    });
    // 5: Gate Threshold
    p.push_back({
        5, "Gate Threshold", "Dynamics", -70.0, -20.0, -45.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setGateThreshold(static_cast<float>(val)); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getGateThreshold()); },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    // 6: Comms EQ Mode
    p.push_back({
        6, "Comms EQ Mode", "Filter", 0.0, 2.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setCommsFilterMode(static_cast<m7880::CommsFilterMode>(static_cast<int>(val))); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getCommsFilterMode()); },
        [](double v) {
            int m = static_cast<int>(v);
            if (m == 0) return "Flat (Wideband)";
            if (m == 1) return "Broadcast (150Hz-7.5kHz)";
            return "Telecom (300Hz-3.4kHz)";
        },
        nullptr
    });
    // 7: Speaker Mode
    p.push_back({
        7, "Speaker Mode", "Monitoring", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setSpeakerMode(static_cast<m7880::SpeakerCabMode>(static_cast<int>(val))); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getSpeakerMode()); },
        [](double v) { return (v >= 0.5) ? "Station Speaker (980Hz Res)" : "Headset (Direct)"; },
        nullptr
    });
    // 8: Mic Source
    p.push_back({
        8, "Mic Source", "Input", 0.0, 2.0, 2.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setMicSource(static_cast<m7880::MicSourceMode>(static_cast<int>(val))); },
        [](engine::SharedPluginFrame* f) { return static_cast<double>(static_cast<m7880::M7880PluginProcessor*>(f)->getMicSource()); },
        [](double v) {
            int s = static_cast<int>(v);
            if (s == 0) return "Ext Sidechain (Ch 3/4)";
            if (s == 1) return "Main Left (Mono Mic)";
            return "Test Speech Generator";
        },
        nullptr
    });
    // 9: Call Chime
    p.push_back({
        9, "Call Chime", "Signaling", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { if (val >= 0.5) static_cast<m7880::M7880PluginProcessor*>(f)->triggerCallChime(); },
        [](engine::SharedPluginFrame* f) { return static_cast<m7880::M7880PluginProcessor*>(f)->isCallChimeActive() ? 1.0 : 0.0; },
        [](double v) { return (v >= 0.5) ? "CHIME!" : "Idle"; },
        nullptr
    });
    // 10: Bypass
    p.push_back({
        10, "Bypass", "Utility", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_BYPASS | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setBypass(val >= 0.5); },
        [](engine::SharedPluginFrame* f) { return static_cast<m7880::M7880PluginProcessor*>(f)->getBypass() ? 1.0 : 0.0; },
        [](double v) { return (v >= 0.5) ? "Bypassed" : "Active"; },
        nullptr
    });
    // 11: PTT Latch Mode
    p.push_back({
        11, "PTT Mode", "Control", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setPttLatchMode(val >= 0.5); },
        [](engine::SharedPluginFrame* f) { return static_cast<m7880::M7880PluginProcessor*>(f)->getPttLatchMode() ? 1.0 : 0.0; },
        [](double v) { return (v >= 0.5) ? "Latch Toggle" : "Momentary"; },
        nullptr
    });
    // 12: Mechanical Clicks
    p.push_back({
        12, "Mech Clicks", "Control", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setMechanicalClicks(val >= 0.5); },
        [](engine::SharedPluginFrame* f) { return static_cast<m7880::M7880PluginProcessor*>(f)->getMechanicalClicks() ? 1.0 : 0.0; },
        [](double v) { return (v >= 0.5) ? "Enabled" : "Disabled"; },
        nullptr
    });

    const char* const kKeyNames[10] = { "DIR", "PROD", "CAM1", "CAM2", "SND", "IFB1", "CR1", "STU1", "HOST", "ALL" };
    for (uint32_t k = 0; k < 10; ++k) {
        char nameBuf[64];
        std::snprintf(nameBuf, sizeof(nameBuf), "Key %u (%s) Talk", k + 1, kKeyNames[k]);
        p.push_back({
            13 + k, nameBuf, "Keypad Talk", 0.0, 1.0, 0.0,
            CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
            [k](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setKeyTalk(k, val >= 0.5); },
            [k](engine::SharedPluginFrame* f) { return static_cast<m7880::M7880PluginProcessor*>(f)->getKey(k).talkActive ? 1.0 : 0.0; },
            [](double v) { return (v >= 0.5) ? "TALK" : "Off"; },
            nullptr
        });
    }

    for (uint32_t k = 0; k < 10; ++k) {
        char nameBuf[64];
        std::snprintf(nameBuf, sizeof(nameBuf), "Key %u (%s) Listen", k + 1, kKeyNames[k]);
        const double defVal = (k == 0 || k == 1) ? 1.0 : 0.0;
        p.push_back({
            23 + k, nameBuf, "Keypad Listen", 0.0, 1.0, defVal,
            CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
            [k](engine::SharedPluginFrame* f, double val) { static_cast<m7880::M7880PluginProcessor*>(f)->setKeyListen(k, val >= 0.5); },
            [k](engine::SharedPluginFrame* f) { return static_cast<m7880::M7880PluginProcessor*>(f)->getKey(k).listenActive ? 1.0 : 0.0; },
            [](double v) { return (v >= 0.5) ? "LISTEN" : "Mute"; },
            nullptr
        });
    }

    return p;
}

std::vector<ParameterInfo> buildM467Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Threshold", "Dynamics", -50.0, 10.0, -30.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m467::M467PluginProcessor*>(f)->setThresholdDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Attenuation", "Dynamics", 10.0, 60.0, 40.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m467::M467PluginProcessor*>(f)->setAttenuationDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Release", "Dynamics", 50.0, 5000.0, 500.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m467::M467PluginProcessor*>(f)->setReleaseSec(static_cast<float>(val * 0.001)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f ms", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "Attack", "Dynamics", 0.1, 20.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m467::M467PluginProcessor*>(f)->setAttackMs(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f ms", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "Key HPF", "Sidechain", 20.0, 1000.0, 80.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m467::M467PluginProcessor*>(f)->setKeyHpfFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "Gate In", "Master", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m467::M467PluginProcessor*>(f)->setGateIn(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "ACTIVE" : "BYPASS"; },
        nullptr
    });
    p.push_back({
        6, "Fast Attack", "Dynamics", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m467::M467PluginProcessor*>(f)->setFastAttack(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "0.2ms FAST" : "NORM"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildXTM4Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Ballistics Style", "Movement", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto style = static_cast<engine::MeterMovementStyle>(std::clamp(static_cast<int>(val), 0, 2));
            static_cast<xtm4::XTM4PluginProcessor*>(f)->setBallisticsStyle(style);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "Traditional Simpson", "Peak (PPM)", "Modern (Sifam)" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        1, "Input Source", "Routing", 0.0, 3.0, 2.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto src = static_cast<xtm4::Xtm4InputSource>(std::clamp(static_cast<int>(val), 0, 3));
            static_cast<xtm4::XTM4PluginProcessor*>(f)->setInputSource(src);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 3);
            const char* names[] = { "Channel A", "Channel B", "Stereo (A1)", "AES Digital" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        2, "Calibrated Level", "Calibration", -60.0, 30.0, 4.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm4::XTM4PluginProcessor*>(f)->setReferenceLevelDbu(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dBu", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "Attenuator", "Calibration", -30.0, 0.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm4::XTM4PluginProcessor*>(f)->setTestAttenDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "Mute", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm4::XTM4PluginProcessor*>(f)->setMute(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "MUTED" : "ON"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildXTM51Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Ballistics Style", "Movement", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto style = static_cast<engine::MeterMovementStyle>(std::clamp(static_cast<int>(val), 0, 2));
            static_cast<xtm51::XTM51PluginProcessor*>(f)->setBallisticsStyle(style);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "Traditional Simpson", "Peak (PPM)", "Modern (Sifam)" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        1, "Input Source", "Routing", 0.0, 3.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto src = static_cast<xtm51::Xtm51InputSource>(std::clamp(static_cast<int>(val), 0, 3));
            static_cast<xtm51::XTM51PluginProcessor*>(f)->setInputSource(src);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 3);
            const char* names[] = { "Front 5.1 (A0)", "Rear DB25 (A1)", "AES Digital", "SDI Embedded" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        2, "Phase Correlator Pair", "Metering", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto mode = static_cast<xtm51::CorrelationPairMode>(std::clamp(static_cast<int>(val), 0, 2));
            static_cast<xtm51::XTM51PluginProcessor*>(f)->setCorrelationMode(mode);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 2);
            const char* names[] = { "Front L / R", "Surround Ls / Rs", "Center / LFE" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        3, "Calibrated Level", "Calibration", -60.0, 30.0, 4.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm51::XTM51PluginProcessor*>(f)->setReferenceLevelDbu(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dBu", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "Attenuator", "Calibration", -30.0, 0.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm51::XTM51PluginProcessor*>(f)->setTestAttenDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "LFE 120Hz Filter", "LFE", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm51::XTM51PluginProcessor*>(f)->setLfeFilterEnabled(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "120Hz LP ON" : "BYPASS"; },
        nullptr
    });
    p.push_back({
        6, "Mute", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm51::XTM51PluginProcessor*>(f)->setMute(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "MUTED" : "ON"; },
        nullptr
    });
    return p;
}

std::vector<ParameterInfo> buildR6400Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Matrix Density", "Matrix", 0.0, 3.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto d = static_cast<r6400::MatrixDensity>(std::clamp(static_cast<int>(val), 0, 3));
            static_cast<r6400::R6400PluginProcessor*>(f)->setMatrixDensity(d);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 3);
            const char* names[] = { "8x8 Matrix", "16x16 Matrix", "32x32 Matrix", "64x64 Matrix" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        1, "Selected Destination", "Control", 1.0, 64.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            size_t dst = static_cast<size_t>(std::clamp(static_cast<int>(val - 1.0), 0, 63));
            static_cast<r6400::R6400PluginProcessor*>(f)->setSelectedDest(dst);
        },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "DST %02d", static_cast<int>(v)); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Selected Source", "Control", 0.0, 64.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            size_t src = (val < 0.5) ? static_cast<size_t>(-1) : static_cast<size_t>(std::clamp(static_cast<int>(val - 1.0), 0, 63));
            static_cast<r6400::R6400PluginProcessor*>(f)->setSelectedSource(src);
        },
        nullptr,
        [](double v) {
            if (v < 0.5) return std::string("DISCONNECT");
            char buf[32]; std::snprintf(buf, sizeof(buf), "SRC %02d", static_cast<int>(v)); return std::string(buf);
        },
        nullptr
    });
    p.push_back({
        3, "TAKE", "Control", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            if (val >= 0.5) {
                auto* proc = static_cast<r6400::R6400PluginProcessor*>(f);
                proc->executeTake();
            }
        },
        nullptr,
        [](double v) { return (v >= 0.5) ? "TAKE EXECUTED" : "ARMED/READY"; },
        nullptr
    });
    p.push_back({
        4, "Salvo Recall", "Salvo", 1.0, 8.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            size_t idx = static_cast<size_t>(std::clamp(static_cast<int>(val - 1.0), 0, 7));
            static_cast<r6400::R6400PluginProcessor*>(f)->recallSalvo(idx);
        },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "SALVO %d", static_cast<int>(v)); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "Destination Lock", "Security", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto* proc = static_cast<r6400::R6400PluginProcessor*>(f);
            proc->setDestinationLock(proc->getSelectedDest(), val >= 0.5);
        },
        nullptr,
        [](double v) { return (v >= 0.5) ? "LOCKED / PROTECTED" : "UNLOCKED"; },
        nullptr
    });
    p.push_back({
        6, "Crossfade Time", "DSP", 0.5, 50.0, 5.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<r6400::R6400PluginProcessor*>(f)->setCrossfadeTimeMs(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f ms", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        7, "Master Trim", "Master", -24.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<r6400::R6400PluginProcessor*>(f)->setMasterTrimDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        8, "Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<r6400::R6400PluginProcessor*>(f)->setBypass(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "BYPASS" : "ACTIVE"; },
        nullptr
    });
    return p;
}

// 16. M466 Compressor / Limiter Parameters
std::vector<ParameterInfo> buildM466Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Limiter Threshold", "Limiter", 0.0, 20.0, 10.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setLimiterThreshold(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Comp Threshold", "Compressor", -20.0, 0.0, -10.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setCompThreshold(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Sensitivity", "Input", -10.0, 8.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setSensDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "Limiter Release", "Limiter", 0.1, 5.0, 0.5,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setLimiterRelease(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.2f s", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "De-Ess Frequency", "Sidechain", 1000.0, 6000.0, 3500.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setDeEssFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "Comp Slope", "Compressor", 1.5, 5.0, 2.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setCompSlope(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f:1", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        6, "Comp Release", "Compressor", 0.2, 5.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setCompRelease(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.2f s", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        7, "Limiter In", "Limiter", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setLimiterIn(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "LIM IN" : "LIM OUT"; },
        nullptr
    });
    p.push_back({
        8, "De-Esser In", "Sidechain", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setDeEssIn(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "DS ENGAGED" : "DS BYPASS"; },
        nullptr
    });
    p.push_back({
        9, "Meter GR/VU", "Meter", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setGrVuMode(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "VU MODE" : "GR MODE"; },
        nullptr
    });
    p.push_back({
        10, "Comp In", "Compressor", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setCompIn(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "COMP IN" : "COMP OUT"; },
        nullptr
    });
    p.push_back({
        11, "Insert In", "Master", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m466::M466PluginProcessor*>(f)->setInsertIn(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "INSERT ACTIVE" : "BYPASS"; },
        nullptr
    });
    return p;
}

// 17. M468 De-Esser Parameters
std::vector<ParameterInfo> buildM468Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "DS Frequency", "Filter", 1000.0, 10000.0, 5000.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setDsFreq(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f Hz", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Q / Bandwidth", "Filter", 0.7, 4.0, 1.5,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setFilterQ(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "Q %.2f", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        2, "Threshold", "Dynamics", -30.0, 10.0, -12.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setThreshold(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        3, "Depth", "Dynamics", 0.0, 20.0, 8.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setDepth(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        4, "Release Time", "Dynamics", 0.02, 0.25, 0.08,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setRelease(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.0f ms", v * 1000.0); return std::string(buf); },
        nullptr
    });
    p.push_back({
        5, "DS In", "Control", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setDsIn(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "ACTIVE" : "BYPASS"; },
        nullptr
    });
    p.push_back({
        6, "Sidechain Listen", "Monitor", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setListenMode(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "LISTEN (SC)" : "AUDIO"; },
        nullptr
    });
    p.push_back({
        7, "Split / Wideband", "Mode", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setMode(val >= 0.5 ? m468::DeEssMode::SplitBand : m468::DeEssMode::Wideband); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "SPLIT-BAND" : "WIDEBAND"; },
        nullptr
    });
    p.push_back({
        8, "Insert In", "Master", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<m468::M468PluginProcessor*>(f)->setInsertIn(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "INSERT" : "TRUE BYPASS"; },
        nullptr
    });
    return p;
}

// 18. XTM-32 Precision Matrix Meter Bridge Parameters
std::vector<ParameterInfo> buildXTM32Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Master Trim", "Master", -24.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm32::XTM32PluginProcessor*>(f)->setMasterTrimDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Ballistics Style", "Ballistics", 0.0, 3.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto style = static_cast<engine::MeterMovementStyle>(std::clamp(static_cast<int>(val), 0, 3));
            static_cast<xtm32::XTM32PluginProcessor*>(f)->setBallisticsStyle(style);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 3);
            const char* names[] = { "Traditional Simpson", "Dual Movement (VU+PPM)", "Taut-Band Fast", "PPM Peak Only" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        2, "Mute", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm32::XTM32PluginProcessor*>(f)->setMute(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "MUTED" : "UNMUTED"; },
        nullptr
    });
    return p;
}

// 19. XTM-64 High-Density Matrix Meter Bridge Parameters
std::vector<ParameterInfo> buildXTM64Params() {
    std::vector<ParameterInfo> p;
    p.push_back({
        0, "Master Trim", "Master", -24.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm64::XTM64PluginProcessor*>(f)->setMasterTrimDb(static_cast<float>(val)); },
        nullptr,
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf); },
        nullptr
    });
    p.push_back({
        1, "Ballistics Style", "Ballistics", 0.0, 3.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            auto style = static_cast<engine::MeterMovementStyle>(std::clamp(static_cast<int>(val), 0, 3));
            static_cast<xtm64::XTM64PluginProcessor*>(f)->setBallisticsStyle(style);
        },
        nullptr,
        [](double v) {
            int idx = std::clamp(static_cast<int>(v), 0, 3);
            const char* names[] = { "Traditional Simpson", "Dual Movement (VU+PPM)", "Taut-Band Fast", "PPM Peak Only" };
            return std::string(names[idx]);
        },
        nullptr
    });
    p.push_back({
        2, "Mute", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) { static_cast<xtm64::XTM64PluginProcessor*>(f)->setMute(val >= 0.5); },
        nullptr,
        [](double v) { return (v >= 0.5) ? "MUTED" : "UNMUTED"; },
        nullptr
    });
    return p;
}

// 20. R257-1 Announce Turret Parameters
std::vector<ParameterInfo> buildR257Params() {
    std::vector<ParameterInfo> p;
    // 0: Mic On
    p.push_back({
        0, "Mic On", "Microphone", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            if (val >= 0.5) static_cast<r257::R257PluginProcessor*>(f)->setMicState(true);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<r257::R257PluginProcessor*>(f)->getMicState() ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "ON (LIVE)" : "STANDBY"; },
        nullptr
    });
    // 1: Mic Off
    p.push_back({
        1, "Mic Off", "Microphone", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            if (val >= 0.5) static_cast<r257::R257PluginProcessor*>(f)->setMicState(false);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<r257::R257PluginProcessor*>(f)->getMicState() ? 0.0 : 1.0;
        },
        [](double v) { return (v >= 0.5) ? "OFF" : "LIVE"; },
        nullptr
    });
    // 2: Talkback
    p.push_back({
        2, "Talkback", "Intercom", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setTalkback(val >= 0.5);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<r257::R257PluginProcessor*>(f)->getTalkback() ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "ACTIVE" : "IDLE"; },
        nullptr
    });
    // 3: Monitor Level
    p.push_back({
        3, "Monitor Level", "Monitoring", -60.0, 6.0, -6.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setMonitorLevelDb(static_cast<float>(val));
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<double>(static_cast<r257::R257PluginProcessor*>(f)->getMonitorLevelDb());
        },
        [](double v) {
            if (v <= -59.5) return std::string("OFF (-inf)");
            char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf);
        },
        nullptr
    });
    // 4: Headset Level
    p.push_back({
        4, "Headset Level", "Monitoring", -60.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setHeadsetLevelDb(static_cast<float>(val));
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<double>(static_cast<r257::R257PluginProcessor*>(f)->getHeadsetLevelDb());
        },
        [](double v) {
            if (v <= -59.5) return std::string("OFF (-inf)");
            char buf[32]; std::snprintf(buf, sizeof(buf), "%+.1f dB", v); return std::string(buf);
        },
        nullptr
    });
    // 5: Cough Mute
    p.push_back({
        5, "Cough Mute", "Microphone", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setCoughMute(val >= 0.5);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<r257::R257PluginProcessor*>(f)->getCoughMute() ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "MUTED" : "UNMUTED"; },
        nullptr
    });
    // 6: Mic Preamp Gain
    p.push_back({
        6, "Mic Preamp Gain", "Microphone", 0.0, 30.0, 12.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setMicPreampGainDb(static_cast<float>(val));
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<double>(static_cast<r257::R257PluginProcessor*>(f)->getMicPreampGainDb());
        },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "+%.1f dB", v); return std::string(buf); },
        nullptr
    });
    // 7: HPF Rumble Filter
    p.push_back({
        7, "HPF 80Hz", "Microphone", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setHpfRumble(val >= 0.5);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<r257::R257PluginProcessor*>(f)->getHpfRumble() ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "80 Hz HPF IN" : "HPF BYPASS"; },
        nullptr
    });
    // 8: Speaker Auto Mute Interlock
    p.push_back({
        8, "Speaker Auto Mute", "Monitoring", 0.0, 1.0, 1.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setMonitorAutoMute(val >= 0.5);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<r257::R257PluginProcessor*>(f)->getMonitorAutoMute() ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "ENABLED" : "DISABLED"; },
        nullptr
    });
    // 9: TB Ducking Depth
    p.push_back({
        9, "TB Duck Depth", "Intercom", -40.0, 0.0, -20.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setTbDuckingDepthDb(static_cast<float>(val));
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<double>(static_cast<r257::R257PluginProcessor*>(f)->getTbDuckingDepthDb());
        },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });
    // 10: Bypass
    p.push_back({
        10, "Bypass", "Master", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<r257::R257PluginProcessor*>(f)->setBypass(val >= 0.5);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<r257::R257PluginProcessor*>(f)->getBypass() ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "BYPASS" : "ACTIVE"; },
        nullptr
    });

    // 11..18: 8 Source Select buttons
    const char* srcNames[] = { "1: PGM", "2: AUD", "3: AUX", "4: AIR", "5: CUE", "6: CR", "7: EXT 1", "8: EXT 2" };
    for (int i = 0; i < 8; ++i) {
        uint32_t pId = static_cast<uint32_t>(11 + i);
        p.push_back({
            pId, srcNames[i], "Sources", 0.0, 1.0, (i == 0) ? 1.0 : 0.0,
            CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
            [i](engine::SharedPluginFrame* f, double val) {
                if (val >= 0.5) static_cast<r257::R257PluginProcessor*>(f)->setSourceSelect(i);
            },
            [i](engine::SharedPluginFrame* f) {
                return (static_cast<r257::R257PluginProcessor*>(f)->getSourceSelect() == i) ? 1.0 : 0.0;
            },
            [](double v) { return (v >= 0.5) ? "SELECTED" : "OFF"; },
            nullptr
        });
    }

    return p;
}

std::vector<ParameterInfo> buildM405DParams() {
    std::vector<ParameterInfo> p;

    // 0: Range Attenuator (-50 to +30 dBm in 2 dB steps)
    p.push_back({
        0, "Range Attenuator", "Metering", -50.0, 30.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<m405d::M405DPluginProcessor*>(f)->setRangeDbm(static_cast<float>(val));
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<double>(static_cast<m405d::M405DPluginProcessor*>(f)->getRangeDbm());
        },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%+.0f dBm", v); return std::string(buf); },
        nullptr
    });

    // 1: Input Select (0: Input A, 1: Input B)
    p.push_back({
        1, "Input Select", "Routing", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<m405d::M405DPluginProcessor*>(f)->setInputSource(val >= 0.5 ? m405d::M405dInputSource::InputB : m405d::M405dInputSource::InputA);
        },
        [](engine::SharedPluginFrame* f) {
            return (static_cast<m405d::M405DPluginProcessor*>(f)->getInputSource() == m405d::M405dInputSource::InputB) ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "INPUT B" : "INPUT A"; },
        nullptr
    });

    // 2: Input Impedance (0: Bridge 20k, 1: 600 ohm, 2: 150 ohm)
    p.push_back({
        2, "Input Impedance", "Impedance", 0.0, 2.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            int z = static_cast<int>(std::round(val));
            static_cast<m405d::M405DPluginProcessor*>(f)->setImpedance(static_cast<m405d::M405dImpedance>(z));
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<double>(static_cast<int>(static_cast<m405d::M405DPluginProcessor*>(f)->getImpedance()));
        },
        [](double v) {
            int z = static_cast<int>(std::round(v));
            if (z == 1) return "600 OHM";
            if (z == 2) return "150 OHM";
            return "BRIDGE 20k";
        },
        nullptr
    });

    // 3: High Pass Filter (250 Hz 24 dB/oct)
    p.push_back({
        3, "High Pass Filter", "Filter", 0.0, 1.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<m405d::M405DPluginProcessor*>(f)->setHpFilter(val >= 0.5);
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<m405d::M405DPluginProcessor*>(f)->getHpFilter() ? 1.0 : 0.0;
        },
        [](double v) { return (v >= 0.5) ? "HPF 250Hz IN" : "HPF BYPASS"; },
        nullptr
    });

    // 4: Headset Monitor Gain (-60 to +12 dB)
    p.push_back({
        4, "Headset Volume", "Monitor", -60.0, 12.0, 0.0,
        CLAP_PARAM_IS_AUTOMATABLE,
        [](engine::SharedPluginFrame* f, double val) {
            static_cast<m405d::M405DPluginProcessor*>(f)->setHeadsetGainDb(static_cast<float>(val));
        },
        [](engine::SharedPluginFrame* f) {
            return static_cast<double>(static_cast<m405d::M405DPluginProcessor*>(f)->getHeadsetGainDb());
        },
        [](double v) { char buf[32]; std::snprintf(buf, sizeof(buf), "%.1f dB", v); return std::string(buf); },
        nullptr
    });

    return p;
}

} // anonymous namespace

uint32_t getModuleCount() {
    return 21;
}

const clap_plugin_descriptor_t* getDescriptor(uint32_t index) {
    return (index < 21) ? s_all_descriptors[index] : nullptr;
}

const clap_plugin_descriptor_t* getDescriptorById(const char* id) {
    if (!id) return nullptr;
    for (uint32_t i = 0; i < 21; ++i) {
        if (std::strcmp(s_all_descriptors[i]->id, id) == 0) {
            return s_all_descriptors[i];
        }
    }
    return nullptr;
}

int findModuleIndexById(const char* id) {
    if (!id) return -1;
    for (uint32_t i = 0; i < 20; ++i) {
        if (std::strcmp(s_all_descriptors[i]->id, id) == 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

ClapPluginInstance* createPluginInstance(uint32_t index, const clap_host_t* host) {
    ClapPluginInstance* inst = nullptr;
    switch (index) {
        case 0:
            inst = new ClapPluginInstance(
                &s_desc_m404, host,
                []() { return std::make_unique<m404::M404PluginProcessor>(); },
                buildM404Params(),
                0
            );
            break;
        case 1:
            inst = new ClapPluginInstance(
                &s_desc_m402, host,
                []() { return std::make_unique<m402::M402PluginProcessor>(); },
                buildM402Params(),
                1
            );
            break;
        case 2:
            inst = new ClapPluginInstance(
                &s_desc_m462a, host,
                []() { return std::make_unique<m462a::M462APluginProcessor>(); },
                buildM462AParams(),
                2
            );
            break;
        case 3:
            inst = new ClapPluginInstance(
                &s_desc_m462b, host,
                []() { return std::make_unique<m462b::M462BPluginProcessor>(); },
                buildM462BParams(),
                3
            );
            break;
        case 4:
            inst = new ClapPluginInstance(
                &s_desc_m522b, host,
                []() { return std::make_unique<m522b::M522BPluginProcessor>(); },
                buildM522BParams(),
                4
            );
            break;
        case 5:
            inst = new ClapPluginInstance(
                &s_desc_m406, host,
                []() { return std::make_unique<m406::M406PluginProcessor>(); },
                buildM406Params(),
                5
            );
            break;
        case 6:
            inst = new ClapPluginInstance(
                &s_desc_m480, host,
                []() { return std::make_unique<m480::M480PluginProcessor>(); },
                buildM480Params(),
                6
            );
            break;
        case 7:
            inst = new ClapPluginInstance(
                &s_desc_m4141, host,
                []() { return std::make_unique<m4141::M4141PluginProcessor>(); },
                buildM4141Params(),
                7
            );
            break;
        case 8:
            inst = new ClapPluginInstance(
                &s_desc_pod22, host,
                []() { return std::make_unique<pod22::POD22PluginProcessor>(); },
                buildPOD22Params(),
                8
            );
            break;
        case 9:
            inst = new ClapPluginInstance(
                &s_desc_master, host,
                []() { return std::make_unique<master_strip::MasterChannelStripProcessor>(); },
                buildMasterParams(),
                9
            );
            break;
        case 10:
            inst = new ClapPluginInstance(
                &s_desc_m7880, host,
                []() { return std::make_unique<m7880::M7880PluginProcessor>(); },
                buildM7880Params(),
                10
            );
            break;
        case 11:
            inst = new ClapPluginInstance(
                &s_desc_m467, host,
                []() { return std::make_unique<m467::M467PluginProcessor>(); },
                buildM467Params(),
                11
            );
            break;
        case 12:
            inst = new ClapPluginInstance(
                &s_desc_xtm4, host,
                []() { return std::make_unique<xtm4::XTM4PluginProcessor>(); },
                buildXTM4Params(),
                12
            );
            break;
        case 13:
            inst = new ClapPluginInstance(
                &s_desc_xtm51, host,
                []() { return std::make_unique<xtm51::XTM51PluginProcessor>(); },
                buildXTM51Params(),
                13
            );
            break;
        case 14:
            inst = new ClapPluginInstance(
                &s_desc_r6400, host,
                []() { return std::make_unique<r6400::R6400PluginProcessor>(); },
                buildR6400Params(),
                14
            );
            break;
        case 15:
            inst = new ClapPluginInstance(
                &s_desc_m466, host,
                []() { return std::make_unique<m466::M466PluginProcessor>(); },
                buildM466Params(),
                15
            );
            break;
        case 16:
            inst = new ClapPluginInstance(
                &s_desc_m468, host,
                []() { return std::make_unique<m468::M468PluginProcessor>(); },
                buildM468Params(),
                16
            );
            break;
        case 17:
            inst = new ClapPluginInstance(
                &s_desc_xtm32, host,
                []() { return std::make_unique<xtm32::XTM32PluginProcessor>(); },
                buildXTM32Params(),
                17
            );
            break;
        case 18:
            inst = new ClapPluginInstance(
                &s_desc_xtm64, host,
                []() { return std::make_unique<xtm64::XTM64PluginProcessor>(); },
                buildXTM64Params(),
                18
            );
            break;
        case 19:
            inst = new ClapPluginInstance(
                &s_desc_r257, host,
                []() { return std::make_unique<r257::R257PluginProcessor>(); },
                buildR257Params(),
                19
            );
            break;
        case 20:
            inst = new ClapPluginInstance(
                &s_desc_m405d, host,
                []() { return std::make_unique<m405d::M405DPluginProcessor>(); },
                buildM405DParams(),
                20
            );
            break;
        default:
            return nullptr;
    }

    if (inst) {
        inst->setGuiAdapter(std::make_unique<ClapGuiAdapter>(inst, index));
    }
    return inst;
}

ClapPluginInstance* createPluginInstanceById(const char* id, const clap_host_t* host) {
    int idx = findModuleIndexById(id);
    return (idx >= 0) ? createPluginInstance(static_cast<uint32_t>(idx), host) : nullptr;
}

} // namespace wbs::clap
