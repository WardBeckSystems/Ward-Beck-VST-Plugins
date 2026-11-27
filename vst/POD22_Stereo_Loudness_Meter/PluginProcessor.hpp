#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/BallisticsCore.hpp"
#include <vector>

namespace wbs::pod22 {

class POD22PluginProcessor : public engine::SharedPluginFrame {
public:
    POD22PluginProcessor();
    ~POD22PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // DIP Switch & Calibration Configuration
    void setDomain(engine::MeterDomain domain) noexcept;
    void setCalibration(engine::MeterCalibration cal) noexcept;
    void setPpmMode(engine::PpmBallisticsMode mode) noexcept;
    void setPeakHoldEnabled(bool enabled) noexcept;

    // DSP Utility Controls (from hardware specification)
    void setTrimDb(float trimDb) noexcept;
    void setDelayMs(float delayMs) noexcept;
    void setPhaseInvertL(bool invert) noexcept;
    void setPhaseInvertR(bool invert) noexcept;
    void setMute(bool muted) noexcept;

    // Meter Readout Queries for GUI & Host Automation
    [[nodiscard]] float getVuLevelDb(size_t ch) const noexcept;
    [[nodiscard]] float getPpmLevelDb(size_t ch) const noexcept;
    [[nodiscard]] float getHeldPeakDb(size_t ch) const noexcept;
    [[nodiscard]] bool getStickyPeakLed(size_t ch) const noexcept;
    [[nodiscard]] float getPhaseCorrelation() const noexcept;
    [[nodiscard]] int getPhaseCorrelationSegment() const noexcept; // -3 to +3 (7 segments)

    // Hardware 57-Segment Discrete Display Queries
    [[nodiscard]] int getVuSegmentCount(size_t ch) const noexcept;       // 0 to 57 active bars
    [[nodiscard]] int getPpmSegmentIndex(size_t ch) const noexcept;      // 0 to 57 floating dot
    [[nodiscard]] int getPeakHoldSegmentIndex(size_t ch) const noexcept; // 0 to 57 held peak dot

    // Front Panel Status LEDs
    [[nodiscard]] bool isSignalLocked() const noexcept { return isLocked_; }
    [[nodiscard]] bool isSignalError() const noexcept { return isError_; }
    [[nodiscard]] double getDetectedSampleRate() const noexcept { return sampleRate_; }

private:
    [[nodiscard]] float linearToDb(float lin) const noexcept;
    [[nodiscard]] int dbTo57Segments(float db) const noexcept;

    engine::VuBallisticsFilter vuMeters_[engine::kMaxChannels];
    engine::PpmBallisticsEngine ppmMeters_[engine::kMaxChannels];
    engine::PhaseCorrelationEngine correlationEngine_;

    // Settings
    engine::MeterDomain domain_{ engine::MeterDomain::Digital };
    engine::MeterCalibration calibration_{ engine::MeterCalibration::Minus20dBFS };
    engine::PpmBallisticsMode ppmMode_{ engine::PpmBallisticsMode::Type1_Nordic };
    bool peakHoldEnabled_{ true };

    float trimLinear_{ 1.0f };
    float delayMs_{ 0.0f };
    size_t delaySamples_{ 0 };
    bool phaseInvertL_{ false };
    bool phaseInvertR_{ false };
    bool mute_{ false };

    // Delay line buffer
    std::vector<float> delayBuffer_[engine::kMaxChannels];
    size_t delayWritePos_{ 0 };

    // Meter thresholds
    float nominalLinear_{ 0.1f };   // -20 dBFS by default
    float stickyLinear_{ 0.7079f }; // -3 dBFS by default

    // Status flags
    bool isLocked_{ true };
    bool isError_{ false };
};

} // namespace wbs::pod22
