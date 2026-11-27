#pragma once

#include "MxlFlowTypes.hpp"
#include "MxlContinuousFlowReader.hpp"
#include "MxlContinuousFlowWriter.hpp"
#include "MxlDomainManager.hpp"
#include "../clap_wrapper/ClapModuleRegistry.hpp"
#include "../core/PluginTelemetryShm.hpp"

#include <atomic>
#include <thread>
#include <mutex>
#include <vector>
#include <string>
#include <memory>
#include <cmath>
#include <iostream>

namespace wbs::mxl {

struct MeterLevels {
    float peakInL{ 0.0f };
    float peakInR{ 0.0f };
    float peakOutL{ 0.0f };
    float peakOutR{ 0.0f };
    float gainReductionDb{ 0.0f };
    float rmsOutL{ 0.0f };
    float rmsOutR{ 0.0f };
};

class MxlAudioBridge {
public:
    MxlAudioBridge() = default;

    ~MxlAudioBridge() {
        stop();
    }

    bool init(const std::string& domain,
              const std::string& inputFlowId,
              const std::string& outputFlowLabel = "Ward-Beck Systems DSP Flow",
              uint32_t activeModuleIndex = 6) // default: M480 Limiter
    {
        domain_ = domain;
        inputFlowId_ = inputFlowId;
        outputFlowLabel_ = outputFlowLabel;
        activeModuleIndex_ = activeModuleIndex;

        // Initialize all DSP plugins
        const uint32_t moduleCount = wbs::clap::getModuleCount();
        plugins_.resize(moduleCount);
        for (uint32_t i = 0; i < moduleCount; ++i) {
            plugins_[i].reset(wbs::clap::createPluginInstance(i, nullptr));
            if (plugins_[i]) {
                plugins_[i]->init();
                plugins_[i]->activate(sampleRate_, 64, blockSize_);
            }
        }

        // Set up output flow descriptor
        outDesc_.id = generateUuidV4();
        outDesc_.label = outputFlowLabel_;
        outDesc_.description = "Ward-Beck Systems Real-Time DSP Micro-Server Output Flow";
        outDesc_.channelCount = 2;
        outDesc_.sampleRate = sampleRate_;
        outDesc_.bitDepth = 32;
        outDesc_.groupTag = "WBS-MicroServer:DSP";
        if (!inputFlowId_.empty()) {
            outDesc_.parents.push_back(inputFlowId_);
        }

        if (!writer_.init(domain_, outDesc_, 192000)) {
            std::cerr << "❌ Failed to initialize MXL Output Flow Writer\n";
            return false;
        }

        std::cout << "  ✓ MXL Output Flow published: " << outDesc_.id << " [" << outDesc_.label << "]\n";

        // Try connecting to input flow if specified
        if (!inputFlowId_.empty()) {
            if (reader_.connect(domain_, inputFlowId_)) {
                std::cout << "  ✓ Connected to MXL Input Flow: " << inputFlowId_ << "\n";
                hasLiveInput_ = true;
            } else {
                std::cout << "  ℹ️ Input Flow " << inputFlowId_ << " not yet available. Using Internal Test Tone Generator.\n";
                useTestGen_ = true;
            }
        } else {
            useTestGen_ = true;
            std::cout << "  ℹ️ No input flow specified. Running in Test Tone Generator -> DSP -> MXL Output Flow mode.\n";
        }

        // Register with Telemetry SHM
        registerTelemetry();

        return true;
    }

    bool subscribeInputFlow(const std::string& inputFlowId) {
        std::lock_guard<std::mutex> lock(bridgeMutex_);
        inputFlowId_ = inputFlowId;
        reader_.close();
        if (reader_.connect(domain_, inputFlowId_)) {
            hasLiveInput_ = true;
            useTestGen_ = false;
            std::cout << "  ✓ Switched to MXL Input Flow: " << inputFlowId_ << "\n";
            return true;
        } else {
            hasLiveInput_ = false;
            useTestGen_ = true;
            std::cerr << "  ⚠️ Failed to connect to input flow: " << inputFlowId_ << ". Using test tone generator.\n";
            return false;
        }
    }

