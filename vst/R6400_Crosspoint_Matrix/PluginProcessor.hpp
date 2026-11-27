#pragma once
#include "../core/SharedPluginFrame.hpp"
#include "../core/MatrixBridge.hpp"
#include <array>
#include <string>
#include <vector>
#include <mutex>
#include <atomic>

namespace wbs::r6400 {

constexpr size_t kMaxMatrixSize = 64;
constexpr size_t kMaxSalvos = 8;

enum class MatrixDensity : uint8_t {
    Matrix8x8 = 0,
    Matrix16x16 = 1,
    Matrix32x32 = 2,
    Matrix64x64 = 3
};

struct VirtualFieldPanel {
    std::string panelId;
    std::string ipAddress;
    uint32_t lastSequence;
    uint64_t lastPingTimeMs;
    bool isActive;
};

class R6400PluginProcessor : public engine::SharedPluginFrame, public IMatrixController {
public:
    R6400PluginProcessor();
    ~R6400PluginProcessor() override;

    void prepareModule(double hostRate, double oversampledRate, size_t maxBlockSize, size_t numChannels) override;
    void releaseModule() override;
    void updateParametersFromHost() noexcept override;
    void processModuleSlice(engine::AudioBlock& slice) noexcept override;
    void updateMeters(const engine::AudioBlock& audioBlock) noexcept override;

    // IMatrixController implementation for Web Server / Pub-Sub
    std::string getMatrixJson() override;
    bool executeCommand(const std::string& cmdJson) override;

    // Density and Matrix Configuration
    void setMatrixDensity(MatrixDensity density) noexcept;
    [[nodiscard]] MatrixDensity getMatrixDensity() const noexcept { return density_; }
    [[nodiscard]] size_t getActiveChannelCount() const noexcept;

    // Core Crosspoint Routing
    void routeCrosspoint(size_t src, size_t dst, bool takeImmediate = true) noexcept;
    void armCrosspoint(size_t src, size_t dst) noexcept;
    void executeTake() noexcept;
    void disconnectDestination(size_t dst) noexcept;
    void setDestinationLock(size_t dst, bool locked) noexcept;
    [[nodiscard]] int32_t getRoutedSource(size_t dst) const noexcept;
    [[nodiscard]] int32_t getArmedSource(size_t dst) const noexcept;
    [[nodiscard]] bool isDestinationLocked(size_t dst) const noexcept;

    // Salvo Preset Management
    void storeSalvo(size_t salvoIndex) noexcept;
    void recallSalvo(size_t salvoIndex) noexcept;

    // Virtual Field Panel Aggregation
    void registerVirtualPanel(const std::string& panelId, const std::string& ipAddress);
    void unregisterVirtualPanel(const std::string& panelId);
    [[nodiscard]] size_t getConnectedPanelCount() const noexcept;

    // Alphanumeric Labels (8-character broadcast mnemonics)
    void setSourceLabel(size_t src, const std::string& label);
    void setDestLabel(size_t dst, const std::string& label);
    [[nodiscard]] std::string getSourceLabel(size_t src) const;
    [[nodiscard]] std::string getDestLabel(size_t dst) const;

    // Audio & Switching Parameters
    void setCrossfadeTimeMs(float ms) noexcept;
    [[nodiscard]] float getCrossfadeTimeMs() const noexcept { return crossfadeMs_; }
    void setMasterTrimDb(float db) noexcept;
    [[nodiscard]] float getMasterTrimDb() const noexcept { return masterTrimDb_; }
    void setBypass(bool bypass) noexcept { bypass_ = bypass; }
    [[nodiscard]] bool isBypassed() const noexcept { return bypass_; }

    // Live Metering
    [[nodiscard]] float getInputPeak(size_t ch) const noexcept;
    [[nodiscard]] float getOutputPeak(size_t ch) const noexcept;

    // Selection bus for remote control panel UI
    void setSelectedDest(size_t dst) noexcept { selectedDest_ = dst < kMaxMatrixSize ? dst : 0; }
    [[nodiscard]] size_t getSelectedDest() const noexcept { return selectedDest_; }
    void setSelectedSource(size_t src) noexcept { selectedSource_ = src < kMaxMatrixSize ? src : 0; }
    [[nodiscard]] size_t getSelectedSource() const noexcept { return selectedSource_; }

    [[nodiscard]] std::vector<VirtualFieldPanel> getVirtualPanels() const;

    // Global Active Instance Registry for Web Server / Pub-Sub integration
    static R6400PluginProcessor* getActiveInstance() noexcept { return s_activeInstance.load(); }

private:
    static inline std::atomic<R6400PluginProcessor*> s_activeInstance{ nullptr };

    MatrixDensity density_{ MatrixDensity::Matrix16x16 };
    float crossfadeMs_{ 5.0f };
    float masterTrimDb_{ 0.0f };
    float masterGainLinear_{ 1.0f };
    bool bypass_{ false };

    // Selection bus for remote control panel UI
    size_t selectedDest_{ 0 };
    size_t selectedSource_{ 0 };

    // Active crosspoint states
    // -1 = Disconnected / Muted, 0..63 = Routed Source Index
    std::array<std::atomic<int32_t>, kMaxMatrixSize> currentSource_{};
    std::array<std::atomic<int32_t>, kMaxMatrixSize> targetSource_{};
    std::array<std::atomic<int32_t>, kMaxMatrixSize> armedSource_{};
    std::array<std::atomic<bool>, kMaxMatrixSize> destLocked_{};

    // Equal-Power S-Curve Crossfading states for clickless on-air switching
    struct CrossfadeState {
        int32_t fromSource{ -1 };
        int32_t toSource{ -1 };
        size_t sampleCount{ 0 };
        size_t totalSamples{ 240 }; // 5ms @ 48kHz
        bool isCrossfading{ false };
    };
    std::array<CrossfadeState, kMaxMatrixSize> xfaders_{};

    // Salvo Presets (8 snapshot banks of 64 crosspoints)
    std::array<std::array<int32_t, kMaxMatrixSize>, kMaxSalvos> salvos_{};

    // 8-character broadcast labels
    mutable std::mutex labelMutex_;
    std::array<std::string, kMaxMatrixSize> sourceLabels_{};
    std::array<std::string, kMaxMatrixSize> destLabels_{};

    // Virtual Field Panel Registry
    mutable std::mutex panelMutex_;
    std::vector<VirtualFieldPanel> fieldPanels_{};

    // Peak Detectors
    std::array<std::atomic<float>, kMaxMatrixSize> inPeaks_{};
    std::array<std::atomic<float>, kMaxMatrixSize> outPeaks_{};

    // Internal synthetic test tone generator (1 kHz sine for field diagnostics)
    double testTonePhase_{ 0.0 };

    // Scratch buffer for audio processing to prevent in-place overwriting
    alignas(engine::kSimdAlignment) std::array<std::array<float, engine::kInnerSliceSize>, kMaxMatrixSize> inputScratch_{};
};

} // namespace wbs::r6400
