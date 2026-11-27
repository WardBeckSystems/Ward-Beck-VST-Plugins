#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>

namespace wbs::m480 {

M480PluginProcessor::M480PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck M480 Broadcast Limiter", "M480") {
    defaultOversampling_ = engine::OversamplingRate::FourX; // 4x oversampling for inter-sample peak protection
}

void M480PluginProcessor::prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) {
    for (size_t ch = 0; ch < numChannels; ++ch) {
        zenerClamp_[ch].prepare(hostRate);
        preEmphasisFilter_[ch].prepare(oversampledRate);
        fastEnv_[ch] = 0.0f;
        slowEnv_[ch] = 0.0f;
    }

    // Fast peak attack: 50 microseconds
    attackCoeff_ = 1.0f - std::exp(-1.0f / (0.000050f * static_cast<float>(oversampledRate)));
    updateParametersFromHost();
}

void M480PluginProcessor::releaseModule() {
    for (size_t ch = 0; ch < numChannels_; ++ch) {
        zenerClamp_[ch].reset();
        fastEnv_[ch] = 0.0f;
        slowEnv_[ch] = 0.0f;
    }
}

void M480PluginProcessor::updateParametersFromHost() noexcept {
    const float rate = static_cast<float>(sampleRate_ * static_cast<size_t>(defaultOversampling_));

    // Fast transient recovery: 30 ms
    alphaFast_ = std::exp(-1.0f / (0.030f * rate));

    // Slow program recovery: 1.5 seconds
    alphaSlow_ = std::exp(-1.0f / (1.500f * rate));

    for (size_t ch = 0; ch < numChannels_; ++ch) {
        if (preEmphasis_ == PreEmphasisMode::Microsec50) {
            preEmphasisFilter_[ch].update(3183.0, 0.707, 6.0, engine::FilterType::HighShelf);
        } else if (preEmphasis_ == PreEmphasisMode::Microsec75) {
            preEmphasisFilter_[ch].update(2122.0, 0.707, 8.0, engine::FilterType::HighShelf);
        }
    }
}

void M480PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (bypass_) return;

    bool clampedThisBlock = false;

    for (size_t ch = 0; ch < slice.numChannels; ++ch) {
        float* channelData = slice.getChannelPointer(ch);

        for (size_t i = 0; i < slice.numSamples; ++i) {
            float s = channelData[i] * driveLinear_;

            // Sidechain detection
            float sc = std::abs(s);
            if (preEmphasis_ != PreEmphasisMode::Off) {
                sc = std::abs(preEmphasisFilter_[ch].processSample(s));
            }

            // Dual time-constant ballistics
            if (sc > fastEnv_[ch]) {
                fastEnv_[ch] += attackCoeff_ * (sc - fastEnv_[ch]);
            } else {
                fastEnv_[ch] *= alphaFast_;
            }

            if (sc > slowEnv_[ch]) {
                slowEnv_[ch] += (attackCoeff_ * 0.1f) * (sc - slowEnv_[ch]);
            } else {
                slowEnv_[ch] *= alphaSlow_;
            }

            // Composite control voltage
            float env = 0.75f * fastEnv_[ch] + 0.25f * slowEnv_[ch];
            if (releaseMode_ == ReleaseRecovery::Fast) env = fastEnv_[ch];
            else if (releaseMode_ == ReleaseRecovery::Slow) env = slowEnv_[ch];

            float gain = 1.0f;
            if (env > ceilingLinear_) {
                gain = ceilingLinear_ / (env + 1e-6f);
            }

            grMeter_[ch] = 20.0f * std::log10(std::max(0.001f, gain));

            // Apply limiter gain reduction
            s *= gain;

            // Zener diode / bipolar ceiling protection
            if (std::abs(s) > ceilingLinear_) {
                clampedThisBlock = true;
                s = zenerClamp_[ch].processSample(s, 1.0f, 0.05f);
                s = std::clamp(s, -ceilingLinear_, ceilingLinear_);
            }

            channelData[i] = s;
        }
    }

    isClamping_ = clampedThisBlock;
}

void M480PluginProcessor::updateMeters(const engine::AudioBlock& audioBlock) noexcept {
    // Meters updated per-sample in processModuleSlice
}

void M480PluginProcessor::setInputDriveDb(float driveDb) noexcept {
    driveLinear_ = std::pow(10.0f, driveDb / 20.0f);
}

void M480PluginProcessor::setCeilingDbFs(float ceilingDb) noexcept {
    ceilingLinear_ = std::pow(10.0f, std::clamp(ceilingDb, -18.0f, 0.0f) / 20.0f);
}

void M480PluginProcessor::setReleaseMode(ReleaseRecovery mode) noexcept {
    releaseMode_ = mode;
}

void M480PluginProcessor::setPreEmphasis(PreEmphasisMode mode) noexcept {
    preEmphasis_ = mode;
}

void M480PluginProcessor::setBypass(bool bypassed) noexcept {
    bypass_ = bypassed;
}

float M480PluginProcessor::getLimiterGainReduction(size_t ch) const noexcept {
    return (ch < engine::kMaxChannels) ? grMeter_[ch] : 0.0f;
}

bool M480PluginProcessor::isOverloadClamping() const noexcept {
    return isClamping_;
}

} // namespace wbs::m480