    void start() {
        if (isRunning_.load()) return;
        isRunning_.store(true);
        workerThread_ = std::thread(&MxlAudioBridge::processingLoop, this);
    }

    void stop() {
        if (!isRunning_.load()) return;
        isRunning_.store(false);
        if (workerThread_.joinable()) {
            workerThread_.join();
        }
        reader_.close();
        writer_.close();
    }

    void selectModule(uint32_t moduleIndex) {
        std::lock_guard<std::mutex> lock(bridgeMutex_);
        if (moduleIndex < plugins_.size()) {
            activeModuleIndex_ = moduleIndex;
            updateTelemetryInfo();
        }
    }

    void setRackMode(bool enabled) {
        std::lock_guard<std::mutex> lock(bridgeMutex_);
        rackMode_ = enabled;
    }

    void setBypass(bool bypassed) {
        isBypassed_.store(bypassed);
    }

    void setTestGenFrequency(float freqHz) {
        testGenFreq_.store(freqHz);
    }

    void setTestGenActive(bool active) {
        useTestGen_.store(active);
    }

    bool setParameter(uint32_t moduleIndex, uint32_t paramId, float value) {
        std::lock_guard<std::mutex> lock(bridgeMutex_);
        if (moduleIndex < plugins_.size() && plugins_[moduleIndex]) {
            clap_param_info_t info{};
            if (plugins_[moduleIndex]->paramsGetInfo(paramId, &info)) {
                plugins_[moduleIndex]->applyParameterPublic(paramId, value);
                return true;
            }
        }
        return false;
    }

    MeterLevels getMeters() const noexcept {
        MeterLevels m;
        m.peakInL = peakInL_.load();
        m.peakInR = peakInR_.load();
        m.peakOutL = peakOutL_.load();
        m.peakOutR = peakOutR_.load();
        m.gainReductionDb = gainReductionDb_.load();
        m.rmsOutL = rmsOutL_.load();
        m.rmsOutR = rmsOutR_.load();
        return m;
    }

    const std::string& getInputFlowId() const noexcept { return inputFlowId_; }
    const std::string& getOutputFlowId() const noexcept { return outDesc_.id; }
    uint32_t getActiveModuleIndex() const noexcept { return activeModuleIndex_; }
    bool isRackMode() const noexcept { return rackMode_; }
    bool isBypassed() const noexcept { return isBypassed_.load(); }
    bool isTestGenActive() const noexcept { return useTestGen_.load(); }
    bool isRunning() const noexcept { return isRunning_.load(); }
    uint64_t getFramesProcessed() const noexcept { return totalFramesProcessed_.load(); }

private:
    void registerTelemetry() {
        const char* title = "WBS MXL Micro-Server Host";
        const char* modelCode = "MXL-2030";
        const char* hostName  = "DMF-MXL-Host";

        shmSlot_ = wbs::telemetry::PluginTelemetryBroker::getInstance().registerPlugin(
            999, // instanceId for MXL micro server
            activeModuleIndex_,
            title,
            modelCode,
            hostName,
            sampleRate_,
            blockSize_,
            0
        );
        updateTelemetryInfo();
    }

    void updateTelemetryInfo() {
        if (!shmSlot_) return;
        if (activeModuleIndex_ < plugins_.size() && plugins_[activeModuleIndex_]) {
            const auto* desc = plugins_[activeModuleIndex_]->getClapPlugin()->desc;
            if (desc) {
                std::strncpy(shmSlot_->pluginTitle, desc->name, sizeof(shmSlot_->pluginTitle) - 1);
                std::strncpy(shmSlot_->modelCode, desc->id, sizeof(shmSlot_->modelCode) - 1);
            }
            shmSlot_->moduleIndex = activeModuleIndex_;
        }
    }

