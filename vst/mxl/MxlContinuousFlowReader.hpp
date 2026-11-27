#pragma once

#include "MxlFlowTypes.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <cstring>
#include <sys/mman.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>

namespace wbs::mxl {

class MxlContinuousFlowReader {
public:
    MxlContinuousFlowReader() = default;

    ~MxlContinuousFlowReader() {
        close();
    }

    MxlContinuousFlowReader(const MxlContinuousFlowReader&) = delete;
    MxlContinuousFlowReader& operator=(const MxlContinuousFlowReader&) = delete;

    MxlContinuousFlowReader(MxlContinuousFlowReader&& other) noexcept {
        *this = std::move(other);
    }

    MxlContinuousFlowReader& operator=(MxlContinuousFlowReader&& other) noexcept {
        if (this != &other) {
            close();
            domain_ = std::move(other.domain_);
            flowId_ = std::move(other.flowId_);
            flowDir_ = std::move(other.flowDir_);
            dataFd_ = other.dataFd_; other.dataFd_ = -1;
            channelsFd_ = other.channelsFd_; other.channelsFd_ = -1;
            header_ = other.header_; other.header_ = nullptr;
            headerMapSize_ = other.headerMapSize_; other.headerMapSize_ = 0;
            channelData_ = other.channelData_; other.channelData_ = nullptr;
            channelMapSize_ = other.channelMapSize_; other.channelMapSize_ = 0;
            channelCount_ = other.channelCount_;
            bufferLength_ = other.bufferLength_;
            sampleRate_ = other.sampleRate_;
            mappedInode_ = other.mappedInode_;
            isConnected_ = other.isConnected_;
        }
        return *this;
    }

    bool connect(const std::string& domain, const std::string& flowId) {
        close();
        domain_ = domain;
        flowId_ = flowId;
        flowDir_ = std::filesystem::path(domain_) / (flowId_ + kFlowDirectorySuffix);

        std::error_code ec;
        if (!std::filesystem::exists(flowDir_, ec) || !std::filesystem::is_directory(flowDir_, ec)) {
            std::cerr << "❌ MXL flow directory does not exist: " << flowDir_ << "\n";
            return false;
        }

        // 1. Map data file in read-only mode
        const auto dataFile = flowDir_ / kFlowDataFileName;
        dataFd_ = ::open(dataFile.c_str(), O_RDONLY);
        if (dataFd_ < 0) {
            std::cerr << "❌ Failed to open MXL flow data file: " << dataFile << "\n";
            close();
            return false;
        }

        struct stat st{};
        if (::fstat(dataFd_, &st) != 0 || st.st_size < static_cast<off_t>(sizeof(MxlFlowInfo))) {
            std::cerr << "❌ Invalid MXL flow data file size: " << dataFile << "\n";
            close();
            return false;
        }
        mappedInode_ = st.st_ino;
        headerMapSize_ = sizeof(MxlFlowShmHeader);

        void* mappedHeader = ::mmap(nullptr, headerMapSize_, PROT_READ, MAP_SHARED, dataFd_, 0);
        if (mappedHeader == MAP_FAILED) {
            std::cerr << "❌ Failed to mmap MXL flow data file\n";
            close();
            return false;
        }
        header_ = static_cast<const MxlFlowShmHeader*>(mappedHeader);

        if (header_->info.version != 1 || header_->info.config.common.format != MXL_FORMAT_AUDIO) {
            std::cerr << "❌ Unsupported MXL flow format (expected Audio v1)\n";
            close();
            return false;
        }

        channelCount_ = header_->info.config.continuous.channelCount;
        bufferLength_ = header_->info.config.continuous.bufferLength;
        sampleRate_   = static_cast<uint32_t>(header_->info.config.common.grainRate.numerator);

        // 2. Map channels file in read-only mode
        const auto channelsFile = flowDir_ / kFlowChannelsName;
        channelsFd_ = ::open(channelsFile.c_str(), O_RDONLY);
        if (channelsFd_ < 0) {
            std::cerr << "❌ Failed to open MXL channels file: " << channelsFile << "\n";
            close();
            return false;
        }

        channelMapSize_ = channelCount_ * bufferLength_ * sizeof(float);
        void* mappedChannels = ::mmap(nullptr, channelMapSize_, PROT_READ, MAP_SHARED, channelsFd_, 0);
        if (mappedChannels == MAP_FAILED) {
            std::cerr << "❌ Failed to mmap MXL channels file\n";
            close();
            return false;
        }
        channelData_ = static_cast<const float*>(mappedChannels);

        // 3. Touch access file to notify publisher of reader presence
        const auto accessFile = flowDir_ / kFlowAccessFileName;
        int accFd = ::open(accessFile.c_str(), O_WRONLY | O_CREAT, 0666);
        if (accFd >= 0) ::close(accFd);

        isConnected_ = true;
        return true;
    }

