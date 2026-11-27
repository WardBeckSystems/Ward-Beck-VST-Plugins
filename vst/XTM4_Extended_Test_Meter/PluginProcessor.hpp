#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/BallisticsCore.hpp"
#include <string>

namespace wbs::xtm4 {

enum class Xtm4InputSource : uint8_t {
    ChannelA = 0,
    ChannelB = 1,
    StereoSum = 2,
    AesDigital = 3
};

class XTM4PluginProcessor : public engine::SharedPluginFrame {
public:
    XTM4PluginProcessor();
    ~XTM4PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Parameter setters
    void setBallisticsStyle(engine::MeterMovementStyle style) noexcept;
    void setInputSource(Xtm4InputSource src) noexcept;
    void setReferenceLevelDbu(float dbu) noexcept;
    void setTestAttenDb(float attenDb) noexcept;
    void setMute(bool mute) noexcept;

    // Getters for UI display and metering
    [[nodiscard]] float getVuNormA() const noexcept { return vuNormA_; }
    [[nodiscard]] float getRangeNormA() const noexcept { return rangeNormA_; }
    [[nodiscard]] float getVuNormB() const noexcept { return vuNormB_; }
    [[nodiscard]] float getRangeNormB() const noexcept { return rangeNormB_; }
    [[nodiscard]] float getPhaseCorrelation() const noexcept { return phaseCorrelation_; }
    [[nodiscard]] std::string getVfdDisplayText() const;
    [[nodiscard]] engine::MeterMovementStyle getBallisticsStyle() const noexcept { return ballisticsStyle_; }

private:
    engine::MeterMovementStyle ballisticsStyle_{ engine::MeterMovementStyle::TraditionalSimpson };
    Xtm4InputSource inputSource_{ Xtm4InputSource::StereoSum };
    float refLevelDbu_{ 4.0f }; // Calibrated +4 dBu nominal
    float testAttenDb_{ 0.0f };
    bool isMuted_{ false };

    // Ballistics filters for left and right channels
    engine::VuBallisticsFilter vuA_;
    engine::VuBallisticsFilter vuB_;
    engine::PpmBallisticsEngine ppmA_;
    engine::PpmBallisticsEngine ppmB_;

    // Normalized meter positions (0.0 to 1.0)
    float vuNormA_{ 0.0f };
    float rangeNormA_{ 0.5f }; // 0.5 = 0 dB on ±12 dB scale
    float vuNormB_{ 0.0f };
    float rangeNormB_{ 0.5f };
    float phaseCorrelation_{ 1.0f };

    // Correlation running accumulators
    float sumDot_{ 0.0f };
    float sumSqA_{ 0.0f };
    float sumSqB_{ 0.0f };
};

} // namespace wbs::xtm4
