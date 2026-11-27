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

class MxlContinuousFlowWriter {
public:
    MxlContinuousFlowWriter() = default;

    ~MxlContinuousFlowWriter() {
        close();
    }

    MxlContinuousFlowWriter(const MxlContinuousFlowWriter&) = delete;
    MxlContinuousFlowWriter& operator=(const MxlContinuousFlowWriter&) = delete;

    MxlContinuousFlowWriter(MxlContinuousFlowWriter&& other) noexcept {
        *this = std::move(other);
    }

    MxlContinuousFlowWriter& operator=(MxlContinuousFlowWriter&& other) noexcept {
        if (this != &other) {
            close();
            domain_ = std::move(other.domain_);
            descriptor_ = std::move(other.descriptor_);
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
            currentIndex_ = other.currentIndex_;
            currentCount_ = other.currentCount_;
            lastCommittedIndex_ = other.lastCommittedIndex_;
            syncBatchSize_ = other.syncBatchSize_;
            isInitialized_ = other.isInitialized_;
        }
        return *this;
    }

    bool init(const std::string& domain,
              const MxlFlowDescriptor& desc,
              uint32_t bufferLength = 192000)
    {
        close();
        domain_ = domain;
        descriptor_ = desc;
        channelCount_ = desc.channelCount > 0 ? desc.channelCount : 2;
        sampleRate_ = desc.sampleRate > 0 ? desc.sampleRate : 48000;
        bufferLength_ = bufferLength > 0 ? bufferLength : 192000;

        if (descriptor_.id.empty()) {
            descriptor_.id = generateUuidV4();
        }

        std::error_code ec;
        flowDir_ = std::filesystem::path(domain_) / (descriptor_.id + kFlowDirectorySuffix);
        std::filesystem::create_directories(flowDir_, ec);
        if (ec) {
            std::cerr << "❌ Failed to create flow directory: " << flowDir_ << " (" << ec.message() << ")\n";
            return false;
        }

        // 1. Write flow_def.json
        const auto defFile = flowDir_ / kFlowDefFileName;
        std::ofstream ofs(defFile);
        if (ofs.is_open()) {
            ofs << descriptor_.toJson();
            ofs.close();
        } else {
            std::cerr << "❌ Failed to write flow_def.json to " << defFile << "\n";
            return false;
        }

        // 2. Create and map data file
        const auto dataFile = flowDir_ / kFlowDataFileName;
        dataFd_ = ::open(dataFile.c_str(), O_RDWR | O_CREAT, 0666);
        if (dataFd_ < 0) {
            std::cerr << "❌ Failed to create data file: " << dataFile << "\n";
            close();
            return false;
        }

        // Acquire shared advisory lock to advertise active status to the domain
        if (::flock(dataFd_, LOCK_SH | LOCK_NB) != 0) {
            std::cerr << "⚠️ Failed to acquire shared advisory lock on " << dataFile << "\n";
        }

        headerMapSize_ = sizeof(MxlFlowShmHeader);
        if (::ftruncate(dataFd_, static_cast<off_t>(headerMapSize_)) != 0) {
            std::cerr << "❌ Failed to truncate data file\n";
            close();
            return false;
        }

        void* mappedHeader = ::mmap(nullptr, headerMapSize_, PROT_READ | PROT_WRITE, MAP_SHARED, dataFd_, 0);
        if (mappedHeader == MAP_FAILED) {
            std::cerr << "❌ Failed to mmap data file\n";
            close();
            return false;
        }
        header_ = static_cast<MxlFlowShmHeader*>(mappedHeader);
        *header_ = MxlFlowShmHeader{};

        // Initialize header
        header_->info.version = 1;
        header_->info.size = sizeof(MxlFlowInfo);
        parseUuidBytes(descriptor_.id, header_->info.config.common.id);
        header_->info.config.common.format = MXL_FORMAT_AUDIO;
        header_->info.config.common.grainRate.numerator = sampleRate_;
        header_->info.config.common.grainRate.denominator = 1;
        header_->info.config.common.maxCommitBatchSizeHint = 256;
        header_->info.config.common.maxSyncBatchSizeHint = 256;
        header_->info.config.common.payloadLocation = MXL_PAYLOAD_HOST_MEMORY;
        header_->info.config.common.deviceIndex = -1;
        header_->info.config.continuous.channelCount = channelCount_;
        header_->info.config.continuous.bufferLength = bufferLength_;

        struct stat st{};
        if (::fstat(dataFd_, &st) == 0) {
            header_->state.inode = st.st_ino;
        }
        header_->state.syncCounter = 0;

        // 3. Create and map channels data file
        const auto channelsFile = flowDir_ / kFlowChannelsName;
        channelsFd_ = ::open(channelsFile.c_str(), O_RDWR | O_CREAT, 0666);
        if (channelsFd_ < 0) {
            std::cerr << "❌ Failed to create channels file: " << channelsFile << "\n";
            close();
            return false;
        }

        channelMapSize_ = channelCount_ * bufferLength_ * sizeof(float);
        if (::ftruncate(channelsFd_, static_cast<off_t>(channelMapSize_)) != 0) {
            std::cerr << "❌ Failed to truncate channels file\n";
            close();
            return false;
        }

        void* mappedChannels = ::mmap(nullptr, channelMapSize_, PROT_READ | PROT_WRITE, MAP_SHARED, channelsFd_, 0);
        if (mappedChannels == MAP_FAILED) {
            std::cerr << "❌ Failed to mmap channels file\n";
            close();
            return false;
        }
        channelData_ = static_cast<float*>(mappedChannels);
        std::memset(channelData_, 0, channelMapSize_);

        // 4. Touch access file
        const auto accessFile = flowDir_ / kFlowAccessFileName;
        int accFd = ::open(accessFile.c_str(), O_WRONLY | O_CREAT, 0666);
        if (accFd >= 0) ::close(accFd);

        isInitialized_ = true;
        return true;
    }