    void close() {
        if (header_ && headerMapSize_ > 0) {
            ::munmap(const_cast<void*>(static_cast<const void*>(header_)), headerMapSize_);
            header_ = nullptr;
            headerMapSize_ = 0;
        }
        if (channelData_ && channelMapSize_ > 0) {
            ::munmap(const_cast<void*>(static_cast<const void*>(channelData_)), channelMapSize_);
            channelData_ = nullptr;
            channelMapSize_ = 0;
        }
        if (dataFd_ >= 0) {
            ::close(dataFd_);
            dataFd_ = -1;
        }
        if (channelsFd_ >= 0) {
            ::close(channelsFd_);
            channelsFd_ = -1;
        }
        isConnected_ = false;
    }

    [[nodiscard]] bool isConnected() const noexcept { return isConnected_; }
    const std::string& getFlowId() const noexcept { return flowId_; }
    uint32_t getChannelCount() const noexcept { return channelCount_; }
    uint32_t getSampleRate() const noexcept { return sampleRate_; }
    uint32_t getBufferLength() const noexcept { return bufferLength_; }

    uint64_t getHeadIndex() const noexcept {
        if (!header_) return kUndefinedIndex;
        return header_->info.runtime.headIndex;
    }

    bool isFlowValid() const {
        if (!isConnected_ || !header_) return false;
        const auto dataFile = flowDir_ / kFlowDataFileName;
        struct stat st{};
        if (::stat(dataFile.c_str(), &st) != 0) return false;
        return (st.st_ino == mappedInode_);
    }

    MxlStatus getSamplesNonBlocking(uint64_t index, size_t count, MxlWrappedMultiBufferSlice& payloadBuffersSlices) const {
        if (!isConnected_ || !header_ || !channelData_) return MXL_ERR_UNKNOWN;

        const uint64_t headIndex = header_->info.runtime.headIndex;
        if (index > headIndex) {
            return MXL_ERR_OUT_OF_RANGE_TOO_EARLY;
        }

        const uint64_t minIndex = (headIndex >= (bufferLength_ / 2)) ? (headIndex - (bufferLength_ / 2)) : 0ULL;
        if (index < minIndex || (index - minIndex) < count) {
            return MXL_ERR_OUT_OF_RANGE_TOO_LATE;
        }

        const size_t startOffset = (index + bufferLength_ - count) % bufferLength_;
        const size_t endOffset   = (index % bufferLength_);
        const size_t firstLength = (startOffset < endOffset) ? count : bufferLength_ - startOffset;
        const size_t secondLength = count - firstLength;

        const size_t sampleWordSize = sizeof(float);
        const uint8_t* basePtr = reinterpret_cast<const uint8_t*>(channelData_);

        payloadBuffersSlices.base.fragments[0].pointer = basePtr + sampleWordSize * startOffset;
        payloadBuffersSlices.base.fragments[0].size    = sampleWordSize * firstLength;

        payloadBuffersSlices.base.fragments[1].pointer = basePtr;
        payloadBuffersSlices.base.fragments[1].size    = sampleWordSize * secondLength;

        payloadBuffersSlices.stride = sampleWordSize * bufferLength_;
        payloadBuffersSlices.count  = channelCount_;

        return MXL_OK;
    }