    void processingLoop() {
        const size_t kFrames = blockSize_;
        std::vector<float> leftIn(kFrames, 0.0f);
        std::vector<float> rightIn(kFrames, 0.0f);
        std::vector<float> leftOut(kFrames, 0.0f);
        std::vector<float> rightOut(kFrames, 0.0f);

        const MxlRational rate{ static_cast<int64_t>(sampleRate_), 1 };
        uint64_t nextIndex = kUndefinedIndex;

        while (isRunning_.load()) {
            bool gotMxlFrame = false;

            // 1. Ingest audio from MXL Reader or Internal Test Generator
            if (hasLiveInput_ && reader_.isConnected()) {
                if (nextIndex == kUndefinedIndex) {
                    uint64_t head = reader_.getHeadIndex();
                    if (head != kUndefinedIndex && head >= kFrames) {
                        nextIndex = head;
                    }
                }

                if (nextIndex != kUndefinedIndex) {
                    float* ptrs[2] = { leftIn.data(), rightIn.data() };
                    // Read with 20ms timeout
                    MxlStatus st = reader_.readAudioPlanar(nextIndex, ptrs, kFrames, 20000000ULL);
                    if (st == MXL_OK) {
                        gotMxlFrame = true;
                        nextIndex += kFrames;
                    } else if (st == MXL_ERR_OUT_OF_RANGE_TOO_LATE) {
                        // Underflow: Catch up to writer head
                        uint64_t head = reader_.getHeadIndex();
                        if (head != kUndefinedIndex) nextIndex = head;
                    }
                }
            }

            if (!gotMxlFrame) {
                // Generate Reference Test Tone (Sine 1kHz at -18 dBFS)
                const double phaseInc = 2.0 * M_PI * testGenFreq_.load() / sampleRate_;
                for (size_t i = 0; i < kFrames; ++i) {
                    const float s = 0.125f * static_cast<float>(std::sin(testGenPhase_));
                    testGenPhase_ += phaseInc;
                    if (testGenPhase_ > 2.0 * M_PI) testGenPhase_ -= 2.0 * M_PI;
                    leftIn[i] = s;
                    rightIn[i] = s;
                }

                // Clock pacing for test generator mode: index based on system TAI time
                uint64_t currentTaiNs = getMxlTimestampNs();
                uint64_t systemIndex = timestampToIndex(rate, currentTaiNs);
                if (nextIndex == kUndefinedIndex || systemIndex > nextIndex + kFrames * 2) {
                    nextIndex = systemIndex;
                }
            }

            // Copy input to output buffers before DSP
            std::memcpy(leftOut.data(), leftIn.data(), kFrames * sizeof(float));
            std::memcpy(rightOut.data(), rightIn.data(), kFrames * sizeof(float));

            // Measure Input Peak Meters
            float inPkL = 0.0f;
            float inPkR = 0.0f;
            for (size_t i = 0; i < kFrames; ++i) {
                inPkL = std::max(inPkL, std::abs(leftIn[i]));
                inPkR = std::max(inPkR, std::abs(rightIn[i]));
            }
            peakInL_.store(inPkL);
            peakInR_.store(inPkR);

            // 2. Execute DSP Processing through Ward-Beck Module(s)
            float curGrDb = 0.0f;
            if (!isBypassed_.load()) {
                std::lock_guard<std::mutex> lock(bridgeMutex_);
                if (rackMode_) {
                    for (auto& p : plugins_) {
                        if (p) {
                            clap_audio_buffer_t audioIn{};
                            float* inPtrs[2] = { leftOut.data(), rightOut.data() };
                            audioIn.data32 = inPtrs;
                            audioIn.channel_count = 2;

                            clap_audio_buffer_t audioOut{};
                            float* outPtrs[2] = { leftOut.data(), rightOut.data() };
                            audioOut.data32 = outPtrs;
                            audioOut.channel_count = 2;

                            clap_process_t proc{};
                            proc.frames_count = static_cast<uint32_t>(kFrames);
                            proc.audio_inputs = &audioIn;
                            proc.audio_inputs_count = 1;
                            proc.audio_outputs = &audioOut;
                            proc.audio_outputs_count = 1;

                            p->process(&proc);
                        }
                    }
                } else if (activeModuleIndex_ < plugins_.size() && plugins_[activeModuleIndex_]) {
                    auto& p = plugins_[activeModuleIndex_];
                    clap_audio_buffer_t audioIn{};
                    float* inPtrs[2] = { leftOut.data(), rightOut.data() };
                    audioIn.data32 = inPtrs;
                    audioIn.channel_count = 2;

                    clap_audio_buffer_t audioOut{};
                    float* outPtrs[2] = { leftOut.data(), rightOut.data() };
                    audioOut.data32 = outPtrs;
                    audioOut.channel_count = 2;

                    clap_process_t proc{};
                    proc.frames_count = static_cast<uint32_t>(kFrames);
                    proc.audio_inputs = &audioIn;
                    proc.audio_inputs_count = 1;
                    proc.audio_outputs = &audioOut;
                    proc.audio_outputs_count = 1;

                    p->process(&proc);
                }
            }

            // Measure Output Meters
            float outPkL = 0.0f;
            float outPkR = 0.0f;
            float sumSqL = 0.0f;
            float sumSqR = 0.0f;
            for (size_t i = 0; i < kFrames; ++i) {
                outPkL = std::max(outPkL, std::abs(leftOut[i]));
                outPkR = std::max(outPkR, std::abs(rightOut[i]));
                sumSqL += leftOut[i] * leftOut[i];
                sumSqR += rightOut[i] * rightOut[i];
            }
            peakOutL_.store(outPkL);
            peakOutR_.store(outPkR);
            rmsOutL_.store(std::sqrt(sumSqL / kFrames));
            rmsOutR_.store(std::sqrt(sumSqR / kFrames));
            gainReductionDb_.store(curGrDb);

            // Update SHM Telemetry
            if (shmSlot_) {
                shmSlot_->peakInL = inPkL;
                shmSlot_->peakInR = inPkR;
                shmSlot_->peakOutL = outPkL;
                shmSlot_->peakOutR = outPkR;
                shmSlot_->gainReductionDb = curGrDb;
                shmSlot_->lastTimestampNs = getMxlTimestampNs();
                __atomic_fetch_add(&shmSlot_->updateSeq, 1, __ATOMIC_RELEASE);
            }

            // 3. Transmit Processed Audio to MXL Output Flow
            const float* outPtrs[2] = { leftOut.data(), rightOut.data() };
            writer_.writeAudioPlanar(nextIndex, outPtrs, kFrames);

            totalFramesProcessed_.fetch_add(kFrames);
            nextIndex += kFrames;

            // In test generator mode, sleep to real-time audio cadence (~5.33ms per 256 samples @ 48kHz)
            if (!gotMxlFrame) {
                const auto sleepDuration = std::chrono::microseconds(kFrames * 1000000 / sampleRate_);
                std::this_thread::sleep_for(sleepDuration);
            }
        }
    }

