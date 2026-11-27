#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace wbs::xtm51 {

XTM51PluginProcessor::XTM51PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck XTM 5.1 Precision Surround Test Meter", "XTM51") {
    defaultOversampling_ = engine::OversamplingRate::None;
}

void XTM51PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t /*numChannels*/) {
    lfeSampleRate_ = hostRate;
    setupLfeFilter(hostRate);

    for (size_t c = 0; c < 6; ++c) {
        vuFilters_[c].prepare(hostRate, ballisticsStyle_);
        ppmFilters_[c].prepare(hostRate);
        ppmFilters_[c].setMode(engine::PpmBallisticsMode::Type2_BBC);
    }

    sumDot_ = 0.0f;
    sumSqA_ = 0.0f;
    sumSqB_ = 0.0f;
    phaseCorrelation_ = 1.0f;
}

void XTM51PluginProcessor::releaseModule() {
    for (size_t c = 0; c < 6; ++c) {
        vuFilters_[c].reset();
        ppmFilters_[c].reset();
    }
    lfeX1_ = lfeX2_ = 0.0f;
    lfeY1_ = lfeY2_ = 0.0f;
}

void XTM51PluginProcessor::updateParametersFromHost() noexcept {
    for (size_t c = 0; c < 6; ++c) {
        vuFilters_[c].setStyle(ballisticsStyle_);
    }
}

void XTM51PluginProcessor::setupLfeFilter(double sampleRate) noexcept {
    // 2nd-order Butterworth low-pass filter at 120 Hz
    const double fc = 120.0;
    const double omega = 2.0 * M_PI * fc / sampleRate;
    const double sn = std::sin(omega);
    const double cs = std::cos(omega);
    const double alpha = sn / (2.0 * 0.70710678);

    const double b0 = (1.0 - cs) / 2.0;
    const double b1 = 1.0 - cs;
    const double b2 = (1.0 - cs) / 2.0;
    const double a0 = 1.0 + alpha;
    const double a1 = -2.0 * cs;
    const double a2 = 1.0 - alpha;

    lfeB0_ = static_cast<float>(b0 / a0);
    lfeB1_ = static_cast<float>(b1 / a0);
    lfeB2_ = static_cast<float>(b2 / a0);
    lfeA1_ = static_cast<float>(a1 / a0);
    lfeA2_ = static_cast<float>(a2 / a0);

    lfeX1_ = lfeX2_ = 0.0f;
    lfeY1_ = lfeY2_ = 0.0f;
}

float XTM51PluginProcessor::processLfeSample(float in) noexcept {
    const float y = lfeB0_ * in + lfeB1_ * lfeX1_ + lfeB2_ * lfeX2_ - lfeA1_ * lfeY1_ - lfeA2_ * lfeY2_;
    lfeX2_ = lfeX1_;
    lfeX1_ = in;
    lfeY2_ = lfeY1_;
    lfeY1_ = y;
    return y;
}

void XTM51PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (slice.numChannels == 0 || slice.numSamples == 0) return;

    // Apply monitor pass-through attenuation and mute
    const float gain = isMuted_ ? 0.0f : std::pow(10.0f, testAttenDb_ / 20.0f);
    if (gain != 1.0f) {
        for (size_t ch = 0; ch < slice.numChannels; ++ch) {
            float* chData = slice.getChannelPointer(ch);
            for (size_t i = 0; i < slice.numSamples; ++i) {
                chData[i] *= gain;
            }
        }
    }

    // Map channels: 0:L, 1:R, 2:C, 3:LFE, 4:Ls, 5:Rs
    const float* inL = slice.getChannelPointer(0);
    const float* inR = (slice.numChannels > 1) ? slice.getChannelPointer(1) : inL;
    const float* inC = (slice.numChannels > 2) ? slice.getChannelPointer(2) : nullptr;
    const float* inLfe = (slice.numChannels > 3) ? slice.getChannelPointer(3) : nullptr;
    const float* inLs = (slice.numChannels > 4) ? slice.getChannelPointer(4) : nullptr;
    const float* inRs = (slice.numChannels > 5) ? slice.getChannelPointer(5) : nullptr;

    for (size_t i = 0; i < slice.numSamples; ++i) {
        const float sL = inL[i];
        const float sR = inR[i];
        // If discrete channels are not fed (e.g. stereo host), derive standard surround stems
        const float sC = inC ? inC[i] : (0.7071f * (sL + sR));
        float rawLfe = inLfe ? inLfe[i] : (0.5f * (sL + sR));
        if (lfeFilterEnabled_) {
            rawLfe = processLfeSample(rawLfe);
        }
        const float sLfe = rawLfe;
        const float sLs = inLs ? inLs[i] : (0.5f * (sL - sR));
        const float sRs = inRs ? inRs[i] : (0.5f * (sR - sL));

        const float signals[6] = { sL, sR, sC, sLfe, sLs, sRs };

        for (size_t c = 0; c < 6; ++c) {
            const float absS = std::abs(signals[c]);
            vuFilters_[c].processSample(absS);
            ppmFilters_[c].processSample(absS, 0.707f, 0.95f);
        }

        // Selected pair for phase correlation
        float pairA = sL;
        float pairB = sR;
        if (corrMode_ == CorrelationPairMode::SurroundLsRs) {
            pairA = sLs;
            pairB = sRs;
        } else if (corrMode_ == CorrelationPairMode::CenterLfe) {
            pairA = sC;
            pairB = sLfe;
        }

        sumDot_ = sumDot_ * 0.9995f + pairA * pairB;
        sumSqA_ = sumSqA_ * 0.9995f + pairA * pairA;
        sumSqB_ = sumSqB_ * 0.9995f + pairB * pairB;
    }
}

