#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>

namespace wbs::pod22 {

POD22PluginProcessor::POD22PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck POD22 Stereo Loudness & VU Meter", "POD22") {
    // Metering is pristine zero-latency pass-through
    defaultOversampling_ = engine::OversamplingRate::None;
}

void POD22PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t numChannels) {
    sampleRate_ = hostRate;
    numChannels_ = numChannels;

    // Allocate 100 ms max delay memory (zero allocation during audio render)
    const size_t maxDelaySamples = static_cast<size_t>(sampleRate_ * 0.100) + 64;
    for (size_t ch = 0; ch < engine::kMaxChannels; ++ch) {
        delayBuffer_[ch].assign(maxDelaySamples, 0.0f);
        vuMeters_[ch].prepare(sampleRate_);
        ppmMeters_[ch].prepare(sampleRate_);
    }

    delayWritePos_ = 0;
    correlationEngine_.prepare(sampleRate_);
    isLocked_ = true;
    isError_ = false;

    updateParametersFromHost();
}

void POD22PluginProcessor::releaseModule() {
    for (size_t ch = 0; ch < engine::kMaxChannels; ++ch) {
        delayBuffer_[ch].clear();
        vuMeters_[ch].reset();
        ppmMeters_[ch].reset();
    }
    correlationEngine_.reset();
    isLocked_ = false;
    isError_ = false;
}

void POD22PluginProcessor::updateParametersFromHost() noexcept {
    // 1. Calculate delay in samples
    delaySamples_ = static_cast<size_t>((delayMs_ / 1000.0f) * static_cast<float>(sampleRate_));
    const size_t maxDelay = (delayBuffer_[0].size() > 0) ? (delayBuffer_[0].size() - 1) : 0;
    if (delaySamples_ > maxDelay) {
        delaySamples_ = maxDelay;
    }

    // 2. Configure PPM ballistics
    for (size_t ch = 0; ch < engine::kMaxChannels; ++ch) {
        ppmMeters_[ch].setMode(ppmMode_);
        ppmMeters_[ch].setPeakHoldEnabled(peakHoldEnabled_);
    }

    // 3. Configure calibration threshold levels
    if (domain_ == engine::MeterDomain::Digital) {
        switch (calibration_) {
            case engine::MeterCalibration::Minus20dBFS: nominalLinear_ = std::pow(10.0f, -20.0f / 20.0f); break; // 0.1000
            case engine::MeterCalibration::Minus18dBFS: nominalLinear_ = std::pow(10.0f, -18.0f / 20.0f); break; // 0.1259
            case engine::MeterCalibration::Minus16dBFS: nominalLinear_ = std::pow(10.0f, -16.0f / 20.0f); break; // 0.1585
            case engine::MeterCalibration::Minus14dBFS: nominalLinear_ = std::pow(10.0f, -14.0f / 20.0f); break; // 0.1995
        }
        stickyLinear_ = std::pow(10.0f, -3.0f / 20.0f); // -3 dBFS threshold
    } else {
        // Analog domain: +4 dBu is nominal, +21 dBu is peak hold threshold, +24 dBu max
        // In digital normalized full scale (+24 dBu = 0 dBFS):
        // +4 dBu = -20 dBFS, +21 dBu = -3 dBFS
        nominalLinear_ = std::pow(10.0f, -20.0f / 20.0f);
        stickyLinear_ = std::pow(10.0f, -3.0f / 20.0f);
    }
}

void POD22PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    const size_t bufSize = delayBuffer_[0].size();
    bool errorDetected = false;

    const float phaseSignL = phaseInvertL_ ? -1.0f : 1.0f;
    const float phaseSignR = phaseInvertR_ ? -1.0f : 1.0f;

    for (size_t i = 0; i < slice.numSamples; ++i) {
        float sampleL = (slice.numChannels > 0) ? slice.getChannelPointer(0)[i] : 0.0f;
        float sampleR = (slice.numChannels > 1) ? slice.getChannelPointer(1)[i] : sampleL;

        // Verify numeric validity
        if (std::isnan(sampleL) || std::isinf(sampleL) || std::isnan(sampleR) || std::isinf(sampleR)) {
            sampleL = 0.0f;
            sampleR = 0.0f;
            errorDetected = true;
        }

        // Apply phase inversion and trim
        sampleL *= phaseSignL * trimLinear_;
        sampleR *= phaseSignR * trimLinear_;

        // Apply delay line if configured
        if (delaySamples_ > 0 && bufSize > 0) {
            const size_t readPos = (delayWritePos_ + bufSize - delaySamples_) % bufSize;
            delayBuffer_[0][delayWritePos_] = sampleL;
            delayBuffer_[1][delayWritePos_] = sampleR;

            sampleL = delayBuffer_[0][readPos];
            sampleR = delayBuffer_[1][readPos];

            delayWritePos_ = (delayWritePos_ + 1) % bufSize;
        }

        // Apply mute
        if (mute_) {
            sampleL = 0.0f;
            sampleR = 0.0f;
        }

        // Write processed audio back
        if (slice.numChannels > 0) slice.getChannelPointer(0)[i] = sampleL;
        if (slice.numChannels > 1) slice.getChannelPointer(1)[i] = sampleR;

        // Feed ballistics metering engine with metered signal
        const float absL = std::abs(sampleL);
        const float absR = std::abs(sampleR);

        vuMeters_[0].processSample(absL);
        vuMeters_[1].processSample(absR);

        ppmMeters_[0].processSample(absL, nominalLinear_, stickyLinear_);
        ppmMeters_[1].processSample(absR, nominalLinear_, stickyLinear_);

        correlationEngine_.processSample(sampleL, sampleR);
    }

    if (errorDetected) {
        isError_ = true;
    }
}

