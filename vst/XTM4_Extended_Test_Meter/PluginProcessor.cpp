#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace wbs::xtm4 {

XTM4PluginProcessor::XTM4PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck XTM-4 Extended Range Test Meter", "XTM4") {
    defaultOversampling_ = engine::OversamplingRate::None;
}

void XTM4PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t /*numChannels*/) {
    vuA_.prepare(hostRate, ballisticsStyle_);
    vuB_.prepare(hostRate, ballisticsStyle_);
    ppmA_.prepare(hostRate);
    ppmA_.setMode(engine::PpmBallisticsMode::Type2_BBC);
    ppmB_.prepare(hostRate);
    ppmB_.setMode(engine::PpmBallisticsMode::Type2_BBC);

    sumDot_ = 0.0f;
    sumSqA_ = 0.0f;
    sumSqB_ = 0.0f;
    phaseCorrelation_ = 1.0f;
}

void XTM4PluginProcessor::releaseModule() {
    vuA_.reset();
    vuB_.reset();
    ppmA_.reset();
    ppmB_.reset();
}

void XTM4PluginProcessor::updateParametersFromHost() noexcept {
    vuA_.setStyle(ballisticsStyle_);
    vuB_.setStyle(ballisticsStyle_);
}

void XTM4PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (slice.numChannels == 0 || slice.numSamples == 0) return;

    const float* inA = slice.getChannelPointer(0);
    const float* inB = (slice.numChannels > 1) ? slice.getChannelPointer(1) : inA;

    // Monitor pass-through with optional test attenuation and mute
    const float gain = isMuted_ ? 0.0f : std::pow(10.0f, testAttenDb_ / 20.0f);
    if (gain != 1.0f) {
        for (size_t ch = 0; ch < slice.numChannels; ++ch) {
            float* chData = slice.getChannelPointer(ch);
            for (size_t i = 0; i < slice.numSamples; ++i) {
                chData[i] *= gain;
            }
        }
    }

    // Process ballistics and correlation
    for (size_t i = 0; i < slice.numSamples; ++i) {
        const float sA = inA[i];
        const float sB = inB[i];

        // Rectified abs drives ballistics
        const float absA = std::abs(sA);
        const float absB = std::abs(sB);

        vuA_.processSample(absA);
        vuB_.processSample(absB);
        ppmA_.processSample(absA, 0.707f, 0.95f);
        ppmB_.processSample(absB, 0.707f, 0.95f);

        // Phase correlation running sum (decay factor ~ 0.9995)
        sumDot_ = sumDot_ * 0.9995f + sA * sB;
        sumSqA_ = sumSqA_ * 0.9995f + sA * sA;
        sumSqB_ = sumSqB_ * 0.9995f + sB * sB;
    }
}

void XTM4PluginProcessor::updateMeters(const engine::AudioBlock& /*audioBlock*/) noexcept {
    // 1. Calculate VU / PPM level for meters
    float rawLevelA = 0.0f;
    float rawLevelB = 0.0f;

    if (ballisticsStyle_ == engine::MeterMovementStyle::PpmPeak) {
        rawLevelA = ppmA_.getCurrentPpm();
        rawLevelB = ppmB_.getCurrentPpm();
    } else {
        rawLevelA = vuA_.getCurrentVu();
        rawLevelB = vuB_.getCurrentVu();
    }

    // Convert raw rectified level to dBu relative to nominal (+4 dBu = 0 VU = -20 dBFS)
    // 0 VU reference = 0.1 linear (-20 dBFS)
    const float dbA = (rawLevelA > 1e-5f) ? (20.0f * std::log10(rawLevelA) + 20.0f) : -40.0f;
    const float dbB = (rawLevelB > 1e-5f) ? (20.0f * std::log10(rawLevelB) + 20.0f) : -40.0f;

    // Normal VU meter: -20 VU (0.0) to +3 VU (1.0), with 0 VU at ~0.87
    vuNormA_ = std::clamp((dbA + 20.0f) / 23.0f, 0.0f, 1.0f);
    vuNormB_ = std::clamp((dbB + 20.0f) / 23.0f, 0.0f, 1.0f);

    // Expanded Range meter: ±12 dB around calibrated ref level (-12 dB = 0.0, 0 dB = 0.5, +12 dB = 1.0)
    // Delta from reference level
    const float deltaA = dbA; // at 0 VU, delta = 0
    const float deltaB = dbB;
    rangeNormA_ = std::clamp((deltaA + 12.0f) / 24.0f, 0.0f, 1.0f);
    rangeNormB_ = std::clamp((deltaB + 12.0f) / 24.0f, 0.0f, 1.0f);

    // Phase correlation: [-1.0 .. +1.0]
    const float denom = std::sqrt(std::max(1e-8f, sumSqA_ * sumSqB_));
    phaseCorrelation_ = std::clamp(sumDot_ / denom, -1.0f, 1.0f);
}

void XTM4PluginProcessor::setBallisticsStyle(engine::MeterMovementStyle style) noexcept {
    ballisticsStyle_ = style;
    vuA_.setStyle(style);
    vuB_.setStyle(style);
}

void XTM4PluginProcessor::setInputSource(Xtm4InputSource src) noexcept {
    inputSource_ = src;
}

void XTM4PluginProcessor::setReferenceLevelDbu(float dbu) noexcept {
    refLevelDbu_ = dbu;
}

void XTM4PluginProcessor::setTestAttenDb(float attenDb) noexcept {
    testAttenDb_ = attenDb;
}

void XTM4PluginProcessor::setMute(bool mute) noexcept {
    isMuted_ = mute;
}

std::string XTM4PluginProcessor::getVfdDisplayText() const {
    char buf[32];
    const char* srcStr = "A1";
    switch (inputSource_) {
        case Xtm4InputSource::ChannelA: srcStr = "CHA"; break;
        case Xtm4InputSource::ChannelB: srcStr = "CHB"; break;
        case Xtm4InputSource::StereoSum: srcStr = "A1"; break;
        case Xtm4InputSource::AesDigital: srcStr = "AES"; break;
    }

    if (refLevelDbu_ >= 0.0f) {
        std::snprintf(buf, sizeof(buf), "%s   +%d", srcStr, static_cast<int>(std::round(refLevelDbu_)));
    } else {
        std::snprintf(buf, sizeof(buf), "%s   %d", srcStr, static_cast<int>(std::round(refLevelDbu_)));
    }
    return std::string(buf);
}

} // namespace wbs::xtm4
