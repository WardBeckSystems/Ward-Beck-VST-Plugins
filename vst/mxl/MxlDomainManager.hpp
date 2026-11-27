#pragma once

#include "MxlFlowTypes.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <memory>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>

namespace wbs::mxl {

struct MxlDiscoveredFlow {
    std::string flowId;
    std::filesystem::path flowPath;
    MxlFlowDescriptor descriptor;
    bool isActive{ false };
    bool isAudio{ false };
    uint64_t headIndex{ 0 };
    uint64_t lastWriteTime{ 0 };
    uint64_t lastReadTime{ 0 };
    uint32_t channelCount{ 0 };
    uint32_t sampleRate{ 0 };
    uint32_t bufferLength{ 0 };
};

class MxlDomainManager {
public:
    explicit MxlDomainManager(const std::string& domainPath = kDefaultDomainPath)
        : domainPath_(domainPath)
    {
        ensureDomainDirectory();
    }

    const std::filesystem::path& getDomainPath() const noexcept {
        return domainPath_;
    }

    bool ensureDomainDirectory() {
        std::error_code ec;
        if (!std::filesystem::exists(domainPath_, ec)) {
            if (!std::filesystem::create_directories(domainPath_, ec)) {
                // If /dev/shm/mxl cannot be created (e.g. permission), fallback to /tmp/mxl
                if (domainPath_ == kDefaultDomainPath) {
                    domainPath_ = "/tmp/mxl";
                    std::filesystem::create_directories(domainPath_, ec);
                }
            }
        }
        return std::filesystem::exists(domainPath_);
    }

    std::filesystem::path getFlowPath(const std::string& flowId) const {
        return domainPath_ / (flowId + kFlowDirectorySuffix);
    }

    std::vector<MxlDiscoveredFlow> discoverFlows() {
        std::vector<MxlDiscoveredFlow> flows;
        std::error_code ec;

        if (!std::filesystem::exists(domainPath_, ec) || !std::filesystem::is_directory(domainPath_, ec)) {
            return flows;
        }

        for (const auto& entry : std::filesystem::directory_iterator(domainPath_, ec)) {
            if (!entry.is_directory(ec)) continue;

            const std::string filename = entry.path().filename().string();
            if (filename.size() <= std::string(kFlowDirectorySuffix).size()) continue;

            if (filename.ends_with(kFlowDirectorySuffix)) {
                std::string flowId = filename.substr(0, filename.size() - std::string(kFlowDirectorySuffix).size());
                MxlDiscoveredFlow flow = inspectFlow(entry.path(), flowId);
                flows.push_back(std::move(flow));
            }
        }

        std::sort(flows.begin(), flows.end(), [](const MxlDiscoveredFlow& a, const MxlDiscoveredFlow& b) {
            return a.descriptor.label < b.descriptor.label;
        });

        return flows;
    }

    std::vector<MxlDiscoveredFlow> discoverAudioFlows() {
        auto all = discoverFlows();
        std::vector<MxlDiscoveredFlow> audioOnly;
        for (auto& f : all) {
            if (f.isAudio) {
                audioOnly.push_back(std::move(f));
            }
        }
        return audioOnly;
    }

    MxlDiscoveredFlow inspectFlow(const std::filesystem::path& flowDir, const std::string& flowId) {
        MxlDiscoveredFlow flow;
        flow.flowId = flowId;
        flow.flowPath = flowDir;

        // 1. Read and parse flow_def.json
        const auto defFile = flowDir / kFlowDefFileName;
        if (std::filesystem::exists(defFile)) {
            parseFlowDef(defFile, flow.descriptor);
            flow.isAudio = (flow.descriptor.format.find("audio") != std::string::npos) ||
                           (flow.descriptor.mediaType.find("audio") != std::string::npos);
            flow.channelCount = flow.descriptor.channelCount;
            flow.sampleRate = flow.descriptor.sampleRate;
        }

        // 2. Inspect binary header file "data"
        const auto dataFile = flowDir / kFlowDataFileName;
        if (std::filesystem::exists(dataFile)) {
            int fd = ::open(dataFile.c_str(), O_RDONLY);
            if (fd >= 0) {
                // Check shared advisory lock to see if a writer is active
                if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
                    // Lock is held by writer -> Flow is ACTIVE
                    flow.isActive = true;
                } else {
                    // Lock could be acquired, writer has disconnected or crashed
                    ::flock(fd, LOCK_UN);
                    flow.isActive = false;
                }

                MxlFlowShmHeader hdr{};
                if (::read(fd, &hdr, sizeof(hdr)) >= static_cast<ssize_t>(sizeof(MxlFlowInfo))) {
                    if (hdr.info.version == 1) {
                        flow.headIndex = hdr.info.runtime.headIndex;
                        flow.lastWriteTime = hdr.info.runtime.lastWriteTime;
                        flow.lastReadTime = hdr.info.runtime.lastReadTime;
                        if (hdr.info.config.common.format == MXL_FORMAT_AUDIO) {
                            flow.isAudio = true;
                            flow.channelCount = hdr.info.config.continuous.channelCount;
                            flow.bufferLength = hdr.info.config.continuous.bufferLength;
                            flow.sampleRate = static_cast<uint32_t>(hdr.info.config.common.grainRate.numerator);
                        }
                    }
                }
                ::close(fd);
            }
        }

