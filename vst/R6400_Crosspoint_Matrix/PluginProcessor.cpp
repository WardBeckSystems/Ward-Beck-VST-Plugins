#include "PluginProcessor.hpp"
#include <cmath>
#include <algorithm>
#include <cstring>
#include <chrono>

namespace wbs::r6400 {

namespace {
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kHalfPi = 1.57079632679489661923f;

    const char* const kDefaultSourceNames[16] = {
        "MIC 1   ", "MIC 2   ", "LINE 1  ", "LINE 2  ",
        "ST-A L  ", "ST-A R  ", "DAW 1   ", "DAW 2   ",
        "SAT 1   ", "SAT 2   ", "OB TRK 1", "OB TRK 2",
        "VTR 1   ", "VTR 2   ", "TONE 1K ", "SILENCE "
    };

    const char* const kDefaultDestNames[16] = {
        "TX PGM 1", "TX PGM 2", "MON CR L", "MON CR R",
        "STUDIO L", "STUDIO R", "REC 1   ", "REC 2   ",
        "IFB PGM ", "IFB DIR ", "TRANS 1 ", "TRANS 2 ",
        "WEB STR1", "WEB STR2", "AUX 1   ", "AUX 2   "
    };

    int extractIntField(const std::string& json, const std::string& key) {
        size_t pos = json.find("\"" + key + "\"");
        if (pos == std::string::npos) return -1;
        size_t colon = json.find(':', pos);
        if (colon == std::string::npos) return -1;
        size_t valPos = colon + 1;
        while (valPos < json.size() && (json[valPos] == ' ' || json[valPos] == '\t' || json[valPos] == '"')) {
            valPos++;
        }
        if (valPos >= json.size() || (json[valPos] != '-' && !std::isdigit(static_cast<unsigned char>(json[valPos])))) {
            return -1;
        }
        return std::atoi(json.c_str() + valPos);
    }

    bool extractBoolField(const std::string& json, const std::string& key) {
        size_t pos = json.find("\"" + key + "\"");
        if (pos == std::string::npos) return false;
        size_t colon = json.find(':', pos);
        if (colon == std::string::npos) return false;
        size_t endPos = json.find_first_of(",}", colon);
        if (endPos == std::string::npos) endPos = json.size();
        return json.find("true", colon) < endPos;
    }

