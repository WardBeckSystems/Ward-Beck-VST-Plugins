#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>

namespace wbs::m468 {

M468PluginProcessor::M468PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck M468 Precision De-Esser", "M468") {
    defaultOversampling_ = engine::OversamplingRate::None;
}

void M468PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t /*numChannels*/) {
    sampleRate_ = hostRate;
    envelope_ = 0.0f;
    bpX1_ = bpX2_ = bpY1_ = bpY2_ = 0.0f;
    lpX1_ = lpY1_ = 0.0f;
    updateFilters();
}

void M468PluginProcessor::releaseModule() {
    envelope_ = 0.0f;
    bpX1_ = bpX2_ = bpY1_ = bpY2_ = 0.0f;
    lpX1_ = lpY1_ = 0.0f;
}

void M468PluginProcessor::updateParametersFromHost() noexcept {
    updateFilters();
}

void M468PluginProcessor::updateFilters() noexcept {
    // 1. Sidechain Peaking/Bandpass Filter
    const double omega = 2.0 * M_PI * std::clamp(static_cast<double>(dsFreq_), 1000.0, 12000.0) / sampleRate_;
    const double q = std::clamp(static_cast<double>(filterQ_), 0.5, 6.0);
    const double alpha = std::sin(omega) / (2.0 * q);
    const double cs = std::cos(omega);

    const double b0 = alpha;
    const double b1 = 0.0;
    const double b2 = -alpha;
    const double a0 = 1.0 + alpha;
    const double a1 = -2.0 * cs;
    const double a2 = 1.0 - alpha;

    bpB0_ = static_cast<float>(b0 / a0);
    bpB1_ = static_cast<float>(b1 / a0);
    bpB2_ = static_cast<float>(b2 / a0);
    bpA1_ = static_cast<float>(a1 / a0);
    bpA2_ = static_cast<float>(a2 / a0);
}

void M468PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (slice.numChannels == 0 || slice.numSamples == 0) return;

    if (!insIn_) {
        // True hardware bypass
        grDb_ = 0.0f;
        sDetect_ = false;
        return;
    }

    const float attSec = 0.000200f; // 200 µs fast sibilance attack
    const float attAlpha = 1.0f - std::exp(-1.0f / (attSec * static_cast<float>(sampleRate_)));
    const float rlsAlpha = 1.0f - std::exp(-1.0f / (releaseSec_ * static_cast<float>(sampleRate_)));

    // Split-band crossover filter coefficient (at dsFreq)
    const float xoverOmega = 2.0f * static_cast<float>(M_PI) * dsFreq_ / static_cast<float>(sampleRate_);
    const float lpAlpha = xoverOmega / (1.0f + xoverOmega);

    float maxGr = 0.0f;

    for (size_t i = 0; i < slice.numSamples; ++i) {
        float peakSig = 0.0f;
        for (size_t ch = 0; ch < slice.numChannels; ++ch) {
            peakSig = std::max(peakSig, std::abs(slice.channelData[ch][i]));
        }

        // Sidechain bandpass filter for sibilance energy
        const float sBp = bpB0_ * peakSig + bpB1_ * bpX1_ + bpB2_ * bpX2_ - bpA1_ * bpY1_ - bpA2_ * bpY2_;
        bpX2_ = bpX1_; bpX1_ = peakSig;
        bpY2_ = bpY1_; bpY1_ = sBp;

        const float sibilanceMag = std::abs(sBp) * 3.0f; // Gain to normalize detector sensitivity
        const float sDb = (sibilanceMag > 1e-5f) ? (20.0f * std::log10(sibilanceMag) + 20.0f) : -40.0f;

        float targetGr = 0.0f;
        if (dsIn_ && sDb > thresholdDb_) {
            targetGr = std::min(depthDb_, (sDb - thresholdDb_) * 1.5f);
        }

        if (targetGr > envelope_) {
            envelope_ += attAlpha * (targetGr - envelope_);
        } else {
            envelope_ += rlsAlpha * (targetGr - envelope_);
        }

        maxGr = std::max(maxGr, envelope_);

        if (listenMode_) {
            // Audition sidechain filter directly
            for (size_t ch = 0; ch < slice.numChannels; ++ch) {
                slice.channelData[ch][i] = sBp;
            }
        } else {
            const float duckGain = std::pow(10.0f, -envelope_ / 20.0f);

            for (size_t ch = 0; ch < slice.numChannels; ++ch) {
                float inSample = slice.channelData[ch][i];

                if (mode_ == DeEssMode::SplitBand) {
                    // Split-band: low frequencies bypass untouched, high frequencies ducked
                    float lowBand = lpY1_ + lpAlpha * (inSample - lpY1_);
                    lpY1_ = lowBand;
                    float highBand = inSample - lowBand;
                    slice.channelData[ch][i] = lowBand + (highBand * duckGain);
                } else {
                    // Wideband: full signal ducked smoothly on sibilance
                    slice.channelData[ch][i] = inSample * duckGain;
                }
            }
        }
    }

    grDb_ = maxGr;
    sDetect_ = (maxGr >= 1.5f);
}

void M468PluginProcessor::updateMeters(const engine::AudioBlock& /*audioBlock*/) noexcept {
}

} // namespace wbs::m468
