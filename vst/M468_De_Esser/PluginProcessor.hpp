#pragma once
#include "../core/SharedPluginFrame.hpp"
#include <atomic>

namespace wbs::m468 {

enum class DeEssMode : uint8_t {
    Wideband = 0,
    SplitBand = 1
};

class M468PluginProcessor : public engine::SharedPluginFrame {
public:
    M468PluginProcessor();
    ~M468PluginProcessor() override = default;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // Parameter Setters
    void setDsFreq(float hz) noexcept { dsFreq_ = hz; }
    void setThreshold(float db) noexcept { thresholdDb_ = db; }
    void setDepth(float db) noexcept { depthDb_ = db; }
    void setFilterQ(float q) noexcept { filterQ_ = q; }
    void setRelease(float sec) noexcept { releaseSec_ = sec; }

    void setDsIn(bool enabled) noexcept { dsIn_ = enabled; }
    void setListenMode(bool listen) noexcept { listenMode_ = listen; }
    void setMode(DeEssMode mode) noexcept { mode_ = mode; }
    void setInsertIn(bool enabled) noexcept { insIn_ = enabled; }

    // Telemetry Getters
    [[nodiscard]] float getGainReductionDb() const noexcept { return grDb_; }
    [[nodiscard]] bool isSibilanceDetected() const noexcept { return sDetect_; }
    [[nodiscard]] bool isDsIn() const noexcept { return dsIn_; }
    [[nodiscard]] bool isListenMode() const noexcept { return listenMode_; }
    [[nodiscard]] DeEssMode getMode() const noexcept { return mode_; }
    [[nodiscard]] bool isInsertIn() const noexcept { return insIn_; }

private:
    double sampleRate_{ 48000.0 };

    // Continuous Parameters
    float dsFreq_{ 4500.0f };       // 1 kHz to 10 kHz
    float thresholdDb_{ -18.0f };   // -30 dB to +10 dB
    float depthDb_{ 12.0f };        // 0 dB to 20 dB
    float filterQ_{ 2.0f };         // 0.7 to 4.0
    float releaseSec_{ 0.080f };    // 0.020 to 0.250 s

    // Switches
    bool dsIn_{ true };
    bool listenMode_{ false };
    DeEssMode mode_{ DeEssMode::SplitBand };
    bool insIn_{ true };

    // DSP State
    float envelope_{ 0.0f };
    float grDb_{ 0.0f };
    bool sDetect_{ false };

    // Sidechain Bandpass Filter
    float bpB0_{ 1.0f }, bpB1_{ 0.0f }, bpB2_{ 0.0f };
    float bpA1_{ 0.0f }, bpA2_{ 0.0f };
    float bpX1_{ 0.0f }, bpX2_{ 0.0f };
    float bpY1_{ 0.0f }, bpY2_{ 0.0f };

    // Split-Band Crossover Filter (1-pole or 2-pole Linkwitz-Riley low-pass)
    float lpX1_{ 0.0f }, lpY1_{ 0.0f };

    void updateFilters() noexcept;
};

} // namespace wbs::m468
