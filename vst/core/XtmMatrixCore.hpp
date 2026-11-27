#pragma once
#include "BallisticsCore.hpp"
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <memory>

namespace wbs::xtm_matrix {

struct MeterUnit {
    uint32_t id{ 0 };
    std::string label;
    float x{ 0.0f };
    float y{ 0.0f };
    float width{ 104.0f };
    float height{ 68.0f };
    bool isSelected{ false };

    // Dynamic input channel routing (indices of VST input channels to sum)
    std::vector<uint32_t> assignedChannels; // e.g. {0} = Ch 1, {0, 1} = Ch 1+2 summed
    float trimDb{ 0.0f };
    engine::MeterMovementStyle ballisticsStyle{ engine::MeterMovementStyle::TraditionalSimpson };

    // DSP Ballistics
    engine::VuBallisticsFilter vuFilter;
    engine::PpmBallisticsEngine ppmFilter;
    float currentNorm{ 0.0f };
};

class XtmMatrixState {
public:
    explicit XtmMatrixState(size_t numMeters = 32) {
        initMeters(numMeters);
    }

    void initMeters(size_t count) {
        meters_.clear();
        meters_.resize(count);
        for (size_t i = 0; i < count; ++i) {
            meters_[i].id = static_cast<uint32_t>(i);
            char lbl[32];
            std::snprintf(lbl, sizeof(lbl), "M%02zu", i + 1);
            meters_[i].label = lbl;
            // Default 1:1 channel assignment
            meters_[i].assignedChannels = { static_cast<uint32_t>(i) };
            meters_[i].trimDb = 0.0f;
            meters_[i].ballisticsStyle = engine::MeterMovementStyle::TraditionalSimpson;
        }
        autoArrangeGrid(65.0f, 40.0f, 960.0f - 130.0f, 520.0f);
    }

    void prepare(double sampleRate) {
        sampleRate_ = sampleRate;
        for (auto& m : meters_) {
            m.vuFilter.prepare(sampleRate, m.ballisticsStyle);
            m.ppmFilter.prepare(sampleRate);
            m.ppmFilter.setMode(engine::PpmBallisticsMode::Type2_BBC);
        }
    }

    void reset() {
        for (auto& m : meters_) {
            m.vuFilter.reset();
            m.ppmFilter.reset();
            m.currentNorm = 0.0f;
        }
    }

    void processSampleBlock(const float* const* channelPointers, size_t numChannels, size_t numSamples) noexcept {
        if (numChannels == 0 || numSamples == 0 || !channelPointers) return;

        for (auto& m : meters_) {
            const float trimGain = std::pow(10.0f, m.trimDb / 20.0f);

            for (size_t s = 0; s < numSamples; ++s) {
                float sampleSum = 0.0f;

                if (m.assignedChannels.empty()) {
                    // Fallback to modulo mapping if no channel assigned
                    uint32_t c = m.id % static_cast<uint32_t>(numChannels);
                    if (channelPointers[c]) sampleSum = channelPointers[c][s];
                } else {
                    // Sum all assigned input channels ("adds accordingly")
                    for (uint32_t ch : m.assignedChannels) {
                        uint32_t mappedCh = ch % static_cast<uint32_t>(numChannels);
                        if (channelPointers[mappedCh]) {
                            sampleSum += channelPointers[mappedCh][s];
                        }
                    }
                }

                const float finalSample = sampleSum * trimGain;
                const float absVal = std::abs(finalSample);

                m.vuFilter.processSample(absVal);
                m.ppmFilter.processSample(absVal, 0.707f, 0.95f);
            }
        }
    }

    void updateMeters() noexcept {
        for (auto& m : meters_) {
            float rawLevel = (m.ballisticsStyle == engine::MeterMovementStyle::PpmPeak)
                ? m.ppmFilter.getCurrentPpm()
                : m.vuFilter.getCurrentVu();

            const float db = (rawLevel > 1e-5f) ? (20.0f * std::log10(rawLevel) + 20.0f) : -40.0f;
            m.currentNorm = std::clamp((db + 20.0f) / 23.0f, 0.0f, 1.0f);
        }
    }

    // Layout arrangement: Arranges all meters into an orderly grid
    void autoArrangeGrid(float startX, float startY, float totalW, float totalH) {
        const size_t count = meters_.size();
        if (count == 0) return;

        size_t cols = 8;
        if (count <= 16) cols = 4;
        else if (count <= 32) cols = 8;
        else cols = 8; // 8x8 = 64

        const size_t rows = (count + cols - 1) / cols;
        const float gapX = 8.0f;
        const float gapY = 8.0f;
        const float meterW = (totalW - (cols - 1) * gapX) / static_cast<float>(cols);
        const float meterH = (totalH - (rows - 1) * gapY) / static_cast<float>(rows);

        for (size_t i = 0; i < count; ++i) {
            size_t c = i % cols;
            size_t r = i / cols;
            meters_[i].x = startX + c * (meterW + gapX);
            meters_[i].y = startY + r * (meterH + gapY);
            meters_[i].width = meterW;
            meters_[i].height = meterH;
        }
    }

