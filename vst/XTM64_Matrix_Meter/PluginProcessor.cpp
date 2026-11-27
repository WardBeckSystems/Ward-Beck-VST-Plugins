#include "PluginProcessor.hpp"

namespace wbs::xtm64 {

XTM64PluginProcessor::XTM64PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck XTM-64 High-Density Matrix Meter Bridge", "XTM64") {
    defaultOversampling_ = engine::OversamplingRate::None;
}

void XTM64PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t /*numChannels*/) {
    matrixState_.prepare(hostRate);
}

void XTM64PluginProcessor::releaseModule() {
    matrixState_.reset();
}

void XTM64PluginProcessor::updateParametersFromHost() noexcept {
    matrixState_.setAllBallisticsStyle(ballisticsStyle_);
}

void XTM64PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (slice.numChannels == 0 || slice.numSamples == 0) return;

    const float gain = isMuted_ ? 0.0f : std::pow(10.0f, masterTrimDb_ / 20.0f);
    if (gain != 1.0f) {
        for (size_t ch = 0; ch < slice.numChannels; ++ch) {
            float* chData = slice.getChannelPointer(ch);
            for (size_t i = 0; i < slice.numSamples; ++i) {
                chData[i] *= gain;
            }
        }
    }

    matrixState_.processSampleBlock(slice.channelData, slice.numChannels, slice.numSamples);
}

void XTM64PluginProcessor::updateMeters(const engine::AudioBlock& /*audioBlock*/) noexcept {
    matrixState_.updateMeters();
}

void XTM64PluginProcessor::setBallisticsStyle(engine::MeterMovementStyle style) noexcept {
    ballisticsStyle_ = style;
    matrixState_.setAllBallisticsStyle(style);
}

void XTM64PluginProcessor::setMasterTrimDb(float trimDb) noexcept {
    masterTrimDb_ = trimDb;
}

void XTM64PluginProcessor::setMute(bool mute) noexcept {
    isMuted_ = mute;
}

} // namespace wbs::xtm64
