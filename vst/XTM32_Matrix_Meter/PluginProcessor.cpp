#include "PluginProcessor.hpp"

namespace wbs::xtm32 {

XTM32PluginProcessor::XTM32PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck XTM-32 Precision Matrix Meter Bridge", "XTM32") {
    defaultOversampling_ = engine::OversamplingRate::None;
}

void XTM32PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t /*numChannels*/) {
    matrixState_.prepare(hostRate);
}

void XTM32PluginProcessor::releaseModule() {
    matrixState_.reset();
}

void XTM32PluginProcessor::updateParametersFromHost() noexcept {
    matrixState_.setAllBallisticsStyle(ballisticsStyle_);
}

void XTM32PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (slice.numChannels == 0 || slice.numSamples == 0) return;

    // Apply master mute or trim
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

void XTM32PluginProcessor::updateMeters(const engine::AudioBlock& /*audioBlock*/) noexcept {
    matrixState_.updateMeters();
}

void XTM32PluginProcessor::setBallisticsStyle(engine::MeterMovementStyle style) noexcept {
    ballisticsStyle_ = style;
    matrixState_.setAllBallisticsStyle(style);
}

void XTM32PluginProcessor::setMasterTrimDb(float trimDb) noexcept {
    masterTrimDb_ = trimDb;
}

void XTM32PluginProcessor::setMute(bool mute) noexcept {
    isMuted_ = mute;
}

} // namespace wbs::xtm32
