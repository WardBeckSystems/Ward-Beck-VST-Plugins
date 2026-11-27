#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>

namespace wbs::r257 {

R257PluginProcessor::R257PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck R257-1 Announce Turret", "R257") {
    defaultOversampling_ = engine::OversamplingRate::None;
}

void R257PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t /*numChannels*/) {
    micGainRamp_ = micOn_ ? 1.0f : 0.0f;
    duckRamp_ = 0.0f;
    currentDuckDb_ = 0.0f;
    monitorSpeakerMuted_ = false;

    micHpfFilter_.prepare(hostRate);
    micHpfFilter_.update(80.0, 0.707, 0.0, engine::FilterType::HighPass18dB);

    testTonePhase_ = 0.0;
    meterMicPeak_ = 0.0f;
    meterHeadsetPeak_ = 0.0f;
    meterMonitorPeak_ = 0.0f;

    updateParametersFromHost();
}

void R257PluginProcessor::releaseModule() {
    micHpfFilter_.reset();
    micGainRamp_ = 0.0f;
    duckRamp_ = 0.0f;
}

void R257PluginProcessor::updateParametersFromHost() noexcept {
    const float rate = static_cast<float>(sampleRate_ > 0.0 ? sampleRate_ : 48000.0);

    // Clickless optical ramp (~5ms)
    alphaMicRamp_ = 1.0f - std::exp(-1.0f / (0.005f * rate));

    // Ducking ballistics: fast attack (~2ms), smooth decay (~150ms)
    alphaDuckAttack_ = 1.0f - std::exp(-1.0f / (0.002f * rate));
    alphaDuckRelease_ = std::exp(-1.0f / (0.150f * rate));

    micHpfFilter_.update(80.0, 0.707, 0.0, engine::FilterType::HighPass18dB);
}

void R257PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (bypass_) return;

    const float preGainLinear = std::pow(10.0f, micPreampGainDb_ / 20.0f);
    const float monitorLinear = std::pow(10.0f, monitorLevelDb_ / 20.0f);
    const float headsetLinear = std::pow(10.0f, headsetLevelDb_ / 20.0f);
    const float duckMinLinear = std::pow(10.0f, tbDuckingDepthDb_ / 20.0f);

    // Target mic state: ON only if micOn_ is true AND not in cough mute AND not in talkback
    const float targetMicGain = (micOn_ && !coughMute_ && !talkbackActive_) ? 1.0f : 0.0f;

    // Target duck state: full duck (1.0) when talkback is active
    const float targetDuck = talkbackActive_ ? 1.0f : 0.0f;

    // Monitor speaker interlock: auto-mute when mic is live
    const bool shouldMuteMonitor = monitorAutoMute_ && (micOn_ && !coughMute_);
    monitorSpeakerMuted_ = shouldMuteMonitor;

    const size_t numChannels = slice.numChannels;
    const size_t numSamples = slice.numSamples;

    float* ch0 = (numChannels > 0) ? slice.getChannelPointer(0) : nullptr;
    float* ch1 = (numChannels > 1) ? slice.getChannelPointer(1) : nullptr;

    const double phaseInc = 440.0 * 2.0 * M_PI / (sampleRate_ > 0.0 ? sampleRate_ : 48000.0);

    for (size_t i = 0; i < numSamples; ++i) {
        // Update smooth optical envelopes
        micGainRamp_ += alphaMicRamp_ * (targetMicGain - micGainRamp_);

        if (targetDuck > duckRamp_) {
            duckRamp_ += alphaDuckAttack_ * (targetDuck - duckRamp_);
        } else {
            duckRamp_ = targetDuck + alphaDuckRelease_ * (duckRamp_ - targetDuck);
        }

        // Effective ducking attenuation for headset program feed
        const float duckMultiplier = (1.0f - duckRamp_) + duckRamp_ * duckMinLinear;

        // 1. Microphone Channel Processing (Ch 0)
        float micIn = ch0 ? ch0[i] : 0.0f;

        // High-Pass Rumble Filter
        if (hpfRumble_) {
            micIn = micHpfFilter_.processSample(micIn);
        }

        // Preamp gain + Discrete Transformer Saturation
        float micAmplified = micIn * preGainLinear;
        micAmplified = std::tanh(micAmplified * 0.95f) * 1.05f;

        // Gated / Switched mic output to console program
        const float liveMicOut = micAmplified * micGainRamp_;

        // 2. Monitoring & Headset Processing (Ch 1)
        float pgmIn = ch1 ? ch1[i] : (ch0 ? ch0[i] : 0.0f);

        // If host input is silent, synthesize a gentle test presence for source audition
        if (std::abs(pgmIn) < 0.0001f) {
            testTonePhase_ += phaseInc;
            if (testTonePhase_ > 2.0 * M_PI) testTonePhase_ -= 2.0 * M_PI;
            pgmIn = static_cast<float>(0.15 * std::sin(testTonePhase_));
        }

        // Headphone audio: Program ducked + Talkback sidetone when T/B active
        float headsetAudio = pgmIn * duckMultiplier;
        if (talkbackActive_) {
            headsetAudio += micAmplified * 0.35f; // Sidetone into headset during talkback
        }
        headsetAudio *= headsetLinear;

        // Monitor speaker audio: Cut by -60 dB when mic is active to eliminate acoustic feedback
        float monitorAudio = pgmIn * monitorLinear;
        if (shouldMuteMonitor) {
            monitorAudio *= 0.001f; // -60 dB feedback kill
        }

        // Write outputs: Ch 0 = Live Mic to Console, Ch 1 = Headphone/Monitor
        if (ch0) ch0[i] = liveMicOut;
        if (ch1) ch1[i] = headsetAudio;
    }

    currentDuckDb_ = 20.0f * std::log10(std::max(0.001f, (1.0f - duckRamp_) + duckRamp_ * duckMinLinear));
}