    // Hit Testing & Selection
    int findMeterAt(float x, float y) const {
        // Iterate backwards so top-most visually (last) gets hit first
        for (int i = static_cast<int>(meters_.size()) - 1; i >= 0; --i) {
            const auto& m = meters_[i];
            if (x >= m.x && x <= (m.x + m.width) && y >= m.y && y <= (m.y + m.height)) {
                return i;
            }
        }
        return -1;
    }

    void selectMeter(int index, bool toggle = false) {
        if (!toggle) {
            for (auto& m : meters_) m.isSelected = false;
        }
        if (index >= 0 && index < static_cast<int>(meters_.size())) {
            meters_[index].isSelected = toggle ? !meters_[index].isSelected : true;
            lastSelectedIdx_ = index;
        } else {
            lastSelectedIdx_ = -1;
        }
    }

    void selectAll() {
        for (auto& m : meters_) m.isSelected = true;
    }

    void deselectAll() {
        for (auto& m : meters_) m.isSelected = false;
        lastSelectedIdx_ = -1;
    }

    [[nodiscard]] int getSelectedMeterIndex() const noexcept {
        return lastSelectedIdx_;
    }

    // Drag and Drop Manipulation
    bool startDrag(int meterIdx, float mouseX, float mouseY) {
        if (meterIdx < 0 || meterIdx >= static_cast<int>(meters_.size())) {
            draggingMeter_ = -1;
            return false;
        }
        draggingMeter_ = meterIdx;
        dragOffsetX_ = mouseX - meters_[meterIdx].x;
        dragOffsetY_ = mouseY - meters_[meterIdx].y;
        return true;
    }

    void updateDrag(float mouseX, float mouseY, float canvasW, float canvasH) {
        if (draggingMeter_ < 0 || draggingMeter_ >= static_cast<int>(meters_.size())) return;
        auto& m = meters_[draggingMeter_];
        float nx = mouseX - dragOffsetX_;
        float ny = mouseY - dragOffsetY_;

        // Clamp to panel area
        nx = std::clamp(nx, 55.0f, canvasW - m.width - 55.0f);
        ny = std::clamp(ny, 36.0f, canvasH - m.height - 40.0f);
        m.x = nx;
        m.y = ny;
    }

    void endDrag() {
        draggingMeter_ = -1;
    }

    [[nodiscard]] int getDraggingMeterIndex() const noexcept {
        return draggingMeter_;
    }

    // Channel Assignment Mutators
    void addChannelToMeter(int meterIdx, uint32_t channelIdx) {
        if (meterIdx < 0 || meterIdx >= static_cast<int>(meters_.size())) return;
        auto& list = meters_[meterIdx].assignedChannels;
        if (std::find(list.begin(), list.end(), channelIdx) == list.end()) {
            list.push_back(channelIdx);
            std::sort(list.begin(), list.end());
        }
    }

    void removeChannelFromMeter(int meterIdx, uint32_t channelIdx) {
        if (meterIdx < 0 || meterIdx >= static_cast<int>(meters_.size())) return;
        auto& list = meters_[meterIdx].assignedChannels;
        auto it = std::find(list.begin(), list.end(), channelIdx);
        if (it != list.end()) {
            list.erase(it);
        }
    }

    void clearMeterChannels(int meterIdx) {
        if (meterIdx < 0 || meterIdx >= static_cast<int>(meters_.size())) return;
        meters_[meterIdx].assignedChannels.clear();
    }

    void setMeterChannels(int meterIdx, const std::vector<uint32_t>& channels) {
        if (meterIdx < 0 || meterIdx >= static_cast<int>(meters_.size())) return;
        meters_[meterIdx].assignedChannels = channels;
    }

    void setMeterTrimDb(int meterIdx, float db) {
        if (meterIdx < 0 || meterIdx >= static_cast<int>(meters_.size())) return;
        meters_[meterIdx].trimDb = std::clamp(db, -24.0f, +24.0f);
    }

    void setMeterBallisticsStyle(int meterIdx, engine::MeterMovementStyle style) {
        if (meterIdx < 0 || meterIdx >= static_cast<int>(meters_.size())) return;
        meters_[meterIdx].ballisticsStyle = style;
        meters_[meterIdx].vuFilter.setStyle(style);
    }

    void setAllBallisticsStyle(engine::MeterMovementStyle style) {
        for (auto& m : meters_) {
            m.ballisticsStyle = style;
            m.vuFilter.setStyle(style);
        }
    }

    [[nodiscard]] size_t getMeterCount() const noexcept { return meters_.size(); }
    [[nodiscard]] std::vector<MeterUnit>& getMeters() noexcept { return meters_; }
    [[nodiscard]] const std::vector<MeterUnit>& getMeters() const noexcept { return meters_; }

private:
    std::vector<MeterUnit> meters_;
    int lastSelectedIdx_{ -1 };
    int draggingMeter_{ -1 };
    float dragOffsetX_{ 0.0f };
    float dragOffsetY_{ 0.0f };
    double sampleRate_{ 48000.0 };
};

} // namespace wbs::xtm_matrix