        return flow;
    }

    bool garbageCollectDeadFlows() {
        std::error_code ec;
        if (!std::filesystem::exists(domainPath_, ec)) return false;

        bool removedAny = false;
        for (const auto& entry : std::filesystem::directory_iterator(domainPath_, ec)) {
            if (!entry.is_directory(ec)) continue;
            const std::string filename = entry.path().filename().string();
            if (filename.ends_with(kFlowDirectorySuffix)) {
                const auto dataFile = entry.path() / kFlowDataFileName;
                if (std::filesystem::exists(dataFile)) {
                    int fd = ::open(dataFile.c_str(), O_RDWR);
                    if (fd >= 0) {
                        // If we can acquire an exclusive lock, no writers or readers are using it
                        if (::flock(fd, LOCK_EX | LOCK_NB) == 0) {
                            ::flock(fd, LOCK_UN);
                            ::close(fd);
                            std::filesystem::remove_all(entry.path(), ec);
                            removedAny = true;
                            continue;
                        }
                        ::close(fd);
                    }
                }
            }
        }
        return removedAny;
    }

private:
    void parseFlowDef(const std::filesystem::path& path, MxlFlowDescriptor& desc) {
        std::ifstream file(path);
        if (!file.is_open()) return;

        std::string line;
        while (std::getline(file, line)) {
            auto extractStr = [&](const std::string& key) -> std::string {
                auto pos = line.find("\"" + key + "\"");
                if (pos != std::string::npos) {
                    auto colon = line.find(':', pos);
                    if (colon != std::string::npos) {
                        auto q1 = line.find('"', colon);
                        if (q1 != std::string::npos) {
                            auto q2 = line.find('"', q1 + 1);
                            if (q2 != std::string::npos) {
                                return line.substr(q1 + 1, q2 - q1 - 1);
                            }
                        }
                    }
                }
                return "";
            };

            auto extractNum = [&](const std::string& key) -> int64_t {
                auto pos = line.find("\"" + key + "\"");
                if (pos != std::string::npos) {
                    auto colon = line.find(':', pos);
                    if (colon != std::string::npos) {
                        try {
                            size_t p = colon + 1;
                            while (p < line.size() && (line[p] == ' ' || line[p] == '\t')) p++;
                            return std::stoll(line.substr(p));
                        } catch (...) {}
                    }
                }
                return -1;
            };

            std::string val;
            if (!(val = extractStr("id")).empty()) desc.id = val;
            if (!(val = extractStr("label")).empty()) desc.label = val;
            if (!(val = extractStr("description")).empty()) desc.description = val;
            if (!(val = extractStr("format")).empty()) desc.format = val;
            if (!(val = extractStr("media_type")).empty()) desc.mediaType = val;

            int64_t n;
            if ((n = extractNum("channel_count")) >= 0) desc.channelCount = static_cast<uint32_t>(n);
            if ((n = extractNum("bit_depth")) >= 0) desc.bitDepth = static_cast<uint32_t>(n);
            if ((n = extractNum("numerator")) >= 0 && desc.sampleRate == 48000) desc.sampleRate = static_cast<uint32_t>(n);
        }
    }

    std::filesystem::path domainPath_;
};

} // namespace wbs::mxl
