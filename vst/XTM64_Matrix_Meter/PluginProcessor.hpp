#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/XtmMatrixCore.hpp"

namespace wbs::xtm64 {

class XTM64PluginProcessor : public engine::SharedPluginFrame {
public:
    XTM64PluginProcessor();
    ~XTM64PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Mutators
    void setBallisticsStyle(engine::MeterMovementStyle style) noexcept;
    void setMasterTrimDb(float trimDb) noexcept;
    void setMute(bool mute) noexcept;

    [[nodiscard]] xtm_matrix::XtmMatrixState& getMatrixState() noexcept { return matrixState_; }
    [[nodiscard]] const xtm_matrix::XtmMatrixState& getMatrixState() const noexcept { return matrixState_; }

private:
    xtm_matrix::XtmMatrixState matrixState_{ 64 };
    engine::MeterMovementStyle ballisticsStyle_{ engine::MeterMovementStyle::TraditionalSimpson };
    float masterTrimDb_{ 0.0f };
    bool isMuted_{ false };
};

} // namespace wbs::xtm64