    void close() {
        if (header_ && headerMapSize_ > 0) {
            ::munmap(header_, headerMapSize_);
            header_ = nullptr;
            headerMapSize_ = 0;
        }
        if (channelData_ && channelMapSize_ > 0) {
            ::munmap(channelData_, channelMapSize_);
            channelData_ = nullptr;
            channelMapSize_ = 0;
        }
        if (dataFd_ >= 0) {
            ::flock(dataFd_, LOCK_UN);
            ::close(dataFd_);
            dataFd_ = -1;
        }
        if (channelsFd_ >= 0) {
            ::close(channelsFd_);
            channelsFd_ = -1;
        }
        isInitialized_ = false;
    }

    [[nodiscard]] bool isInitialized() const noexcept { return isInitialized_; }
    const std::string& getFlowId() const noexcept { return descriptor_.id; }
    uint32_t getChannelCount() const noexcept { return channelCount_; }
    uint32_t getSampleRate() const noexcept { return sampleRate_; }
    uint32_t getBufferLength() const noexcept { return bufferLength_; }
    uint64_t getLastCommittedIndex() const noexcept { return lastCommittedIndex_; }

    MxlStatus openSamples(uint64_t index, size_t count, MxlMutableWrappedMultiBufferSlice& payloadBufferSlices) {
        if (!isInitialized_ || !header_ || !channelData_) return MXL_ERR_UNKNOWN;
        if (count > (bufferLength_ / 2)) return MXL_ERR_INVALID_ARG;
        if (index < count) return MXL_ERR_INVALID_ARG;

        const uint64_t writeStartIndex = index - count;
        if (lastCommittedIndex_ != kUndefinedIndex) {
            if (index <= lastCommittedIndex_ || writeStartIndex < lastCommittedIndex_) {
                return MXL_ERR_INVALID_ARG;
            }
        }

        const size_t startOffset = (index + bufferLength_ - count) % bufferLength_;
        const size_t endOffset   = (index % bufferLength_);
        const size_t firstLength = (startOffset < endOffset) ? count : bufferLength_ - startOffset;
        const size_t secondLength = count - firstLength;

        const size_t sampleWordSize = sizeof(float);
        uint8_t* basePtr = reinterpret_cast<uint8_t*>(channelData_);

        payloadBufferSlices.base.fragments[0].pointer = basePtr + sampleWordSize * startOffset;
        payloadBufferSlices.base.fragments[0].size    = sampleWordSize * firstLength;

        payloadBufferSlices.base.fragments[1].pointer = basePtr;
        payloadBufferSlices.base.fragments[1].size    = sampleWordSize * secondLength;

        payloadBufferSlices.stride = sampleWordSize * bufferLength_;
        payloadBufferSlices.count  = channelCount_;

        currentIndex_ = index;
        currentCount_ = count;
        return MXL_OK;
    }

