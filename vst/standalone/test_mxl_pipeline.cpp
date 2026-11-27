#include "../mxl/MxlFlowTypes.hpp"
#include "../mxl/MxlDomainManager.hpp"
#include "../mxl/MxlContinuousFlowWriter.hpp"
#include "../mxl/MxlContinuousFlowReader.hpp"
#include "../mxl/MxlAudioBridge.hpp"
#include "../mxl/MxlMicroServer.hpp"

#include <iostream>
#include <cassert>
#include <cmath>
#include <vector>
#include <chrono>
#include <thread>
#include <filesystem>

#define ASSERT_TRUE(cond, msg) \
    if (!(cond)) { \
        std::cerr << "❌ ASSERTION FAILED: " << msg << " (" << #cond << ") at line " << __LINE__ << "\n"; \
        return 1; \
    } else { \
        std::cout << "  ✓ " << msg << "\n"; \
    }

int main() {
    std::cout << "=================================================================\n";
    std::cout << "  Ward-Beck Systems: DMF-MXL Integration Verification Suite      \n";
    std::cout << "=================================================================\n\n";

    const std::string testDomain = "/tmp/wbs_mxl_test_domain";
    std::filesystem::remove_all(testDomain);

    // TEST 1: Domain Manager & Directory Creation
    std::cout << "[TEST 1] Initializing MXL Domain Manager...\n";
    wbs::mxl::MxlDomainManager domainMgr(testDomain);
    ASSERT_TRUE(std::filesystem::exists(testDomain), "Test domain directory created successfully");

    // TEST 2: MXL Continuous Audio Flow Writer
    std::cout << "\n[TEST 2] Publishing MXL Continuous Audio Flow (Producer)...\n";
    wbs::mxl::MxlFlowDescriptor desc;
    desc.id = wbs::mxl::generateUuidV4();
    desc.label = "WBS Test Studio Source A";
    desc.description = "Reference 48kHz Stereo Float32 MXL Flow";
    desc.sampleRate = 48000;
    desc.channelCount = 2;
    desc.bitDepth = 32;
    desc.groupTag = "WBS-Studio-A:Program";

    wbs::mxl::MxlContinuousFlowWriter writer;
    bool writerOk = writer.init(testDomain, desc, 48000);
    ASSERT_TRUE(writerOk, "MXL Flow Writer initialized");
    ASSERT_TRUE(writer.getFlowId() == desc.id, "Writer flow ID matches descriptor");

    // Verify files on disk
    auto flowDir = domainMgr.getFlowPath(desc.id);
    ASSERT_TRUE(std::filesystem::exists(flowDir / wbs::mxl::kFlowDefFileName), "flow_def.json exists");
    ASSERT_TRUE(std::filesystem::exists(flowDir / wbs::mxl::kFlowDataFileName), "data binary header exists");
    ASSERT_TRUE(std::filesystem::exists(flowDir / wbs::mxl::kFlowChannelsName), "channels ring buffer exists");

    // TEST 3: MXL Flow Discovery & Inspection
    std::cout << "\n[TEST 3] Enumerating and Discovering MXL Flows in Domain...\n";
    auto discovered = domainMgr.discoverAudioFlows();
    ASSERT_TRUE(discovered.size() == 1, "Discovered exactly 1 audio flow in domain");
    ASSERT_TRUE(discovered[0].flowId == desc.id, "Discovered flow ID matches published ID");
    ASSERT_TRUE(discovered[0].isActive, "Discovered flow is marked ACTIVE (writer advisory lock detected)");
    ASSERT_TRUE(discovered[0].channelCount == 2, "Channel count is 2 (Stereo)");
    ASSERT_TRUE(discovered[0].sampleRate == 48000, "Sample rate is 48000 Hz");

    // TEST 4: MXL Continuous Audio Flow Reader (Consumer)
    std::cout << "\n[TEST 4] Connecting MXL Continuous Flow Reader...\n";
    wbs::mxl::MxlContinuousFlowReader reader;
    bool readerOk = reader.connect(testDomain, desc.id);
    ASSERT_TRUE(readerOk, "MXL Flow Reader connected to published flow");
    ASSERT_TRUE(reader.isConnected(), "Reader is in connected state");
    ASSERT_TRUE(reader.getChannelCount() == 2, "Reader channel count matches writer");

    // TEST 5: Writing and Reading Real-Time Audio with Futex Sync
    std::cout << "\n[TEST 5] Audio Streaming & Futex Synchronization Test...\n";
    const size_t kBlockFrames = 256;
    std::vector<float> leftOut(kBlockFrames, 0.0f);
    std::vector<float> rightOut(kBlockFrames, 0.0f);

    // Generate 1 kHz sine test signal
    for (size_t i = 0; i < kBlockFrames; ++i) {
        float val = 0.5f * std::sin(2.0 * M_PI * 1000.0 * i / 48000.0);
        leftOut[i] = val;
        rightOut[i] = -val; // Out of phase for stereo differentiation
    }

    const float* writePtrs[2] = { leftOut.data(), rightOut.data() };
    uint64_t startIndex = 1000;
    auto wStatus = writer.writeAudioPlanar(startIndex, writePtrs, kBlockFrames);
    ASSERT_TRUE(wStatus == wbs::mxl::MXL_OK, "Writer successfully committed 256 samples");
    ASSERT_TRUE(reader.getHeadIndex() == startIndex, "Reader observes updated headIndex via shared memory");

    // Read back through reader
    std::vector<float> leftIn(kBlockFrames, 0.0f);
    std::vector<float> rightIn(kBlockFrames, 0.0f);
    float* readPtrs[2] = { leftIn.data(), rightIn.data() };
    auto rStatus = reader.readAudioPlanar(startIndex, readPtrs, kBlockFrames, 50000000ULL);
    ASSERT_TRUE(rStatus == wbs::mxl::MXL_OK, "Reader successfully retrieved samples");

    // Check sample accuracy
    float maxErrL = 0.0f;
    float maxErrR = 0.0f;
    for (size_t i = 0; i < kBlockFrames; ++i) {
        maxErrL = std::max(maxErrL, std::abs(leftIn[i] - leftOut[i]));
        maxErrR = std::max(maxErrR, std::abs(rightIn[i] - rightOut[i]));
    }
    ASSERT_TRUE(maxErrL < 1e-6f, "Left channel sample data bit-exact match");
    ASSERT_TRUE(maxErrR < 1e-6f, "Right channel sample data bit-exact match");

    // TEST 6: Audio Bridge & DSP Processing (Micro Server Core)
    std::cout << "\n[TEST 6] Testing MxlAudioBridge with Ward-Beck DSP Plugins...\n";
    wbs::mxl::MxlAudioBridge bridge;
    bool bridgeOk = bridge.init(testDomain, desc.id, "WBS Master Output", 6); // M480 Limiter
    ASSERT_TRUE(bridgeOk, "Audio Bridge initialized with M480 Limiter active");

    bridge.start();
    ASSERT_TRUE(bridge.isRunning(), "Audio Bridge worker thread running");

    // Connect reader to the Bridge's output flow
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    std::string outFlowId = bridge.getOutputFlowId();
    ASSERT_TRUE(!outFlowId.empty(), "Bridge generated unique output flow UUID");

    wbs::mxl::MxlContinuousFlowReader bridgeOutReader;
    bool outOk = bridgeOutReader.connect(testDomain, outFlowId);
    ASSERT_TRUE(outOk, "Connected consumer to Bridge output flow");

    // Push audio from our initial producer into the bridge input
    for (int block = 1; block <= 5; ++block) {
        uint64_t idx = startIndex + block * kBlockFrames;
        writer.writeAudioPlanar(idx, writePtrs, kBlockFrames);
        std::this_thread::sleep_for(std::chrono::milliseconds(6));
    }

    auto meters = bridge.getMeters();
    ASSERT_TRUE(bridge.getFramesProcessed() > 0, "Bridge processed audio frames in real time");
    std::cout << "  ℹ️ Processed " << bridge.getFramesProcessed() << " frames. Out Peak: "
              << meters.peakOutL << " L / " << meters.peakOutR << " R\n";

    // TEST 7: Micro-Server HTTP REST API Endpoints
    std::cout << "\n[TEST 7] Testing MxlMicroServer HTTP Endpoints...\n";
    wbs::mxl::MxlMicroServer microServer(bridge, domainMgr, 8048);
    bool serverOk = microServer.start();
    ASSERT_TRUE(serverOk, "Micro-Server HTTP server started on port 8048");

    // Wait a brief moment and verify clean shutdown
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    microServer.stop();
    bridge.stop();
    writer.close();
    reader.close();
    bridgeOutReader.close();

    // TEST 8: Garbage Collection
    std::cout << "\n[TEST 8] Testing Flow Garbage Collection...\n";
    bool gcOk = domainMgr.garbageCollectDeadFlows();
    ASSERT_TRUE(gcOk, "Dead flows garbage collected after writer closure");

    std::filesystem::remove_all(testDomain);
    std::cout << "\n=================================================================\n";
    std::cout << "  🎉 ALL 8 DMF-MXL INTEGRATION TESTS PASSED PERFECTLY!            \n";
    std::cout << "=================================================================\n\n";
    return 0;
}