    std::string extractStringField(const std::string& json, const std::string& key) {
        size_t pos = json.find("\"" + key + "\"");
        if (pos == std::string::npos) return "";
        size_t colon = json.find(':', pos);
        if (colon == std::string::npos) return "";
        size_t q1 = json.find('"', colon);
        if (q1 == std::string::npos) return "";
        size_t q2 = json.find('"', q1 + 1);
        if (q2 == std::string::npos) return "";
        return json.substr(q1 + 1, q2 - q1 - 1);
    }
}

R6400PluginProcessor::R6400PluginProcessor()
    : engine::SharedPluginFrame("Ward-Beck R6400 Broadcast Crosspoint Matrix Router", "R6400") {
    defaultOversampling_ = engine::OversamplingRate::None;

    s_activeInstance.store(this);
    MatrixBridge::registerController(this);

    // Initialize crosspoints: default 1-to-1 diagonal patch
    for (size_t i = 0; i < kMaxMatrixSize; ++i) {
        currentSource_[i].store(static_cast<int32_t>(i));
        targetSource_[i].store(static_cast<int32_t>(i));
        armedSource_[i].store(-1);
        destLocked_[i].store(false);
        inPeaks_[i].store(0.0f);
        outPeaks_[i].store(0.0f);

        xfaders_[i].fromSource = -1;
        xfaders_[i].toSource = -1;
        xfaders_[i].sampleCount = 0;
        xfaders_[i].totalSamples = 240;
        xfaders_[i].isCrossfading = false;

        // Initialize broadcast labels
        if (i < 16) {
            sourceLabels_[i] = kDefaultSourceNames[i];
            destLabels_[i] = kDefaultDestNames[i];
        } else {
            char buf[16];
            std::snprintf(buf, sizeof(buf), "SRC %02zu  ", i + 1);
            sourceLabels_[i] = buf;
            std::snprintf(buf, sizeof(buf), "DST %02zu  ", i + 1);
            destLabels_[i] = buf;
        }
    }

    // Initialize Salvos: Bank 0 = 1:1 Normal, Bank 1 = All Muted (-1)
    for (size_t s = 0; s < kMaxSalvos; ++s) {
        for (size_t i = 0; i < kMaxMatrixSize; ++i) {
            if (s == 0) {
                salvos_[s][i] = static_cast<int32_t>(i);
            } else if (s == 1) {
                salvos_[s][i] = -1; // Mute
            } else {
                salvos_[s][i] = static_cast<int32_t>((i + s) % kMaxMatrixSize);
            }
        }
    }
}

R6400PluginProcessor::~R6400PluginProcessor() {
    MatrixBridge::unregisterController(this);
    R6400PluginProcessor* expected = this;
    s_activeInstance.compare_exchange_strong(expected, nullptr);
}

void R6400PluginProcessor::prepareModule(double hostRate, double /*oversampledRate*/, size_t /*maxBlockSize*/, size_t /*numChannels*/) {
    sampleRate_ = hostRate;
    const size_t totalFadeSamples = std::max(size_t(8), static_cast<size_t>(std::round(crossfadeMs_ * 0.001f * hostRate)));

    for (size_t i = 0; i < kMaxMatrixSize; ++i) {
        xfaders_[i].totalSamples = totalFadeSamples;
        xfaders_[i].sampleCount = 0;
        xfaders_[i].isCrossfading = false;
        inPeaks_[i].store(0.0f);
        outPeaks_[i].store(0.0f);
    }
}

void R6400PluginProcessor::releaseModule() {
    MatrixBridge::unregisterController(this);
    R6400PluginProcessor* expected = this;
    s_activeInstance.compare_exchange_strong(expected, nullptr);
}

void R6400PluginProcessor::updateParametersFromHost() noexcept {
    masterGainLinear_ = std::pow(10.0f, masterTrimDb_ / 20.0f);
}

size_t R6400PluginProcessor::getActiveChannelCount() const noexcept {
    switch (density_) {
        case MatrixDensity::Matrix8x8:   return 8;
        case MatrixDensity::Matrix16x16: return 16;
        case MatrixDensity::Matrix32x32: return 32;
        case MatrixDensity::Matrix64x64: return 64;
    }
    return 16;
}

void R6400PluginProcessor::setMatrixDensity(MatrixDensity density) noexcept {
    density_ = density;
}

void R6400PluginProcessor::routeCrosspoint(size_t src, size_t dst, bool takeImmediate) noexcept {
    if (dst >= kMaxMatrixSize) return;
    if (destLocked_[dst].load()) return;

    if (takeImmediate) {
        int32_t from = currentSource_[dst].load();
        int32_t to = (src < kMaxMatrixSize) ? static_cast<int32_t>(src) : -1;
        if (from != to) {
            auto& xf = xfaders_[dst];
            xf.fromSource = from;
            xf.toSource = to;
            xf.sampleCount = 0;
            xf.totalSamples = std::max(size_t(8), static_cast<size_t>(std::round(crossfadeMs_ * 0.001f * sampleRate_)));
            xf.isCrossfading = true;

            currentSource_[dst].store(to);
            targetSource_[dst].store(to);
        }
        armedSource_[dst].store(-1);
    } else {
        armCrosspoint(src, dst);
    }
}

void R6400PluginProcessor::armCrosspoint(size_t src, size_t dst) noexcept {
    if (dst >= kMaxMatrixSize) return;
    if (destLocked_[dst].load()) return;

    armedSource_[dst].store((src < kMaxMatrixSize) ? static_cast<int32_t>(src) : -1);
}

void R6400PluginProcessor::executeTake() noexcept {
    const size_t activeChannels = getActiveChannelCount();
    const size_t fadeSamples = std::max(size_t(8), static_cast<size_t>(std::round(crossfadeMs_ * 0.001f * sampleRate_)));

    for (size_t d = 0; d < activeChannels; ++d) {
        if (destLocked_[d].load()) continue;
        int32_t armed = armedSource_[d].load();
        if (armed >= -1 && armed != currentSource_[d].load()) {
            int32_t from = currentSource_[d].load();
            auto& xf = xfaders_[d];
            xf.fromSource = from;
            xf.toSource = armed;
            xf.sampleCount = 0;
            xf.totalSamples = fadeSamples;
            xf.isCrossfading = true;

            currentSource_[d].store(armed);
            targetSource_[d].store(armed);
            armedSource_[d].store(-1);
        }
    }
}

void R6400PluginProcessor::disconnectDestination(size_t dst) noexcept {
    routeCrosspoint(static_cast<size_t>(-1), dst, true);
}

void R6400PluginProcessor::setDestinationLock(size_t dst, bool locked) noexcept {
    if (dst < kMaxMatrixSize) {
        destLocked_[dst].store(locked);
    }
}

int32_t R6400PluginProcessor::getRoutedSource(size_t dst) const noexcept {
    return (dst < kMaxMatrixSize) ? currentSource_[dst].load() : -1;
}

int32_t R6400PluginProcessor::getArmedSource(size_t dst) const noexcept {
    return (dst < kMaxMatrixSize) ? armedSource_[dst].load() : -1;
}

bool R6400PluginProcessor::isDestinationLocked(size_t dst) const noexcept {
    return (dst < kMaxMatrixSize) ? destLocked_[dst].load() : false;
}

void R6400PluginProcessor::storeSalvo(size_t salvoIndex) noexcept {
    if (salvoIndex >= kMaxSalvos) return;
    for (size_t d = 0; d < kMaxMatrixSize; ++d) {
        salvos_[salvoIndex][d] = currentSource_[d].load();
    }
}

void R6400PluginProcessor::recallSalvo(size_t salvoIndex) noexcept {
    if (salvoIndex >= kMaxSalvos) return;
    const size_t activeChannels = getActiveChannelCount();
    const size_t fadeSamples = std::max(size_t(8), static_cast<size_t>(std::round(crossfadeMs_ * 0.001f * sampleRate_)));

    for (size_t d = 0; d < activeChannels; ++d) {
        if (destLocked_[d].load()) continue;
        int32_t target = salvos_[salvoIndex][d];
        int32_t from = currentSource_[d].load();
        if (target != from) {
            auto& xf = xfaders_[d];
            xf.fromSource = from;
            xf.toSource = target;
            xf.sampleCount = 0;
            xf.totalSamples = fadeSamples;
            xf.isCrossfading = true;

            currentSource_[d].store(target);
            targetSource_[d].store(target);
            armedSource_[d].store(-1);
        }
    }
}

void R6400PluginProcessor::registerVirtualPanel(const std::string& panelId, const std::string& ipAddress) {
    std::lock_guard<std::mutex> lock(panelMutex_);
    for (auto& p : fieldPanels_) {
        if (p.panelId == panelId) {
            p.ipAddress = ipAddress;
            p.isActive = true;
            p.lastPingTimeMs = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
            return;
        }
    }
    fieldPanels_.push_back({
        panelId,
        ipAddress,
        0,
        static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count()),
        true
    });
}

