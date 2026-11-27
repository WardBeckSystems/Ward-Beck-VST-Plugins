#include "PluginProcessor.hpp"
#include <cmath>

namespace wbs::m4141 {

M4141PluginProcessor::M4141PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck 4-141 Power Summing", "M4141") {
    defaultOversampling_ = engine::OversamplingRate::None; // Virtual-earth summing operates in native baseband
}

void M4141PluginProcessor::prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) {
    busSumming_.prepare(hostRate);
    for (size_t ch = 0; ch < numChannels; ++ch) {
        outputIron_[ch].prepare(hostRate);
    }
    updateParametersFromHost();
}

void M4141PluginProcessor::releaseModule() {
    busSumming_.reset();
    for (size_t ch = 0; ch < numChannels_; ++ch) {
        outputIron_[ch].reset();
    }
}

void M4141PluginProcessor::updateParametersFromHost() noexcept {
    busSumming_.setParameters(busSize_, railSagAmount_, crosstalkPercent_);
}

void M4141PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (bypass_) return;

    // 1. Process virtual-earth summing, dynamic rail droop, and motherboard capacitive crosstalk
    if (slice.numChannels >= 2) {
        busSumming_.processStereoBlock(slice.getChannelPointer(0), slice.getChannelPointer(1), slice.numSamples);
    }

    // 2. Output WBS iron transformer saturation and master trim
    for (size_t ch = 0; ch < slice.numChannels; ++ch) {
        float* channelData = slice.getChannelPointer(ch);

        for (size_t i = 0; i < slice.numSamples; ++i) {
            float s = channelData[i];
            s = outputIron_[ch].processSample(s, outputIronDrive_, 0.25f);
            s *= masterTrimLinear_;
            channelData[i] = s;
        }
    }
}

void M4141PluginProcessor::updateMeters(const engine::AudioBlock& audioBlock) noexcept {
    for (size_t ch = 0; ch < audioBlock.numChannels; ++ch) {
        const float* data = audioBlock.getChannelPointer(ch);
        float peak = 0.0f;
        for (size_t i = 0; i < audioBlock.numSamples; ++i) {
            peak = std::max(peak, std::abs(data[i]));
        }
        vuMeter_[ch] = (vuMeter_[ch] * 0.90f) + (peak * 0.10f);
    }
}

void M4141PluginProcessor::setChannelCount(int count) noexcept {
    if (count <= 8) busSize_ = engine::ConsoleBusSize::Small8;
    else if (count <= 16) busSize_ = engine::ConsoleBusSize::Standard16;
    else if (count <= 24) busSize_ = engine::ConsoleBusSize::Production24;
    else busSize_ = engine::ConsoleBusSize::LargeFormat32;
    updateParametersFromHost();
}

void M4141PluginProcessor::setRailSagAmount(float percent) noexcept {
    railSagAmount_ = std::clamp(percent / 100.0f, 0.0f, 1.0f);
    updateParametersFromHost();
}

void M4141PluginProcessor::setCrosstalkAmount(float percent) noexcept {
    crosstalkPercent_ = std::clamp(percent / 100.0f, 0.0f, 1.0f);
    updateParametersFromHost();
}

void M4141PluginProcessor::setOutputIronDrive(float driveDb) noexcept {
    outputIronDrive_ = std::pow(10.0f, driveDb / 20.0f);
}

void M4141PluginProcessor::setMasterTrimDb(float trimDb) noexcept {
    masterTrimLinear_ = std::pow(10.0f, trimDb / 20.0f);
}

void M4141PluginProcessor::setBypass(bool bypassed) noexcept {
    bypass_ = bypassed;
}

float M4141PluginProcessor::getCurrentRailSagDb() const noexcept {
    return busSumming_.getCurrentRailSagDb();
}

} // namespace wbs::m4141
