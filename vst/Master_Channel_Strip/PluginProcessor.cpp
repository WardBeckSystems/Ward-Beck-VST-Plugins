#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>

namespace wbs::master_strip {

MasterChannelStripProcessor::MasterChannelStripProcessor()
    : engine::SharedPluginFrame("Ward-Beck Master Channel Strip", "WBS_STRIP") {
    defaultOversampling_ = engine::OversamplingRate::FourX;
}

void MasterChannelStripProcessor::prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) {
    for (size_t ch = 0; ch < numChannels; ++ch) {
        inputTransformer_[ch].prepare(hostRate);
        outputDriver_[ch].prepare(hostRate);

        hpfFilter_[ch].prepare(oversampledRate);
        lpfFilter_[ch].prepare(oversampledRate);

        for (size_t b = 0; b < 4; ++b) {
            eqBands_[ch][b].prepare(oversampledRate);
        }

        pwmComp_[ch].prepare(oversampledRate);
        limFastEnv_[ch] = 0.0f;
    }
    updateParametersFromHost();
}

void MasterChannelStripProcessor::releaseModule() {
    for (size_t ch = 0; ch < numChannels_; ++ch) {
        inputTransformer_[ch].reset();
        outputDriver_[ch].reset();
        for (size_t b = 0; b < 4; ++b) {
            eqBands_[ch][b].reset();
        }
    }
}

void MasterChannelStripProcessor::updateParametersFromHost() noexcept {
    for (size_t ch = 0; ch < numChannels_; ++ch) {
        hpfFilter_[ch].update(hpfFreq_, 0.707, 0.0, engine::FilterType::HighPass18dB);
        lpfFilter_[ch].update(lpfFreq_, 0.707, 0.0, engine::FilterType::LowPass18dB);

        // Configure default EQ bands
        eqBands_[ch][0].update(80.0, 0.707, 0.0, engine::FilterType::LowShelf);
        eqBands_[ch][1].update(400.0, 1.2, 0.0, engine::FilterType::PeakingBell);
        eqBands_[ch][2].update(3000.0, 1.2, 0.0, engine::FilterType::PeakingBell);
        eqBands_[ch][3].update(10000.0, 0.707, 0.0, engine::FilterType::HighShelf);

        pwmComp_[ch].setParameters(pwmThresh_, pwmRatio_, 0.005f, 0.250f, engine::PwmEngineMode::AuthenticPwmChopper);
    }
}

void MasterChannelStripProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (bypass_) return;

    for (size_t ch = 0; ch < slice.numChannels; ++ch) {
        float* channelData = slice.getChannelPointer(ch);

        for (size_t i = 0; i < slice.numSamples; ++i) {
            float s = channelData[i] * preampGainLinear_;
            if (phaseInvert_) s = -s;

            // 1. Preamp Iron Saturation
            s = inputTransformer_[ch].processSample(s, 1.0f, preampIronDrive_);

            // 2. High & Low Cut Filters
            s = hpfFilter_[ch].processSample(s);
            s = lpfFilter_[ch].processSample(s);

            auto processEq = [&](float in) {
                float eqOut = in;
                for (size_t b = 0; b < 4; ++b) {
                    eqOut = eqBands_[ch][b].processSample(eqOut);
                }
                return eqOut;
            };

            auto processDynamics = [&](float in) {
                float grDb = 0.0f;
                float dynOut = pwmComp_[ch].processSample(in, grDb);
                dynOut *= pwmMakeup_;
                compGrMeter_[ch] = grDb;

                // Limiter peak suppression
                float sc = std::abs(dynOut);
                if (sc > limFastEnv_[ch]) {
                    limFastEnv_[ch] += 0.2f * (sc - limFastEnv_[ch]);
                } else {
                    limFastEnv_[ch] *= 0.999f;
                }

                if (limFastEnv_[ch] > limThreshLinear_) {
                    dynOut *= (limThreshLinear_ / (limFastEnv_[ch] + 1e-6f));
                }
                return dynOut;
            };

            // 3. Routing Order Switch (EQ -> Dyn or Dyn -> EQ)
            if (routing_ == RoutingOrder::EqThenDynamics) {
                s = processEq(s);
                s = processDynamics(s);
            } else {
                s = processDynamics(s);
                s = processEq(s);
            }

            // 4. Output Driver & Master Fader
            s = outputDriver_[ch].processSample(s, 1.0f, 0.20f);
            s *= masterFaderLinear_;

            // 5. Stereo Panning & Master Bus Routing
            const float panNorm = (pan_ + 1.0f) * 0.5f;
            const float panGain = (ch == 0) ? std::cos(panNorm * 1.5707963f) : std::sin(panNorm * 1.5707963f);
            const bool busActive = (ch == 0) ? masterAssign_[0] : masterAssign_[1];

            channelData[i] = busActive ? (s * panGain * 1.4142f) : 0.0f;
        }
    }
}