void R6400PluginProcessor::unregisterVirtualPanel(const std::string& panelId) {
    std::lock_guard<std::mutex> lock(panelMutex_);
    for (auto it = fieldPanels_.begin(); it != fieldPanels_.end(); ++it) {
        if (it->panelId == panelId) {
            fieldPanels_.erase(it);
            break;
        }
    }
}

size_t R6400PluginProcessor::getConnectedPanelCount() const noexcept {
    std::lock_guard<std::mutex> lock(panelMutex_);
    return fieldPanels_.size();
}

std::vector<VirtualFieldPanel> R6400PluginProcessor::getVirtualPanels() const {
    std::lock_guard<std::mutex> lock(panelMutex_);
    return fieldPanels_;
}

void R6400PluginProcessor::setSourceLabel(size_t src, const std::string& label) {
    if (src < kMaxMatrixSize) {
        std::lock_guard<std::mutex> lock(labelMutex_);
        std::string s = label;
        if (s.size() > 8) s.resize(8);
        while (s.size() < 8) s.push_back(' ');
        sourceLabels_[src] = s;
    }
}

void R6400PluginProcessor::setDestLabel(size_t dst, const std::string& label) {
    if (dst < kMaxMatrixSize) {
        std::lock_guard<std::mutex> lock(labelMutex_);
        std::string s = label;
        if (s.size() > 8) s.resize(8);
        while (s.size() < 8) s.push_back(' ');
        destLabels_[dst] = s;
    }
}

std::string R6400PluginProcessor::getSourceLabel(size_t src) const {
    if (src < kMaxMatrixSize) {
        std::lock_guard<std::mutex> lock(labelMutex_);
        return sourceLabels_[src];
    }
    return "        ";
}