    MxlStatus commitSamples() {
        if (!isInitialized_ || !header_) {
            currentIndex_ = kUndefinedIndex;
            return MXL_ERR_UNKNOWN;
        }
        if (currentIndex_ == kUndefinedIndex) {
            return MXL_ERR_INVALID_ARG;
        }

        header_->info.runtime.headIndex = currentIndex_;
        header_->info.runtime.lastWriteTime = getMxlTimestampNs();
        lastCommittedIndex_ = currentIndex_;
        currentIndex_ = kUndefinedIndex;
        currentCount_ = 0;

        // Advance synchronization futex counter and wake waiting readers
        __atomic_fetch_add(&header_->state.syncCounter, 1, __ATOMIC_RELEASE);
        futexWakeAll(&header_->state.syncCounter);

        return MXL_OK;
    }

    // High-level audio writing: Planar float pointers
    MxlStatus writeAudioPlanar(uint64_t index, const float* const* channelPtrs, size_t frames) {
        if (!channelPtrs || frames == 0) return MXL_ERR_INVALID_ARG;

        MxlMutableWrappedMultiBufferSlice slices{};
        MxlStatus status = openSamples(index, frames, slices);
        if (status != MXL_OK) return status;

        const size_t firstFrames  = slices.base.fragments[0].size / sizeof(float);
        const size_t secondFrames = slices.base.fragments[1].size / sizeof(float);

        for (size_t ch = 0; ch < channelCount_; ++ch) {
            const float* src = channelPtrs[ch];
            if (!src) continue;

            float* dst1 = reinterpret_cast<float*>(static_cast<uint8_t*>(slices.base.fragments[0].pointer) + ch * slices.stride);
            std::memcpy(dst1, src, firstFrames * sizeof(float));

            if (secondFrames > 0) {
                float* dst2 = reinterpret_cast<float*>(static_cast<uint8_t*>(slices.base.fragments[1].pointer) + ch * slices.stride);
                std::memcpy(dst2, src + firstFrames, secondFrames * sizeof(float));
            }
        }

        return commitSamples();
    }

    // High-level audio writing: Interleaved float pointer
    MxlStatus writeAudioInterleaved(uint64_t index, const float* interleaved, size_t frames, size_t channels) {
        if (!interleaved || frames == 0) return MXL_ERR_INVALID_ARG;

        MxlMutableWrappedMultiBufferSlice slices{};
        MxlStatus status = openSamples(index, frames, slices);
        if (status != MXL_OK) return status;

        const size_t firstFrames  = slices.base.fragments[0].size / sizeof(float);
        const size_t secondFrames = slices.base.fragments[1].size / sizeof(float);
        const size_t numCh = std::min(channelCount_, static_cast<uint32_t>(channels));

        for (size_t ch = 0; ch < numCh; ++ch) {
            float* dst1 = reinterpret_cast<float*>(static_cast<uint8_t*>(slices.base.fragments[0].pointer) + ch * slices.stride);
            for (size_t f = 0; f < firstFrames; ++f) {
                dst1[f] = interleaved[f * channels + ch];
            }

            if (secondFrames > 0) {
                float* dst2 = reinterpret_cast<float*>(static_cast<uint8_t*>(slices.base.fragments[1].pointer) + ch * slices.stride);
                for (size_t f = 0; f < secondFrames; ++f) {
                    dst2[f] = interleaved[(firstFrames + f) * channels + ch];
                }
            }
        }

        return commitSamples();
    }

private:
    std::string domain_;
    MxlFlowDescriptor descriptor_;
    std::filesystem::path flowDir_;

    int dataFd_{ -1 };
    int channelsFd_{ -1 };
    MxlFlowShmHeader* header_{ nullptr };
    size_t headerMapSize_{ 0 };
    float* channelData_{ nullptr };
    size_t channelMapSize_{ 0 };

    uint32_t channelCount_{ 2 };
    uint32_t bufferLength_{ 192000 };
    uint32_t sampleRate_{ 48000 };

    uint64_t currentIndex_{ kUndefinedIndex };
    size_t currentCount_{ 0 };
    uint64_t lastCommittedIndex_{ kUndefinedIndex };
    uint32_t syncBatchSize_{ 256 };
    bool isInitialized_{ false };
};

} // namespace wbs::mxl
