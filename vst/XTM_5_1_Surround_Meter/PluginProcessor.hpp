#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/BallisticsCore.hpp"
#include <string>
#include <array>

namespace wbs::xtm51 {

enum class Xtm51InputSource : uint8_t {
    FrontAnalogA0 = 0,
    RearDb25A1 = 1,
    AesDigitalD0 = 2,
    SdiDemuxD1 = 3
};

enum class CorrelationPairMode : uint8_t {
    FrontLeftRight = 0,
    SurroundLsRs = 1,
    CenterLfe = 2
};

class XTM51PluginProcessor : public engine::SharedPluginFrame {
public:
    XTM51PluginProcessor();
    ~XTM51PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Parameter setters
    void setBallisticsStyle(engine::MeterMovementStyle style) noexcept;
    void setInputSource(Xtm51InputSource src) noexcept;
    void setCorrelationMode(CorrelationPairMode mode) noexcept;
    void setReferenceLevelDbu(float dbu) noexcept;
    void setTestAttenDb(float attenDb) noexcept;
    void setLfeFilterEnabled(bool enabled) noexcept;
    void setMute(bool mute) noexcept;

    // Meter values for UI rendering (normalized 0.0 to 1.0)
    [[nodiscard]] float getVuNormL() const noexcept { return vuNormL_; }
    [[nodiscard]] float getVuNormR() const noexcept { return vuNormR_; }
    [[nodiscard]] float getVuNormC() const noexcept { return vuNormC_; }
    [[nodiscard]] float getVuNormLfe() const noexcept { return vuNormLfe_; }
    [[nodiscard]] float getVuNormLs() const noexcept { return vuNormLs_; }
    [[nodiscard]] float getVuNormRs() const noexcept { return vuNormRs_; }
    [[nodiscard]] float getPhaseCorrelation() const noexcept { return phaseCorrelation_; }
    [[nodiscard]] std::string getVfdDisplayText() const;
    [[nodiscard]] engine::MeterMovementStyle getBallisticsStyle() const noexcept { return ballisticsStyle_; }
    [[nodiscard]] CorrelationPairMode getCorrelationMode() const noexcept { return corrMode_; }

private:
    engine::MeterMovementStyle ballisticsStyle_{ engine::MeterMovementStyle::TraditionalSimpson };
    Xtm51InputSource inputSource_{ Xtm51InputSource::RearDb25A1 };
    CorrelationPairMode corrMode_{ CorrelationPairMode::FrontLeftRight };
    float refLevelDbu_{ 4.0f }; // Calibrated nominal +4 dBu
    float testAttenDb_{ 0.0f };
    bool lfeFilterEnabled_{ true };
    bool isMuted_{ false };

    // 6 discrete VU & PPM ballistics engines
    std::array<engine::VuBallisticsFilter, 6> vuFilters_;
    std::array<engine::PpmBallisticsEngine, 6> ppmFilters_;

    // Normalized meter readings
    float vuNormL_{ 0.0f };
    float vuNormR_{ 0.0f };
    float vuNormC_{ 0.0f };
    float vuNormLfe_{ 0.0f };
    float vuNormLs_{ 0.0f };
    float vuNormRs_{ 0.0f };
    float phaseCorrelation_{ 1.0f };

    // Phase correlation accumulators for selected pair
    float sumDot_{ 0.0f };
    float sumSqA_{ 0.0f };
    float sumSqB_{ 0.0f };

    // 120Hz 2nd-order Butterworth LFE Low-pass filter state
    double lfeSampleRate_{ 48000.0 };
    float lfeB0_{ 1.0f }, lfeB1_{ 0.0f }, lfeB2_{ 0.0f };
    float lfeA1_{ 0.0f }, lfeA2_{ 0.0f };
    float lfeX1_{ 0.0f }, lfeX2_{ 0.0f };
    float lfeY1_{ 0.0f }, lfeY2_{ 0.0f };

    void setupLfeFilter(double sampleRate) noexcept;
    float processLfeSample(float in) noexcept;
};

} // namespace wbs::xtm51