std::string R6400PluginProcessor::getDestLabel(size_t dst) const {
    if (dst < kMaxMatrixSize) {
        std::lock_guard<std::mutex> lock(labelMutex_);
        return destLabels_[dst];
    }
    return "        ";
}

void R6400PluginProcessor::setCrossfadeTimeMs(float ms) noexcept {
    crossfadeMs_ = std::clamp(ms, 0.5f, 50.0f);
}

void R6400PluginProcessor::setMasterTrimDb(float db) noexcept {
    masterTrimDb_ = std::clamp(db, -24.0f, 12.0f);
    masterGainLinear_ = std::pow(10.0f, masterTrimDb_ / 20.0f);
}

float R6400PluginProcessor::getInputPeak(size_t ch) const noexcept {
    return (ch < kMaxMatrixSize) ? inPeaks_[ch].load() : 0.0f;
}

float R6400PluginProcessor::getOutputPeak(size_t ch) const noexcept {
    return (ch < kMaxMatrixSize) ? outPeaks_[ch].load() : 0.0f;
}

void R6400PluginProcessor::processModuleSlice(engine::AudioBlock& slice) noexcept {
    if (slice.numChannels == 0 || slice.numSamples == 0) return;

    if (bypass_) {
        // Direct pass-through
        return;
    }

    const size_t matrixDim = getActiveChannelCount();
    const size_t processChannels = std::min(slice.numChannels, matrixDim);
    const size_t numSamples = slice.numSamples;

    // 1. Snapshot input buffers into aligned scratch pad to eliminate in-place routing hazards
    for (size_t ch = 0; ch < processChannels; ++ch) {
        const float* srcPtr = slice.getChannelPointer(ch);
        float* dstScratch = inputScratch_[ch].data();
        std::memcpy(dstScratch, srcPtr, numSamples * sizeof(float));

        // Peak tracking on input
        float peak = 0.0f;
        for (size_t s = 0; s < numSamples; ++s) {
            float absVal = std::abs(dstScratch[s]);
            if (absVal > peak) peak = absVal;
        }
        if (peak > inPeaks_[ch].load()) inPeaks_[ch].store(peak);
    }

    // 2. Synthesize internal 1 kHz test sine for channel 14 ("TONE 1K") if matrixDim >= 16
    if (matrixDim >= 16 && processChannels >= 15) {
        const double phaseInc = (2.0 * kPi * 1000.0) / (sampleRate_ > 0 ? sampleRate_ : 48000.0);
        float* toneScratch = inputScratch_[14].data();
        for (size_t s = 0; s < numSamples; ++s) {
            toneScratch[s] = static_cast<float>(std::sin(testTonePhase_) * 0.707); // -3 dBFS reference
            testTonePhase_ += phaseInc;
            if (testTonePhase_ >= 2.0 * kPi) testTonePhase_ -= 2.0 * kPi;
        }
    }

    // 3. Matrix Crossbar routing with Equal-Power S-Curve Crossfade interpolation
    const float gain = masterGainLinear_;

    for (size_t dst = 0; dst < processChannels; ++dst) {
        float* outBuf = slice.getChannelPointer(dst);
        auto& xf = xfaders_[dst];

        if (xf.isCrossfading) {
            // Equal-power crossfade active
            const int32_t fromSrc = xf.fromSource;
            const int32_t toSrc = xf.toSource;
            const size_t totalSamples = xf.totalSamples > 0 ? xf.totalSamples : 240;

            const float* fromPtr = (fromSrc >= 0 && static_cast<size_t>(fromSrc) < processChannels)
                                       ? inputScratch_[fromSrc].data() : nullptr;
            const float* toPtr = (toSrc >= 0 && static_cast<size_t>(toSrc) < processChannels)
                                     ? inputScratch_[toSrc].data() : nullptr;

            for (size_t s = 0; s < numSamples; ++s) {
                float t = static_cast<float>(xf.sampleCount) / static_cast<float>(totalSamples);
                if (t > 1.0f) t = 1.0f;

                // Equal-Power Raised Cosine: cos(t * pi/2) and sin(t * pi/2)
                const float theta = t * kHalfPi;
                const float gainFrom = std::cos(theta);
                const float gainTo = std::sin(theta);

                float sampleVal = 0.0f;
                if (fromPtr) sampleVal += fromPtr[s] * gainFrom;
                if (toPtr) sampleVal += toPtr[s] * gainTo;

                outBuf[s] = sampleVal * gain;

                xf.sampleCount++;
                if (xf.sampleCount >= totalSamples) {
                    xf.isCrossfading = false;
                    // For remaining samples in slice, switch to pure target
                    for (size_t r = s + 1; r < numSamples; ++r) {
                        outBuf[r] = (toPtr ? toPtr[r] : 0.0f) * gain;
                    }
                    break;
                }
            }
        } else {
            // Steady state routing
            const int32_t src = currentSource_[dst].load();
            if (src >= 0 && static_cast<size_t>(src) < processChannels) {
                const float* srcData = inputScratch_[src].data();
                if (gain == 1.0f) {
                    std::memcpy(outBuf, srcData, numSamples * sizeof(float));
                } else {
                    for (size_t s = 0; s < numSamples; ++s) {
                        outBuf[s] = srcData[s] * gain;
                    }
                }
            } else {
                // Disconnected or Muted
                std::memset(outBuf, 0, numSamples * sizeof(float));
            }
        }

        // Peak tracking on output
        float peak = 0.0f;
        for (size_t s = 0; s < numSamples; ++s) {
            float absVal = std::abs(outBuf[s]);
            if (absVal > peak) peak = absVal;
        }
        if (peak > outPeaks_[dst].load()) outPeaks_[dst].store(peak);
    }
}

