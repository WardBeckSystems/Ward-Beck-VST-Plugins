#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/NonLinearCore.hpp"
#include "../core/StateVariableCore.hpp"

namespace wbs::m480 {

enum class ReleaseRecovery : uint8_t {
    AutoDualTime = 0,
    Fast,
    Slow
};

enum class PreEmphasisMode : uint8_t {
    Off = 0,
    Microsec50,
    Microsec75
};

class M480PluginProcessor : public engine::SharedPluginFrame {
public:
    M480PluginProcessor();
    ~M480PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Parameter setters
    void setInputDriveDb(float driveDb) noexcept;
    void setCeilingDbFs(float ceilingDb) noexcept;
    void setReleaseMode(ReleaseRecovery mode) noexcept;
    void setPreEmphasis(PreEmphasisMode mode) noexcept;
    void setBypass(bool bypassed) noexcept;

    [[nodiscard]] float getLimiterGainReduction(size_t ch) const noexcept;
    [[nodiscard]] bool isOverloadClamping() const noexcept;

private:
    engine::NonLinearTransformerCore zenerClamp_[engine::kMaxChannels];
    engine::StateVariableFilterCore preEmphasisFilter_[engine::kMaxChannels];

    float driveLinear_{ 1.0f };
    float ceilingLinear_{ 0.98f };
    ReleaseRecovery releaseMode_{ ReleaseRecovery::AutoDualTime };
    PreEmphasisMode preEmphasis_{ PreEmphasisMode::Off };
    bool bypass_{ false };

    // Dual time-constant state
    float fastEnv_[engine::kMaxChannels]{ 0.0f };
    float slowEnv_[engine::kMaxChannels]{ 0.0f };
    float alphaFast_{ 0.0f };
    float alphaSlow_{ 0.0f };
    float attackCoeff_{ 0.0f };

    float grMeter_[engine::kMaxChannels]{ 0.0f };
    bool isClamping_{ false };
};

} // namespace wbs::m480