    MxlStatus getSamples(uint64_t index, size_t count, uint64_t timeoutNs, MxlWrappedMultiBufferSlice& payloadBuffersSlices) const {
        if (!isConnected_ || !header_) return MXL_ERR_UNKNOWN;

        const uint64_t startNs = getMxlTimestampNs();
        while (true) {
            uint32_t currentCounter = __atomic_load_n(&header_->state.syncCounter, __ATOMIC_ACQUIRE);
            MxlStatus status = getSamplesNonBlocking(index, count, payloadBuffersSlices);
            if (status != MXL_ERR_OUT_OF_RANGE_TOO_EARLY) {
                return status;
            }

            const uint64_t nowNs = getMxlTimestampNs();
            if (nowNs - startNs >= timeoutNs) {
                return MXL_ERR_TIMEOUT;
            }

            uint64_t remainingNs = timeoutNs - (nowNs - startNs);
            futexWait(&header_->state.syncCounter, currentCounter, remainingNs);
        }
    }

    // High-level audio reading: Planar float pointers
    MxlStatus readAudioPlanar(uint64_t index, float* const* channelPtrs, size_t frames, uint64_t timeoutNs) {
        if (!channelPtrs || frames == 0) return MXL_ERR_INVALID_ARG;

        MxlWrappedMultiBufferSlice slices{};
        MxlStatus status = getSamples(index, frames, timeoutNs, slices);
        if (status != MXL_OK) return status;

        const size_t firstFrames  = slices.base.fragments[0].size / sizeof(float);
        const size_t secondFrames = slices.base.fragments[1].size / sizeof(float);

        for (size_t ch = 0; ch < channelCount_; ++ch) {
            float* dst = channelPtrs[ch];
            if (!dst) continue;

            const float* src1 = reinterpret_cast<const float*>(static_cast<const uint8_t*>(slices.base.fragments[0].pointer) + ch * slices.stride);
            std::memcpy(dst, src1, firstFrames * sizeof(float));

            if (secondFrames > 0) {
                const float* src2 = reinterpret_cast<const float*>(static_cast<const uint8_t*>(slices.base.fragments[1].pointer) + ch * slices.stride);
                std::memcpy(dst + firstFrames, src2, secondFrames * sizeof(float));
            }
        }

        return MXL_OK;
    }

    // High-level audio reading: Interleaved float pointer
    MxlStatus readAudioInterleaved(uint64_t index, float* interleaved, size_t frames, size_t channels, uint64_t timeoutNs) {
        if (!interleaved || frames == 0) return MXL_ERR_INVALID_ARG;

        MxlWrappedMultiBufferSlice slices{};
        MxlStatus status = getSamples(index, frames, timeoutNs, slices);
        if (status != MXL_OK) return status;

        const size_t firstFrames  = slices.base.fragments[0].size / sizeof(float);
        const size_t secondFrames = slices.base.fragments[1].size / sizeof(float);
        const size_t numCh = std::min(channelCount_, static_cast<uint32_t>(channels));

        for (size_t ch = 0; ch < numCh; ++ch) {
            const float* src1 = reinterpret_cast<const float*>(static_cast<const uint8_t*>(slices.base.fragments[0].pointer) + ch * slices.stride);
            for (size_t f = 0; f < firstFrames; ++f) {
                interleaved[f * channels + ch] = src1[f];
            }

            if (secondFrames > 0) {
                const float* src2 = reinterpret_cast<const float*>(static_cast<const uint8_t*>(slices.base.fragments[1].pointer) + ch * slices.stride);
                for (size_t f = 0; f < secondFrames; ++f) {
                    interleaved[(firstFrames + f) * channels + ch] = src2[f];
                }
            }
        }

        return MXL_OK;
    }

private:
    std::string domain_;
    std::string flowId_;
    std::filesystem::path flowDir_;

    int dataFd_{ -1 };
    int channelsFd_{ -1 };
    const MxlFlowShmHeader* header_{ nullptr };
    size_t headerMapSize_{ 0 };
    const float* channelData_{ nullptr };
    size_t channelMapSize_{ 0 };

    uint32_t channelCount_{ 2 };
    uint32_t bufferLength_{ 192000 };
    uint32_t sampleRate_{ 48000 };
    ino_t mappedInode_{ 0 };
    bool isConnected_{ false };
};

} // namespace wbs::mxl