void R6400PluginProcessor::updateMeters(const engine::AudioBlock& /*audioBlock*/) noexcept {
    // Peak release decay (~300ms ballistics)
    constexpr float kDecayFactor = 0.92f;
    for (size_t i = 0; i < kMaxMatrixSize; ++i) {
        float inP = inPeaks_[i].load();
        inPeaks_[i].store(inP * kDecayFactor);

        float outP = outPeaks_[i].load();
        outPeaks_[i].store(outP * kDecayFactor);
    }
}

std::string R6400PluginProcessor::getMatrixJson() {
    const size_t dim = getActiveChannelCount();
    const char* densityName = "16x16";
    if (density_ == MatrixDensity::Matrix8x8) densityName = "8x8";
    else if (density_ == MatrixDensity::Matrix16x16) densityName = "16x16";
    else if (density_ == MatrixDensity::Matrix32x32) densityName = "32x32";
    else if (density_ == MatrixDensity::Matrix64x64) densityName = "64x64";

    std::ostringstream ss;
    ss << "{\"active\":true"
       << ",\"density\":\"" << densityName << "\""
       << ",\"dim\":" << dim
       << ",\"crossfadeMs\":" << crossfadeMs_
       << ",\"masterTrimDb\":" << masterTrimDb_
       << ",\"selectedDest\":" << selectedDest_
       << ",\"selectedSource\":" << selectedSource_
       << ",\"routes\":[";
    for (size_t d = 0; d < dim; ++d) {
        if (d > 0) ss << ",";
        ss << currentSource_[d].load();
    }
    ss << "],\"armed\":[";
    for (size_t d = 0; d < dim; ++d) {
        if (d > 0) ss << ",";
        ss << armedSource_[d].load();
    }
    ss << "],\"locked\":[";
    for (size_t d = 0; d < dim; ++d) {
        if (d > 0) ss << ",";
        ss << (destLocked_[d].load() ? "true" : "false");
    }
    ss << "],\"sourceLabels\":[";
    {
        std::lock_guard<std::mutex> lock(labelMutex_);
        for (size_t s = 0; s < dim; ++s) {
            if (s > 0) ss << ",";
            ss << "\"" << sourceLabels_[s] << "\"";
        }
    }
    ss << "],\"destLabels\":[";
    {
        std::lock_guard<std::mutex> lock(labelMutex_);
        for (size_t d = 0; d < dim; ++d) {
            if (d > 0) ss << ",";
            ss << "\"" << destLabels_[d] << "\"";
        }
    }
    ss << "],\"inPeaks\":[";
    for (size_t s = 0; s < dim; ++s) {
        if (s > 0) ss << ",";
        ss << inPeaks_[s].load();
    }
    ss << "],\"outPeaks\":[";
    for (size_t d = 0; d < dim; ++d) {
        if (d > 0) ss << ",";
        ss << outPeaks_[d].load();
    }
    ss << "],\"virtualPanels\":[";
    {
        std::lock_guard<std::mutex> lock(panelMutex_);
        for (size_t p = 0; p < fieldPanels_.size(); ++p) {
            if (p > 0) ss << ",";
            ss << "{\"panelId\":\"" << fieldPanels_[p].panelId << "\""
               << ",\"ip\":\"" << fieldPanels_[p].ipAddress << "\""
               << ",\"active\":" << (fieldPanels_[p].isActive ? "true" : "false")
               << ",\"lastPingMs\":" << fieldPanels_[p].lastPingTimeMs
               << "}";
        }
    }
    ss << "]}";
    return ss.str();
}