void R257PluginProcessor::updateMeters(const engine::AudioBlock& audioBlock) noexcept {
    float pkMic = 0.0f;
    float pkHeadset = 0.0f;
    float pkMonitor = 0.0f;

    const size_t numSamples = audioBlock.numSamples;
    const float* ch0 = (audioBlock.numChannels > 0) ? audioBlock.getChannelPointer(0) : nullptr;
    const float* ch1 = (audioBlock.numChannels > 1) ? audioBlock.getChannelPointer(1) : nullptr;

    for (size_t i = 0; i < numSamples; ++i) {
        if (ch0) pkMic = std::max(pkMic, std::abs(ch0[i]));
        if (ch1) pkHeadset = std::max(pkHeadset, std::abs(ch1[i]));
    }
    pkMonitor = monitorSpeakerMuted_ ? 0.0f : pkHeadset;

    meterMicPeak_ = pkMic;
    meterHeadsetPeak_ = pkHeadset;
    meterMonitorPeak_ = pkMonitor;
}

void R257PluginProcessor::setMicState(bool on) noexcept {
    micOn_ = on;
}

void R257PluginProcessor::setCoughMute(bool muted) noexcept {
    coughMute_ = muted;
}

void R257PluginProcessor::setTalkback(bool active) noexcept {
    talkbackActive_ = active;
}

void R257PluginProcessor::setMonitorLevelDb(float db) noexcept {
    monitorLevelDb_ = std::clamp(db, -60.0f, 6.0f);
}

void R257PluginProcessor::setHeadsetLevelDb(float db) noexcept {
    headsetLevelDb_ = std::clamp(db, -60.0f, 12.0f);
}

void R257PluginProcessor::setSourceSelect(int sourceIdx) noexcept {
    selectedSource_ = std::clamp(sourceIdx, 0, 7);
}

void R257PluginProcessor::setMicPreampGainDb(float gainDb) noexcept {
    micPreampGainDb_ = std::clamp(gainDb, 0.0f, 30.0f);
}

void R257PluginProcessor::setHpfRumble(bool enabled) noexcept {
    hpfRumble_ = enabled;
}

void R257PluginProcessor::setMonitorAutoMute(bool autoMute) noexcept {
    monitorAutoMute_ = autoMute;
}

void R257PluginProcessor::setTbDuckingDepthDb(float depthDb) noexcept {
    tbDuckingDepthDb_ = std::clamp(depthDb, -30.0f, -6.0f);
}

void R257PluginProcessor::setBypass(bool bypassed) noexcept {
    bypass_ = bypassed;
}

} // namespace wbs::r257