void POD22PluginProcessor::updateMeters(const engine::AudioBlock& audioBlock) noexcept {
    // Meters are sample-accurately updated directly in processModuleSlice
    // Verify signal lock status
    float peak = 0.0f;
    for (size_t ch = 0; ch < audioBlock.numChannels; ++ch) {
        const float* ptr = audioBlock.getChannelPointer(ch);
        for (size_t i = 0; i < audioBlock.numSamples; ++i) {
            peak = std::max(peak, std::abs(ptr[i]));
        }
    }
    isLocked_ = (peak > 1e-6f);
}

void POD22PluginProcessor::setDomain(engine::MeterDomain domain) noexcept {
    domain_ = domain;
    updateParametersFromHost();
}

void POD22PluginProcessor::setCalibration(engine::MeterCalibration cal) noexcept {
    calibration_ = cal;
    updateParametersFromHost();
}

void POD22PluginProcessor::setPpmMode(engine::PpmBallisticsMode mode) noexcept {
    ppmMode_ = mode;
    updateParametersFromHost();
}

void POD22PluginProcessor::setPeakHoldEnabled(bool enabled) noexcept {
    peakHoldEnabled_ = enabled;
    updateParametersFromHost();
}

void POD22PluginProcessor::setTrimDb(float trimDb) noexcept {
    trimLinear_ = std::pow(10.0f, std::clamp(trimDb, -12.0f, 12.0f) / 20.0f);
}

void POD22PluginProcessor::setDelayMs(float delayMs) noexcept {
    delayMs_ = std::clamp(delayMs, 0.0f, 100.0f);
    updateParametersFromHost();
}

void POD22PluginProcessor::setPhaseInvertL(bool invert) noexcept {
    phaseInvertL_ = invert;
}

void POD22PluginProcessor::setPhaseInvertR(bool invert) noexcept {
    phaseInvertR_ = invert;
}

void POD22PluginProcessor::setMute(bool muted) noexcept {
    mute_ = muted;
}

float POD22PluginProcessor::linearToDb(float lin) const noexcept {
    if (lin < 1e-5f) return -100.0f;
    const float dbFs = 20.0f * std::log10(lin);
    if (domain_ == engine::MeterDomain::Digital) {
        return dbFs;
    }
    // In analog domain, 0 dBFS corresponds to +24 dBu max
    return dbFs + 24.0f;
}

int POD22PluginProcessor::dbTo57Segments(float db) const noexcept {
    if (domain_ == engine::MeterDomain::Digital) {
        // Digital range: -54 dBFS (segment 0) to 0 dBFS (segment 57)
        if (db <= -54.0f) return 0;
        if (db >= 0.0f) return 57;
        const int seg = static_cast<int>(std::round((db + 54.0f) * (57.0f / 54.0f)));
        return std::clamp(seg, 0, 57);
    } else {
        // Analog range: -33 dBu (segment 0) to +24 dBu (segment 57)
        // 0 VU = +4 dBu corresponds to segment 37
        if (db <= -33.0f) return 0;
        if (db >= 24.0f) return 57;
        const int seg = static_cast<int>(std::round(db + 33.0f));
        return std::clamp(seg, 0, 57);
    }
}

float POD22PluginProcessor::getVuLevelDb(size_t ch) const noexcept {
    const size_t c = (ch < engine::kMaxChannels) ? ch : 0;
    return linearToDb(vuMeters_[c].getCurrentVu());
}

float POD22PluginProcessor::getPpmLevelDb(size_t ch) const noexcept {
    const size_t c = (ch < engine::kMaxChannels) ? ch : 0;
    return linearToDb(ppmMeters_[c].getCurrentPpm());
}

float POD22PluginProcessor::getHeldPeakDb(size_t ch) const noexcept {
    const size_t c = (ch < engine::kMaxChannels) ? ch : 0;
    return linearToDb(ppmMeters_[c].getHeldPeak());
}

bool POD22PluginProcessor::getStickyPeakLed(size_t ch) const noexcept {
    const size_t c = (ch < engine::kMaxChannels) ? ch : 0;
    return ppmMeters_[c].getStickyPeak();
}

float POD22PluginProcessor::getPhaseCorrelation() const noexcept {
    return correlationEngine_.getCorrelation();
}

int POD22PluginProcessor::getPhaseCorrelationSegment() const noexcept {
    return correlationEngine_.getSevenSegmentIndex();
}

int POD22PluginProcessor::getVuSegmentCount(size_t ch) const noexcept {
    return dbTo57Segments(getVuLevelDb(ch));
}

int POD22PluginProcessor::getPpmSegmentIndex(size_t ch) const noexcept {
    return dbTo57Segments(getPpmLevelDb(ch));
}

int POD22PluginProcessor::getPeakHoldSegmentIndex(size_t ch) const noexcept {
    return dbTo57Segments(getHeldPeakDb(ch));
}

} // namespace wbs::pod22