void MasterChannelStripProcessor::updateMeters(const engine::AudioBlock& audioBlock) noexcept {
    for (size_t ch = 0; ch < audioBlock.numChannels; ++ch) {
        const float* data = audioBlock.getChannelPointer(ch);
        float peak = 0.0f;
        for (size_t i = 0; i < audioBlock.numSamples; ++i) {
            peak = std::max(peak, std::abs(data[i]));
        }
        outMeter_[ch] = (outMeter_[ch] * 0.90f) + (peak * 0.10f);
    }
}

void MasterChannelStripProcessor::setPreampGainDb(float gainDb) noexcept {
    preampGainLinear_ = std::pow(10.0f, gainDb / 20.0f);
}

void MasterChannelStripProcessor::setPreampDrive(float ironPercent) noexcept {
    preampIronDrive_ = std::clamp(ironPercent / 100.0f, 0.0f, 1.0f);
}

void MasterChannelStripProcessor::setEqCircuit(EqCircuitModel model) noexcept {
    eqModel_ = model;
}

void MasterChannelStripProcessor::setRouting(RoutingOrder routing) noexcept {
    routing_ = routing;
}

void MasterChannelStripProcessor::setMasterFaderDb(float faderDb) noexcept {
    masterFaderLinear_ = std::pow(10.0f, std::clamp(faderDb, -100.0f, 10.0f) / 20.0f);
}

void MasterChannelStripProcessor::setPhaseInvert(bool invert) noexcept {
    phaseInvert_ = invert;
}

void MasterChannelStripProcessor::setBypass(bool bypassed) noexcept {
    bypass_ = bypassed;
}

void MasterChannelStripProcessor::setHpfFrequency(float freqHz) noexcept {
    hpfFreq_ = std::clamp(freqHz, 20.0f, 400.0f);
}

void MasterChannelStripProcessor::setLpfFrequency(float freqHz) noexcept {
    lpfFreq_ = std::clamp(freqHz, 4000.0f, 25000.0f);
}

void MasterChannelStripProcessor::setPwmCompressor(float threshDb, float ratio, float makeupDb) noexcept {
    pwmThresh_ = threshDb;
    pwmRatio_ = ratio;
    pwmMakeup_ = std::pow(10.0f, makeupDb / 20.0f);
}

void MasterChannelStripProcessor::setLimiterThresholdDb(float threshDb) noexcept {
    limThreshLinear_ = std::pow(10.0f, std::clamp(threshDb, -18.0f, 0.0f) / 20.0f);
}

float MasterChannelStripProcessor::getInputMeter(size_t ch) const noexcept {
    return (ch < engine::kMaxChannels) ? inMeter_[ch] : 0.0f;
}

float MasterChannelStripProcessor::getOutputMeter(size_t ch) const noexcept {
    return (ch < engine::kMaxChannels) ? outMeter_[ch] : 0.0f;
}

float MasterChannelStripProcessor::getCompGrMeter(size_t ch) const noexcept {
    return (ch < engine::kMaxChannels) ? compGrMeter_[ch] : 0.0f;
}

} // namespace wbs::master_strip
