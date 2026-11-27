#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>
#include <chrono>
#include <atomic>
#include <random>
#include <sstream>
#include <iomanip>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#if defined(__linux__)
#   include <sys/syscall.h>
#   include <linux/futex.h>
#   include <climits>
#endif

namespace wbs::mxl {

// ============================================================================
// MXL Constants & ABI Definitions (DMF-MXL Compatible)
// ============================================================================

constexpr uint64_t kUndefinedIndex = UINT64_MAX;
constexpr const char* kFlowDirectorySuffix = ".mxl-flow";
constexpr const char* kFlowDefFileName    = "flow_def.json";
constexpr const char* kFlowDataFileName   = "data";
constexpr const char* kFlowChannelsName   = "channels";
constexpr const char* kFlowAccessFileName = "access";
constexpr const char* kDefaultDomainPath  = "/dev/shm/mxl";

enum MxlDataFormat : uint32_t {
    MXL_FORMAT_UNSPECIFIED = 0,
    MXL_FORMAT_VIDEO       = 1,
    MXL_FORMAT_AUDIO       = 2,
    MXL_FORMAT_DATA        = 3,
    MXL_FORMAT_EVENT       = 4
};

enum MxlPayloadLocation : uint32_t {
    MXL_PAYLOAD_HOST_MEMORY   = 0,
    MXL_PAYLOAD_DEVICE_MEMORY = 1
};

enum MxlStatus : int32_t {
    MXL_OK = 0,
    MXL_ERR_UNKNOWN = 1,
    MXL_ERR_FLOW_NOT_FOUND = 2,
    MXL_ERR_OUT_OF_RANGE_TOO_LATE = 3,
    MXL_ERR_OUT_OF_RANGE_TOO_EARLY = 4,
    MXL_ERR_INVALID_FLOW_READER = 5,
    MXL_ERR_INVALID_FLOW_WRITER = 6,
    MXL_ERR_TIMEOUT = 7,
    MXL_ERR_INVALID_ARG = 8,
    MXL_ERR_CONFLICT = 9,
    MXL_ERR_PERMISSION_DENIED = 10,
    MXL_ERR_FLOW_INVALID = 11
};

#pragma pack(push, 8)

struct MxlRational {
    int64_t numerator{ 48000 };
    int64_t denominator{ 1 };
};

struct MxlCommonFlowConfigInfo {
    uint8_t id[16]{ 0 };
    uint32_t format{ MXL_FORMAT_AUDIO };
    uint32_t flags{ 0 };
    MxlRational grainRate{ 48000, 1 };
    uint32_t maxCommitBatchSizeHint{ 256 };
    uint32_t maxSyncBatchSizeHint{ 256 };
    uint32_t payloadLocation{ MXL_PAYLOAD_HOST_MEMORY };
    int32_t deviceIndex{ -1 };
    uint8_t reserved[72]{ 0 };
};

struct MxlContinuousFlowConfigInfo {
    uint32_t channelCount{ 2 };
    uint32_t bufferLength{ 192000 }; // 4 seconds @ 48kHz
    uint8_t reserved[56]{ 0 };
};

struct MxlFlowConfigInfo {
    MxlCommonFlowConfigInfo common;
    union {
        MxlContinuousFlowConfigInfo continuous;
        uint8_t rawUnion[64];
    };
};

struct MxlFlowRuntimeInfo {
    uint64_t headIndex{ 0 };
    uint64_t lastWriteTime{ 0 };
    uint64_t lastReadTime{ 0 };
    uint8_t reserved[40]{ 0 };
};

struct MxlFlowInfo {
    uint32_t version{ 1 };
    uint32_t size{ 2048 };
    MxlFlowConfigInfo config;
    MxlFlowRuntimeInfo runtime;
    uint8_t reserved[1784]{ 0 };
};
static_assert(sizeof(MxlFlowInfo) == 2048, "MxlFlowInfo must be exactly 2048 bytes to match DMF-MXL ABI");

struct MxlFlowState {
    ino_t inode{ 0 };
    uint32_t syncCounter{ 0 };
};

struct MxlFlowShmHeader {
    MxlFlowInfo info;
    MxlFlowState state;
};

#pragma pack(pop)

// Zero-copy buffer slicing helper structures
struct MxlBufferSlice {
    const void* pointer{ nullptr };
    size_t size{ 0 };
};

struct MxlMutableBufferSlice {
    void* pointer{ nullptr };
    size_t size{ 0 };
};

struct MxlWrappedBufferSlice {
    MxlBufferSlice fragments[2];
};

struct MxlMutableWrappedBufferSlice {
    MxlMutableBufferSlice fragments[2];
};

struct MxlWrappedMultiBufferSlice {
    MxlWrappedBufferSlice base;
    size_t stride{ 0 };
    size_t count{ 0 };
};

struct MxlMutableWrappedMultiBufferSlice {
    MxlMutableWrappedBufferSlice base;
    size_t stride{ 0 };
    size_t count{ 0 };
};

// ============================================================================
// Futex IPC Synchronization Helpers (Linux Native)
// ============================================================================

inline int futexWait(const uint32_t* addr, uint32_t expectedVal, uint64_t timeoutNs) {
#if defined(__linux__)
    struct timespec ts;
    ts.tv_sec = static_cast<time_t>(timeoutNs / 1000000000ULL);
    ts.tv_nsec = static_cast<long>(timeoutNs % 1000000000ULL);
    return ::syscall(SYS_futex, addr, FUTEX_WAIT, expectedVal, &ts, nullptr, 0);
#else
    (void)addr; (void)expectedVal; (void)timeoutNs;
    std::this_thread::sleep_for(std::chrono::microseconds(100));
    return 0;
#endif
}

inline int futexWakeAll(const uint32_t* addr) {
#if defined(__linux__)
    return ::syscall(SYS_futex, addr, FUTEX_WAKE, INT_MAX, nullptr, nullptr, 0);
#else
    (void)addr;
    return 0;
#endif
}

inline int futexWakeOne(const uint32_t* addr) {
#if defined(__linux__)
    return ::syscall(SYS_futex, addr, FUTEX_WAKE, 1, nullptr, nullptr, 0);
#else
    (void)addr;
    return 0;
#endif
}

// ============================================================================
// Timing & Clock Helpers
// ============================================================================

inline uint64_t getMxlTimestampNs() {
    struct timespec ts{};
#if defined(CLOCK_TAI)
    if (::clock_gettime(CLOCK_TAI, &ts) == 0) {
        return static_cast<uint64_t>(ts.tv_sec) * 1000000000ULL + static_cast<uint64_t>(ts.tv_nsec);
    }
#endif
    ::clock_gettime(CLOCK_REALTIME, &ts);
    // Approximation of TAI = UTC + 37 leap seconds
    return (static_cast<uint64_t>(ts.tv_sec) + 37ULL) * 1000000000ULL + static_cast<uint64_t>(ts.tv_nsec);
}

inline uint64_t timestampToIndex(const MxlRational& rate, uint64_t timestampNs) {
    if (rate.denominator == 0 || rate.numerator == 0) return kUndefinedIndex;
    __int128_t num = rate.numerator;
    __int128_t den = rate.denominator;
    __int128_t ts  = timestampNs;
    return static_cast<uint64_t>((ts * num + 500000000 * den) / (1000000000 * den));
}

inline uint64_t indexToTimestamp(const MxlRational& rate, uint64_t index) {
    if (rate.denominator == 0 || rate.numerator == 0) return kUndefinedIndex;
    __int128_t num = rate.numerator;
    __int128_t den = rate.denominator;
    __int128_t idx = index;
    return static_cast<uint64_t>((idx * den * 1000000000 + num / 2) / num);
}

// ============================================================================
// UUID v4 String & Byte Array Utilities
// ============================================================================

inline std::string generateUuidV4() {
    static thread_local std::mt19937_64 gen(std::random_device{}());
    static thread_local std::uniform_int_distribution<uint64_t> dis;

    uint64_t w1 = dis(gen);
    uint64_t w2 = dis(gen);

    // Set UUID v4 variant and version
    w1 = (w1 & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL; // version 4
    w2 = (w2 & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL; // RFC 4122 variant

    char buf[37];
    std::snprintf(buf, sizeof(buf),
        "%08x-%04x-%04x-%02x%02x-%012lx",
        static_cast<uint32_t>((w1 >> 32) & 0xFFFFFFFF),
        static_cast<uint16_t>((w1 >> 16) & 0xFFFF),
        static_cast<uint16_t>(w1 & 0xFFFF),
        static_cast<uint8_t>((w2 >> 56) & 0xFF),
        static_cast<uint8_t>((w2 >> 48) & 0xFF),
        static_cast<uint64_t>(w2 & 0xFFFFFFFFFFFFULL)
    );
    return std::string(buf);
}

inline bool parseUuidBytes(const std::string& uuidStr, uint8_t out[16]) {
    if (uuidStr.size() != 36) return false;
    unsigned int b[16];
    int n = std::sscanf(uuidStr.c_str(),
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        &b[0], &b[1], &b[2], &b[3],
        &b[4], &b[5],
        &b[6], &b[7],
        &b[8], &b[9],
        &b[10], &b[11], &b[12], &b[13], &b[14], &b[15]);
    if (n != 16) return false;
    for (int i = 0; i < 16; ++i) {
        out[i] = static_cast<uint8_t>(b[i]);
    }
    return true;
}

inline std::string formatUuidBytes(const uint8_t in[16]) {
    char buf[37];
    std::snprintf(buf, sizeof(buf),
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        in[0], in[1], in[2], in[3],
        in[4], in[5],
        in[6], in[7],
        in[8], in[9],
        in[10], in[11], in[12], in[13], in[14], in[15]);
    return std::string(buf);
}

// ============================================================================
// Flow Descriptor JSON Model (NMOS IS-04 Compliant)
// ============================================================================

struct MxlFlowDescriptor {
    std::string id;
    std::string label;
    std::string description;
    std::string format{ "urn:x-nmos:format:audio" };
    std::string mediaType{ "audio/float32" };
    uint32_t sampleRate{ 48000 };
    uint32_t channelCount{ 2 };
    uint32_t bitDepth{ 32 };
    std::string groupTag{ "WBS-Audio:Main" };
    std::string sourceId;
    std::string deviceId;
    std::vector<std::string> parents;

    std::string toJson() const {
        std::ostringstream oss;
        oss << "{\n";
        oss << "  \"$copyright\": \"SPDX-FileCopyrightText: 2026 Ward-Beck Systems Preservation Society / DMF-MXL\",\n";
        oss << "  \"$license\": \"SPDX-License-Identifier: Apache-2.0\",\n";
        oss << "  \"id\": \"" << id << "\",\n";
        oss << "  \"label\": \"" << label << "\",\n";
        oss << "  \"description\": \"" << description << "\",\n";
        oss << "  \"format\": \"" << format << "\",\n";
        oss << "  \"media_type\": \"" << mediaType << "\",\n";
        oss << "  \"sample_rate\": {\n";
        oss << "    \"numerator\": " << sampleRate << ",\n";
        oss << "    \"denominator\": 1\n";
        oss << "  },\n";
        oss << "  \"channel_count\": " << channelCount << ",\n";
        oss << "  \"bit_depth\": " << bitDepth << ",\n";
        oss << "  \"tags\": {\n";
        oss << "    \"urn:x-nmos:tag:grouphint/v1.0\": [\"" << groupTag << "\"]\n";
        oss << "  },\n";
        oss << "  \"source_id\": \"" << (sourceId.empty() ? id : sourceId) << "\",\n";
        oss << "  \"device_id\": \"" << (deviceId.empty() ? id : deviceId) << "\",\n";
        oss << "  \"parents\": [";
        for (size_t i = 0; i < parents.size(); ++i) {
            oss << "\"" << parents[i] << "\"";
            if (i + 1 < parents.size()) oss << ", ";
        }
        oss << "]\n";
        oss << "}\n";
        return oss.str();
    }
};

} // namespace wbs::mxl
