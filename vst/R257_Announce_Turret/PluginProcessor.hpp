#pragma once

#include "../core/SharedPluginFrame.hpp"
#include "../core/StateVariableCore.hpp"
#include "../core/NonLinearCore.hpp"
#include "../core/BallisticsCore.hpp"

#include <array>
#include <atomic>
#include <cmath>
#include <string>

namespace wbs::r257 {

constexpr size_t kNumProgramSources = 8;

enum class AnnounceMicState : int {
    Off = 0,
    On = 1
};

enum class SourceSelection : int {
    Pgm = 0,
    Aud = 1,
    Aux = 2,
    Air = 3,
    Cue = 4,
    Cr  = 5,
    Ext1 = 6,
    Ext2 = 7
};

class R257PluginProcessor : public engine::SharedPluginFrame {
public:
    R257PluginProcessor();
    ~R257PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Controls
    void setMicState(bool on) noexcept;
    void setCoughMute(bool muted) noexcept;
    void setTalkback(bool active) noexcept;
    void setMonitorLevelDb(float db) noexcept;
    void setHeadsetLevelDb(float db) noexcept;
    void setSourceSelect(int sourceIdx) noexcept;
    void setMicPreampGainDb(float gainDb) noexcept;
    void setHpfRumble(bool enabled) noexcept;
    void setMonitorAutoMute(bool autoMute) noexcept;
    void setTbDuckingDepthDb(float depthDb) noexcept;
    void setBypass(bool bypassed) noexcept;

    // Queries
    [[nodiscard]] bool getMicState() const noexcept { return micOn_; }
    [[nodiscard]] bool getCoughMute() const noexcept { return coughMute_; }
    [[nodiscard]] bool getTalkback() const noexcept { return talkbackActive_; }
    [[nodiscard]] float getMonitorLevelDb() const noexcept { return monitorLevelDb_; }
    [[nodiscard]] float getHeadsetLevelDb() const noexcept { return headsetLevelDb_; }
    [[nodiscard]] int getSourceSelect() const noexcept { return selectedSource_; }
    [[nodiscard]] float getMicPreampGainDb() const noexcept { return micPreampGainDb_; }
    [[nodiscard]] bool getHpfRumble() const noexcept { return hpfRumble_; }
    [[nodiscard]] bool getMonitorAutoMute() const noexcept { return monitorAutoMute_; }
    [[nodiscard]] float getTbDuckingDepthDb() const noexcept { return tbDuckingDepthDb_; }
    [[nodiscard]] bool getBypass() const noexcept { return bypass_; }

    [[nodiscard]] bool isMonitorMuted() const noexcept { return monitorSpeakerMuted_; }
    [[nodiscard]] float getCurrentDuckDb() const noexcept { return currentDuckDb_; }
    [[nodiscard]] float getMicPeak() const noexcept { return meterMicPeak_; }
    [[nodiscard]] float getHeadsetPeak() const noexcept { return meterHeadsetPeak_; }
    [[nodiscard]] float getMonitorPeak() const noexcept { return meterMonitorPeak_; }

private:
    // Parameters
    bool micOn_{ false };
    bool coughMute_{ false };
    bool talkbackActive_{ false };
    float monitorLevelDb_{ -6.0f };
    float headsetLevelDb_{ 0.0f };
    int selectedSource_{ 0 };
    float micPreampGainDb_{ 12.0f };
    bool hpfRumble_{ true };
    bool monitorAutoMute_{ true };
    float tbDuckingDepthDb_{ -20.0f };
    bool bypass_{ false };

    // DSP State
    float micGainRamp_{ 0.0f };       // Clickless optical switching envelope (0.0 to 1.0)
    float duckRamp_{ 0.0f };          // Talkback ducking envelope (0.0 = no duck, 1.0 = full duck)
    float currentDuckDb_{ 0.0f };
    bool monitorSpeakerMuted_{ false };

    float alphaMicRamp_{ 0.05f };     // ~5ms ramp for click-free mic relay
    float alphaDuckAttack_{ 0.15f };  // ~2ms duck attack
    float alphaDuckRelease_{ 0.999f };// ~150ms duck release

    engine::StateVariableFilterCore micHpfFilter_;
    engine::NonLinearCore preampSaturation_;

    // Test tone generator for offline source auditioning
    double testTonePhase_{ 0.0 };

    // Meters
    float meterMicPeak_{ 0.0f };
    float meterHeadsetPeak_{ 0.0f };
    float meterMonitorPeak_{ 0.0f };
};

} // namespace wbs::r257