void XTM51PluginProcessor::updateMeters(const engine::AudioBlock& /*audioBlock*/) noexcept {
    auto computeNorm = [this](size_t c) -> float {
        float raw = (ballisticsStyle_ == engine::MeterMovementStyle::PpmPeak)
            ? ppmFilters_[c].getCurrentPpm()
            : vuFilters_[c].getCurrentVu();
        const float db = (raw > 1e-5f) ? (20.0f * std::log10(raw) + 20.0f) : -40.0f;
        return std::clamp((db + 20.0f) / 23.0f, 0.0f, 1.0f);
    };

    vuNormL_   = computeNorm(0);
    vuNormR_   = computeNorm(1);
    vuNormC_   = computeNorm(2);
    vuNormLfe_ = computeNorm(3);
    vuNormLs_  = computeNorm(4);
    vuNormRs_  = computeNorm(5);

    const float denom = std::sqrt(std::max(1e-8f, sumSqA_ * sumSqB_));
    phaseCorrelation_ = std::clamp(sumDot_ / denom, -1.0f, 1.0f);
}

void XTM51PluginProcessor::setBallisticsStyle(engine::MeterMovementStyle style) noexcept {
    ballisticsStyle_ = style;
    for (auto& vu : vuFilters_) vu.setStyle(style);
}

void XTM51PluginProcessor::setInputSource(Xtm51InputSource src) noexcept {
    inputSource_ = src;
}

void XTM51PluginProcessor::setCorrelationMode(CorrelationPairMode mode) noexcept {
    corrMode_ = mode;
    sumDot_ = sumSqA_ = sumSqB_ = 0.0f;
}

void XTM51PluginProcessor::setReferenceLevelDbu(float dbu) noexcept {
    refLevelDbu_ = dbu;
}

void XTM51PluginProcessor::setTestAttenDb(float attenDb) noexcept {
    testAttenDb_ = attenDb;
}

void XTM51PluginProcessor::setLfeFilterEnabled(bool enabled) noexcept {
    lfeFilterEnabled_ = enabled;
}

void XTM51PluginProcessor::setMute(bool mute) noexcept {
    isMuted_ = mute;
}

std::string XTM51PluginProcessor::getVfdDisplayText() const {
    char buf[32];
    const char* srcStr = "A1";
    switch (inputSource_) {
        case Xtm51InputSource::FrontAnalogA0: srcStr = "A0"; break;
        case Xtm51InputSource::RearDb25A1:    srcStr = "5.1"; break;
        case Xtm51InputSource::AesDigitalD0:  srcStr = "AES"; break;
        case Xtm51InputSource::SdiDemuxD1:    srcStr = "SDI"; break;
    }

    if (refLevelDbu_ >= 0.0f) {
        std::snprintf(buf, sizeof(buf), "%s  +%d", srcStr, static_cast<int>(std::round(refLevelDbu_)));
    } else {
        std::snprintf(buf, sizeof(buf), "%s  %d", srcStr, static_cast<int>(std::round(refLevelDbu_)));
    }
    return std::string(buf);
}

} // namespace wbs::xtm51
