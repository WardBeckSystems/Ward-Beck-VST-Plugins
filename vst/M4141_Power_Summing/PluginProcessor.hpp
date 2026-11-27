#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/PowerSummingEngine.hpp"
#include "../core/NonLinearCore.hpp"

namespace wbs::m4141 {

class M4141PluginProcessor : public engine::SharedPluginFrame {
public:
    M4141PluginProcessor();
    ~M4141PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Parameter setters
    void setChannelCount(int count) noexcept; // 8, 16, 24, 32
    void setRailSagAmount(float percent) noexcept;
    void setCrosstalkAmount(float percent) noexcept;
    void setOutputIronDrive(float driveDb) noexcept;
    void setMasterTrimDb(float trimDb) noexcept;
    void setBypass(bool bypassed) noexcept;

    [[nodiscard]] float getCurrentRailSagDb() const noexcept;

private:
    engine::PowerSummingEngine busSumming_;
    engine::NonLinearTransformerCore outputIron_[engine::kMaxChannels];

    engine::ConsoleBusSize busSize_{ engine::ConsoleBusSize::Production24 };
    float railSagAmount_{ 0.40f };
    float crosstalkPercent_{ 0.15f };
    float outputIronDrive_{ 1.0f };
    float masterTrimLinear_{ 1.0f };
    bool bypass_{ false };

    float vuMeter_[engine::kMaxChannels]{ 0.0f };
};

} // namespace wbs::m4141
