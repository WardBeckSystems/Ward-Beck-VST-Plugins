#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/StateVariableCore.hpp"
#include "../core/PwmChopperCore.hpp"
#include "../core/PowerSummingEngine.hpp"
#include "../core/NonLinearCore.hpp"

namespace wbs::master_strip {

enum class EqCircuitModel : uint8_t {
    M402_Stepped = 0,
    M462A_Channel,
    M462B_Parametric,
    M522B_Broadcast
};

enum class RoutingOrder : uint8_t {
    EqThenDynamics = 0,
    DynamicsThenEq
};

class MasterChannelStripProcessor : public engine::SharedPluginFrame {
public:
    MasterChannelStripProcessor();
    ~MasterChannelStripProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Routing & Global Setters
    void setPreampGainDb(float gainDb) noexcept;
    void setPreampDrive(float ironPercent) noexcept;
    void setEqCircuit(EqCircuitModel model) noexcept;
    void setRouting(RoutingOrder routing) noexcept;
    void setMasterFaderDb(float faderDb) noexcept;
    void setPhaseInvert(bool invert) noexcept;
    void setBypass(bool bypassed) noexcept;

    // Sub-module setters
    void setHpfFrequency(float freqHz) noexcept;
    void setLpfFrequency(float freqHz) noexcept;
    void setPwmCompressor(float threshDb, float ratio, float makeupDb) noexcept;
    void setCompThreshold(float threshDb) noexcept { pwmThresh_ = threshDb; }
    void setCompRatio(float ratio) noexcept { pwmRatio_ = ratio; }
    void setCompMakeupDb(float makeupDb) noexcept { pwmMakeup_ = std::pow(10.0f, makeupDb / 20.0f); }
    void setLimiterThresholdDb(float threshDb) noexcept;

    // Aux & Bus Routing Setters
    void setAuxSendDb(size_t auxIdx, float gainDb) noexcept {
        if (auxIdx < 4) {
            auxSendsLinear_[auxIdx] = (gainDb <= -59.5f) ? 0.0f : std::pow(10.0f, gainDb / 20.0f);
        }
    }
    void setAuxPre(bool pre) noexcept { auxPre_ = pre; }
    void setMasterAssign(size_t masIdx, bool active) noexcept {
        if (masIdx < 2) masterAssign_[masIdx] = active;
    }
    void setSubAssign(size_t subIdx, bool active) noexcept {
        if (subIdx < 6) subAssign_[subIdx] = active;
    }
    void setPan(float panPercent) noexcept {
        pan_ = std::clamp(panPercent / 100.0f, -1.0f, 1.0f);
    }

    [[nodiscard]] float getInputMeter(size_t ch) const noexcept;
    [[nodiscard]] float getOutputMeter(size_t ch) const noexcept;
    [[nodiscard]] float getCompGrMeter(size_t ch) const noexcept;

private:
    // Input / Output Stage
    engine::NonLinearTransformerCore inputTransformer_[engine::kMaxChannels];
    engine::NonLinearTransformerCore outputDriver_[engine::kMaxChannels];

    // M404 Filters
    engine::StateVariableFilterCore hpfFilter_[engine::kMaxChannels];
    engine::StateVariableFilterCore lpfFilter_[engine::kMaxChannels];

    // Selectable EQ cores (4 state-variable bands per channel)
    engine::StateVariableFilterCore eqBands_[engine::kMaxChannels][4];

    // Dynamics cores
    engine::PwmChopperDynamicsCore pwmComp_[engine::kMaxChannels];
    float limFastEnv_[engine::kMaxChannels]{ 0.0f };

    float preampGainLinear_{ 1.0f };
    float preampIronDrive_{ 0.20f };
    EqCircuitModel eqModel_{ EqCircuitModel::M462B_Parametric };
    RoutingOrder routing_{ RoutingOrder::EqThenDynamics };
    float masterFaderLinear_{ 1.0f };
    bool phaseInvert_{ false };
    bool bypass_{ false };

    // Aux sends, Subgroups & Master routing
    float auxSendsLinear_[4]{ 0.316f, 0.316f, 0.316f, 0.316f };
    bool auxPre_{ false };
    bool masterAssign_[2]{ true, true };
    bool subAssign_[6]{ false, false, false, false, false, false };
    float pan_{ 0.0f }; // -1.0 to +1.0

    float hpfFreq_{ 20.0f };
    float lpfFreq_{ 25000.0f };
    float pwmThresh_{ -12.0f };
    float pwmRatio_{ 2.0f };
    float pwmMakeup_{ 1.0f };
    float limThreshLinear_{ 0.98f };

    float inMeter_[engine::kMaxChannels]{ 0.0f };
    float outMeter_[engine::kMaxChannels]{ 0.0f };
    float compGrMeter_[engine::kMaxChannels]{ 0.0f };
};

} // namespace wbs::master_strip