bool R6400PluginProcessor::executeCommand(const std::string& cmdJson) {
    std::string action = extractStringField(cmdJson, "action");
    if (action.empty()) {
        // Fallback for action without quotes or slight variation
        if (cmdJson.find("\"take\"") != std::string::npos) action = "take";
        else if (cmdJson.find("\"arm\"") != std::string::npos) action = "arm";
    }

    if (action == "take") {
        int dst = extractIntField(cmdJson, "dst");
        int src = extractIntField(cmdJson, "src");
        if (dst >= 0) {
            routeCrosspoint(static_cast<size_t>(src), static_cast<size_t>(dst), true);
            return true;
        }
    } else if (action == "arm") {
        int dst = extractIntField(cmdJson, "dst");
        int src = extractIntField(cmdJson, "src");
        if (dst >= 0) {
            armCrosspoint(static_cast<size_t>(src), static_cast<size_t>(dst));
            return true;
        }
    } else if (action == "take_armed" || action == "take_all") {
        executeTake();
        return true;
    } else if (action == "disconnect") {
        int dst = extractIntField(cmdJson, "dst");
        if (dst >= 0) {
            disconnectDestination(static_cast<size_t>(dst));
            return true;
        }
    } else if (action == "lock") {
        int dst = extractIntField(cmdJson, "dst");
        bool locked = extractBoolField(cmdJson, "locked");
        if (dst >= 0) {
            setDestinationLock(static_cast<size_t>(dst), locked);
            return true;
        }
    } else if (action == "salvo_recall") {
        int s = extractIntField(cmdJson, "salvo");
        if (s >= 0) {
            recallSalvo(static_cast<size_t>(s));
            return true;
        }
    } else if (action == "salvo_store") {
        int s = extractIntField(cmdJson, "salvo");
        if (s >= 0) {
            storeSalvo(static_cast<size_t>(s));
            return true;
        }
    } else if (action == "density") {
        std::string densStr = extractStringField(cmdJson, "density");
        int densInt = extractIntField(cmdJson, "density");
        if (densStr == "8x8") setMatrixDensity(MatrixDensity::Matrix8x8);
        else if (densStr == "16x16") setMatrixDensity(MatrixDensity::Matrix16x16);
        else if (densStr == "32x32") setMatrixDensity(MatrixDensity::Matrix32x32);
        else if (densStr == "64x64") setMatrixDensity(MatrixDensity::Matrix64x64);
        else if (densInt == 0) setMatrixDensity(MatrixDensity::Matrix8x8);
        else if (densInt == 1) setMatrixDensity(MatrixDensity::Matrix16x16);
        else if (densInt == 2) setMatrixDensity(MatrixDensity::Matrix32x32);
        else if (densInt == 3) setMatrixDensity(MatrixDensity::Matrix64x64);
        return true;
    } else if (action == "label_src") {
        int src = extractIntField(cmdJson, "src");
        std::string lbl = extractStringField(cmdJson, "label");
        if (src >= 0) {
            setSourceLabel(static_cast<size_t>(src), lbl);
            return true;
        }
    } else if (action == "label_dst") {
        int dst = extractIntField(cmdJson, "dst");
        std::string lbl = extractStringField(cmdJson, "label");
        if (dst >= 0) {
            setDestLabel(static_cast<size_t>(dst), lbl);
            return true;
        }
    } else if (action == "panel_register") {
        std::string pid = extractStringField(cmdJson, "panelId");
        std::string ip = extractStringField(cmdJson, "ip");
        if (!pid.empty()) {
            registerVirtualPanel(pid, ip);
            return true;
        }
    } else if (action == "panel_unregister") {
        std::string pid = extractStringField(cmdJson, "panelId");
        if (!pid.empty()) {
            unregisterVirtualPanel(pid);
            return true;
        }
    } else if (action == "panel_ping") {
        std::string pid = extractStringField(cmdJson, "panelId");
        if (!pid.empty()) {
            registerVirtualPanel(pid, "");
            return true;
        }
    }

    return false;
}

} // namespace wbs::r6400