    std::string domain_{ kDefaultDomainPath };
    std::string inputFlowId_;
    std::string outputFlowLabel_;
    MxlFlowDescriptor outDesc_;

    MxlContinuousFlowReader reader_;
    MxlContinuousFlowWriter writer_;

    std::vector<std::unique_ptr<wbs::clap::ClapPluginInstance>> plugins_;
    uint32_t activeModuleIndex_{ 6 }; // Default: M480 Broadcast Limiter
    bool rackMode_{ false };
    std::atomic<bool> isBypassed_{ false };
    std::atomic<bool> useTestGen_{ false };
    std::atomic<float> testGenFreq_{ 1000.0f };
    double testGenPhase_{ 0.0 };

    bool hasLiveInput_{ false };
    uint32_t sampleRate_{ 48000 };
    size_t blockSize_{ 256 };

    std::atomic<bool> isRunning_{ false };
    std::thread workerThread_;
    std::mutex bridgeMutex_;

    std::atomic<float> peakInL_{ 0.0f };
    std::atomic<float> peakInR_{ 0.0f };
    std::atomic<float> peakOutL_{ 0.0f };
    std::atomic<float> peakOutR_{ 0.0f };
    std::atomic<float> rmsOutL_{ 0.0f };
    std::atomic<float> rmsOutR_{ 0.0f };
    std::atomic<float> gainReductionDb_{ 0.0f };
    std::atomic<uint64_t> totalFramesProcessed_{ 0 };

    wbs::telemetry::ShmPluginSlot* shmSlot_{ nullptr };
};

} // namespace wbs::mxl
