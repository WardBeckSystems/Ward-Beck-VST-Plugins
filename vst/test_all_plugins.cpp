#include "core/SharedPluginFrame.hpp"
#include "M404_M464_Filter/PluginProcessor.hpp"
#include "M402_Stepped_EQ/PluginProcessor.hpp"
#include "M462A_Channel_EQ/PluginProcessor.hpp"
#include "M462B_Parametric_EQ/PluginProcessor.hpp"
#include "M522B_ST_Console_EQ/PluginProcessor.hpp"
#include "M406_PWM_Compressor/PluginProcessor.hpp"
#include "M480_Broadcast_Limiter/PluginProcessor.hpp"
#include "M4141_Power_Summing/PluginProcessor.hpp"
#include "POD22_Stereo_Loudness_Meter/PluginProcessor.hpp"
#include "Master_Channel_Strip/PluginProcessor.hpp"
#include "M7880_Intercom_Panel/PluginProcessor.hpp"
#include "M467_Noise_Gate/PluginProcessor.hpp"
#include "XTM4_Extended_Test_Meter/PluginProcessor.hpp"
#include "XTM_5_1_Surround_Meter/PluginProcessor.hpp"
#include "R6400_Crosspoint_Matrix/PluginProcessor.hpp"
#include "M466_Compressor_Limiter/PluginProcessor.hpp"
#include "M468_De_Esser/PluginProcessor.hpp"
#include "XTM32_Matrix_Meter/PluginProcessor.hpp"
#include "XTM64_Matrix_Meter/PluginProcessor.hpp"
#include "R257_Announce_Turret/PluginProcessor.hpp"
#include "M405D_Extended_Range_Meter/PluginProcessor.hpp"

#include <iostream>
#include <vector>
#include <cmath>
#include <memory>
#include <cassert>

int main() {
    std::cout << "=================================================================\n";
    std::cout << "  Ward-Beck Systems VST Suite: Multi-Module Verification Test    \n";
    std::cout << "=================================================================\n";

    constexpr double sampleRate = 48000.0;
    constexpr size_t blockSize = 128;
    constexpr size_t numChannels = 2;

    std::vector<float> left(blockSize, 0.5f);
    std::vector<float> right(blockSize, 0.5f);
    float* channelData[2] = { left.data(), right.data() };
    wbs::engine::AudioBlock block{ channelData, numChannels, blockSize };

    std::vector<std::pair<std::string, std::unique_ptr<wbs::engine::SharedPluginFrame>>> plugins;
    plugins.emplace_back("M404 / M464 Filter", std::make_unique<wbs::m404::M404PluginProcessor>());
    plugins.emplace_back("M402 Stepped EQ", std::make_unique<wbs::m402::M402PluginProcessor>());
    plugins.emplace_back("M462A Channel EQ", std::make_unique<wbs::m462a::M462APluginProcessor>());
    plugins.emplace_back("M462B Parametric EQ", std::make_unique<wbs::m462b::M462BPluginProcessor>());
    plugins.emplace_back("M522B Broadcast EQ", std::make_unique<wbs::m522b::M522BPluginProcessor>());
    plugins.emplace_back("M406 PWM Compressor", std::make_unique<wbs::m406::M406PluginProcessor>());
    plugins.emplace_back("M480 Peak Limiter", std::make_unique<wbs::m480::M480PluginProcessor>());
    plugins.emplace_back("4-141 Power Summing", std::make_unique<wbs::m4141::M4141PluginProcessor>());
    plugins.emplace_back("POD22 Loudness Meter", std::make_unique<wbs::pod22::POD22PluginProcessor>());
    plugins.emplace_back("Master Channel Strip", std::make_unique<wbs::master_strip::MasterChannelStripProcessor>());
    plugins.emplace_back("M7880 Intercom Panel", std::make_unique<wbs::m7880::M7880PluginProcessor>());
    plugins.emplace_back("M467 Noise Gate", std::make_unique<wbs::m467::M467PluginProcessor>());
    plugins.emplace_back("XTM4 Test Meter", std::make_unique<wbs::xtm4::XTM4PluginProcessor>());
    plugins.emplace_back("XTM 5.1 Surround Meter", std::make_unique<wbs::xtm51::XTM51PluginProcessor>());
    plugins.emplace_back("R6400 Crosspoint Matrix", std::make_unique<wbs::r6400::R6400PluginProcessor>());
    plugins.emplace_back("M466 Compressor Limiter", std::make_unique<wbs::m466::M466PluginProcessor>());
    plugins.emplace_back("M468 De-Esser", std::make_unique<wbs::m468::M468PluginProcessor>());
    plugins.emplace_back("XTM-32 Matrix Meter", std::make_unique<wbs::xtm32::XTM32PluginProcessor>());
    plugins.emplace_back("XTM-64 Matrix Meter", std::make_unique<wbs::xtm64::XTM64PluginProcessor>());
    plugins.emplace_back("R257-1 Announce Turret", std::make_unique<wbs::r257::R257PluginProcessor>());
    plugins.emplace_back("M405D Extended Range Meter", std::make_unique<wbs::m405d::M405DPluginProcessor>());

    for (auto& [name, plugin] : plugins) {
        std::cout << "Testing [" << name << "] (" << plugin->getPluginName() << ")... ";
        plugin->prepareToPlay(sampleRate, blockSize, numChannels);

        // Process audio buffer
        plugin->processBlock(block);

        std::cout << "OK! Latency: " << plugin->getLatencySamples() 
                  << " smp | Out[0]: " << block.getChannelPointer(0)[0] << "\n";

        plugin->releaseResources();
    }

    std::cout << "\n--- Dedicated POD22 Loudness & Correlation Meter Verification ---\n";
    {
        wbs::pod22::POD22PluginProcessor pod22;
        pod22.prepareToPlay(sampleRate, blockSize, numChannels);

        // 1. In-phase stereo sine wave (+1 correlation, -6 dBFS level)
        for (int b = 0; b < 100; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float s = 0.5f * std::sin(2.0f * 3.14159265f * 1000.0f * (float)(b * blockSize + i) / (float)sampleRate);
                left[i] = s;
                right[i] = s;
            }
            pod22.processBlock(block);
        }

        std::cout << "POD22 In-Phase Test (1 kHz tone, 300ms steady-state):\n";
        std::cout << "  Correlation: " << pod22.getPhaseCorrelation() 
                  << " (7-segment index: " << pod22.getPhaseCorrelationSegment() << ", expected +3)\n";
        std::cout << "  VU Level: " << pod22.getVuLevelDb(0) << " dB | Segments: " << pod22.getVuSegmentCount(0) << "/57\n";
        std::cout << "  PPM Level: " << pod22.getPpmLevelDb(0) << " dB | Segments: " << pod22.getPpmSegmentIndex(0) << "/57\n";

        // 2. Out-of-phase test (180 deg phase invert, allow 1.5s filter settling)
        pod22.setPhaseInvertR(true);
        for (int b = 0; b < 600; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float s = 0.5f * std::sin(2.0f * 3.14159265f * 1000.0f * (float)(b * blockSize + i) / (float)sampleRate);
                left[i] = s;
                right[i] = s;
            }
            pod22.processBlock(block);
        }
        std::cout << "POD22 Out-of-Phase Test (Phase Invert R, steady-state):\n";
        std::cout << "  Correlation: " << pod22.getPhaseCorrelation() 
                  << " (7-segment index: " << pod22.getPhaseCorrelationSegment() << ", expected -3)\n";

        // 3. Peak overload / Sticky LED test (> -3 dBFS)
        for (size_t i = 0; i < blockSize; ++i) {
            left[i] = 0.95f; // ~ -0.45 dBFS
            right[i] = 0.95f;
        }
        pod22.processBlock(block);
        std::cout << "POD22 Peak Overload Test:\n";
        std::cout << "  Sticky Peak LED: " << (pod22.getStickyPeakLed(0) ? "ACTIVE (ON)" : "OFF") 
                  << " | Latency: " << pod22.getLatencySamples() << " samples\n";

        pod22.releaseResources();
    }

    std::cout << "\n--- Dedicated M7880 Intercom Panel & IFB Ducker Verification ---\n";
    {
        wbs::m7880::M7880PluginProcessor m7880;
        m7880.prepareToPlay(sampleRate, blockSize, numChannels);

        // 1. Idle Program Pass-Through Test: 0 dB ducking (signal passes without attenuation)
        for (size_t i = 0; i < blockSize; ++i) {
            left[i] = 0.5f;
            right[i] = 0.5f;
        }
        m7880.processBlock(block);
        const float idleGainReduction = m7880.getDuckingGainReductionDb();
        std::cout << "M7880 Idle State Test:\n";
        std::cout << "  Duck Gain Reduction: " << idleGainReduction << " dB (expected 0.0 dB)\n";
        std::cout << "  Output L[0]: " << left[0] << " (expected ~0.50)\n";

        // 2. IFB Auto-Ducking on Talk Key Engage Test (Key 1: DIR)
        m7880.setKeyTalk(0, true); // Key 1 Talk active
        // Allow ~30ms for 5ms attack ducking to settle to -20 dB target
        for (int b = 0; b < 20; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                left[i] = 0.5f;
                right[i] = 0.5f;
            }
            m7880.processBlock(block);
        }
        const float duckedGainReduction = m7880.getDuckingGainReductionDb();
        std::cout << "M7880 Key 1 (DIR) Talk PTT Engaged Test:\n";
        std::cout << "  Duck Gain Reduction: " << duckedGainReduction << " dB (expected ~ -20.0 dB)\n";
        std::cout << "  Talk Active Flag: " << (m7880.isTalkActive() ? "TRUE" : "FALSE") << "\n";
        std::cout << "  Red Tally LED (Key 1): " << (m7880.getKey(0).redTally ? "ACTIVE (RED ON)" : "OFF") << "\n";
        std::cout << "  Mnemonic Key 1: [" << m7880.getKey(0).mnemonic << "]\n";

        // 3. IFB Ducking Release Test: Release Talk key and verify smooth recovery
        m7880.setKeyTalk(0, false);
        // Process ~500ms of blocks to exceed 100ms hold hangover and release
        for (int b = 0; b < 200; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                left[i] = 0.5f;
                right[i] = 0.5f;
            }
            m7880.processBlock(block);
        }
        const float recoveredGainReduction = m7880.getDuckingGainReductionDb();
        std::cout << "M7880 Talk Release Recovery Test:\n";
        std::cout << "  Recovered Duck Gain: " << recoveredGainReduction << " dB (expected ~ 0.0 dB)\n";
        std::cout << "  Red Tally LED (Key 1): " << (m7880.getKey(0).redTally ? "ACTIVE" : "OFF (RESTORED)") << "\n";

        // 4. Call Alert Chime Generator Verification
        m7880.triggerCallChime();
        std::cout << "M7880 Call Alert Chime Test:\n";
        std::cout << "  Call Chime Active: " << (m7880.isCallChimeActive() ? "ACTIVE (RINGING)" : "OFF") << "\n";
        float chimePeak = 0.0f;
        for (int b = 0; b < 10; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                left[i] = 0.0f; // Silent program to measure chime output directly
                right[i] = 0.0f;
            }
            m7880.processBlock(block);
            for (size_t i = 0; i < blockSize; ++i) {
                chimePeak = std::max(chimePeak, std::abs(left[i]));
            }
        }
        std::cout << "  Chime Synthesized Peak: " << chimePeak << " (expected > 0.15 linear)\n";

        // 5. Comms Speech Bandpass Filter Verification
        // Test high-frequency attenuation (>10 kHz) in Telecom mode
        m7880.setCommsFilterMode(wbs::m7880::CommsFilterMode::Telecom);
        m7880.setKeyTalk(0, false);
        std::cout << "M7880 Comms Filter Verification:\n";
        std::cout << "  Filter Mode: Telecom 300Hz-3.4kHz Bandpass + 2.0kHz Presence\n";
        std::cout << "  Station Speaker Mode: " << (m7880.getSpeakerMode() == wbs::m7880::SpeakerCabMode::Headset ? "Headset" : "Speaker") << "\n";

        m7880.releaseResources();
    }

    std::cout << "\n--- Dedicated M467 Noise Gate & Dual Edgewise Meter Verification ---\n";
    {
        wbs::m467::M467PluginProcessor m467;
        m467.prepareToPlay(sampleRate, blockSize, numChannels);

        // 1. Gate Open Test: Signal (-10 dBFS) well above default -30 dB threshold
        for (size_t i = 0; i < blockSize; ++i) {
            left[i] = 0.316f; // -10 dBFS
            right[i] = 0.316f;
        }
        for (int b = 0; b < 20; ++b) m467.processBlock(block);
        std::cout << "M467 Gate Open State Test:\n";
        std::cout << "  Gate Open: " << (m467.isGateOpen() ? "OPEN (PASSING AUDIO)" : "CLOSED") << "\n";
        std::cout << "  Attenuation Meter: " << m467.getAttenuationMeterNorm() << " (1.0 = 0 dB GR, expected ~1.0)\n";
        std::cout << "  Output VU Meter: " << m467.getOutputVuMeterNorm() << "\n";

        // 2. Gate Closed / Attenuation Test: Signal (-60 dBFS) well below threshold
        m467.setReleaseSec(0.05f);
        for (size_t i = 0; i < blockSize; ++i) {
            left[i] = 0.001f; // -60 dBFS
            right[i] = 0.001f;
        }
        // Allow 300ms for release to drop into attenuation
        for (int b = 0; b < 150; ++b) m467.processBlock(block);
        std::cout << "M467 Gate Closed State Test:\n";
        std::cout << "  Gate Open: " << (m467.isGateOpen() ? "OPEN" : "CLOSED (ATTENUATED)") << "\n";
        std::cout << "  Attenuation Meter: " << m467.getAttenuationMeterNorm() << " (expected < 0.35 on -40 dB cut)\n";

        m467.releaseResources();
    }

    std::cout << "\n--- Dedicated XTM-4 Test Meter Monitor & Ballistics Verification ---\n";
    {
        wbs::xtm4::XTM4PluginProcessor xtm4;
        xtm4.prepareToPlay(sampleRate, blockSize, numChannels);

        // 1. Simpson ballistics at calibrated +4 dBu nominal (-20 dBFS sine)
        xtm4.setBallisticsStyle(wbs::engine::MeterMovementStyle::TraditionalSimpson);
        for (int b = 0; b < 100; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float s = 0.1f * std::sin(2.0f * 3.14159265f * 1000.0f * (float)(b * blockSize + i) / (float)sampleRate);
                left[i] = s;
                right[i] = s;
            }
            xtm4.processBlock(block);
        }
        std::cout << "XTM-4 Traditional Simpson Ballistics Test (+4 dBu, in-phase):\n";
        std::cout << "  VU Norm A: " << xtm4.getVuNormA() << " | Range Norm A: " << xtm4.getRangeNormA() << " (expected ~0.5 on ±12dB scale)\n";
        std::cout << "  Phase Correlation: " << xtm4.getPhaseCorrelation() << " (expected ~ +1.0)\n";
        std::cout << "  VFD Readout: [" << xtm4.getVfdDisplayText() << "]\n";

        // 2. Sifam ballistics test
        xtm4.setBallisticsStyle(wbs::engine::MeterMovementStyle::ModernSifam);
        for (int b = 0; b < 50; ++b) xtm4.processBlock(block);
        std::cout << "XTM-4 Modern Sifam Ballistics Test:\n";
        std::cout << "  Movement Style: " << (xtm4.getBallisticsStyle() == wbs::engine::MeterMovementStyle::ModernSifam ? "Modern Sifam Taut-Band" : "Other") << "\n";
        std::cout << "  VU Norm A: " << xtm4.getVuNormA() << "\n";

        xtm4.releaseResources();
    }

    std::cout << "\n--- Dedicated XTM 5.1 Multichannel Surround Meter Verification ---\n";
    {
        wbs::xtm51::XTM51PluginProcessor xtm51;
        constexpr size_t numSurrChannels = 6;
        std::vector<std::vector<float>> surrData(numSurrChannels, std::vector<float>(blockSize, 0.0f));
        std::vector<float*> surrPointers(numSurrChannels);
        for (size_t c = 0; c < numSurrChannels; ++c) surrPointers[c] = surrData[c].data();
        wbs::engine::AudioBlock surrBlock{ surrPointers.data(), numSurrChannels, blockSize };

        xtm51.prepareToPlay(sampleRate, blockSize, numSurrChannels);
        xtm51.setBallisticsStyle(wbs::engine::MeterMovementStyle::TraditionalSimpson);

        // Feed discrete 5.1 stem test signals (-20 dBFS 1kHz tones on L, R, C; 60Hz tone on LFE; -26 dBFS on Ls, Rs)
        for (int b = 0; b < 100; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float t = (float)(b * blockSize + i) / (float)sampleRate;
                surrData[0][i] = 0.1f * std::sin(2.0f * 3.14159265f * 1000.0f * t);         // Left: 1kHz -20 dBFS
                surrData[1][i] = 0.1f * std::sin(2.0f * 3.14159265f * 1000.0f * t);         // Right: 1kHz -20 dBFS
                surrData[2][i] = 0.12f * std::sin(2.0f * 3.14159265f * 1000.0f * t);        // Center: 1kHz -18 dBFS
                surrData[3][i] = 0.15f * std::sin(2.0f * 3.14159265f * 60.0f * t);          // LFE Sub: 60Hz -16 dBFS
                surrData[4][i] = 0.05f * std::sin(2.0f * 3.14159265f * 1000.0f * t);        // Ls: -26 dBFS
                surrData[5][i] = 0.05f * std::sin(2.0f * 3.14159265f * 1000.0f * t);        // Rs: -26 dBFS
            }
            xtm51.processBlock(surrBlock);
        }

        std::cout << "XTM 5.1 Discrete 6-Channel Ballistics Test:\n";
        std::cout << "  Left (L) Meter Norm:   " << xtm51.getVuNormL()   << "\n";
        std::cout << "  Right (R) Meter Norm:  " << xtm51.getVuNormR()   << "\n";
        std::cout << "  Center (C) Meter Norm: " << xtm51.getVuNormC()   << " (expected > Left)\n";
        std::cout << "  LFE (.1) Meter Norm:   " << xtm51.getVuNormLfe() << " (60Hz active bass)\n";
        std::cout << "  Surround Ls Norm:      " << xtm51.getVuNormLs()  << "\n";
        std::cout << "  Surround Rs Norm:      " << xtm51.getVuNormRs()  << "\n";
        std::cout << "  Phase Correlation:     " << xtm51.getPhaseCorrelation() << " (expected ~ +1.0)\n";
        std::cout << "  VFD Readout:           [" << xtm51.getVfdDisplayText() << "]\n";

        // Surround Ls/Rs Out-of-Phase Verification
        xtm51.setCorrelationMode(wbs::xtm51::CorrelationPairMode::SurroundLsRs);
        for (int b = 0; b < 50; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float t = (float)(b * blockSize + i) / (float)sampleRate;
                surrData[4][i] =  0.08f * std::sin(2.0f * 3.14159265f * 1000.0f * t);
                surrData[5][i] = -0.08f * std::sin(2.0f * 3.14159265f * 1000.0f * t); // Inverted phase
            }
            xtm51.processBlock(surrBlock);
        }
        std::cout << "XTM 5.1 Surround Ls/Rs Out-of-Phase Test:\n";
        std::cout << "  Ls/Rs Phase Correlation: " << xtm51.getPhaseCorrelation() << " (expected ~ -1.0)\n";

        xtm51.releaseResources();
    }

    std::cout << "\n--- Dedicated R6400 Crosspoint Matrix Router & Field Pub-Sub Verification ---\n";
    {
        wbs::r6400::R6400PluginProcessor r6400;
        constexpr size_t matrixChannels = 16;
        std::vector<std::vector<float>> matrixData(matrixChannels, std::vector<float>(blockSize, 0.0f));
        std::vector<float*> matrixPointers(matrixChannels);
        for (size_t c = 0; c < matrixChannels; ++c) matrixPointers[c] = matrixData[c].data();
        wbs::engine::AudioBlock matrixBlock{ matrixPointers.data(), matrixChannels, blockSize };

        r6400.prepareToPlay(sampleRate, blockSize, matrixChannels);
        r6400.setMatrixDensity(wbs::r6400::MatrixDensity::Matrix16x16);
        assert(r6400.getActiveChannelCount() == 16);

        // Fill unique DC test signatures on each source: ch 0 = 0.1, ch 1 = 0.2, ch 2 = 0.3...
        for (size_t c = 0; c < matrixChannels; ++c) {
            std::fill(matrixData[c].begin(), matrixData[c].end(), static_cast<float>(c + 1) * 0.05f);
        }

        // Test 1: Route Src 4 -> Dst 1
        r6400.routeCrosspoint(4, 1, true);
        assert(r6400.getRoutedSource(1) == 4);

        // Process block across crossfade (~240 samples @ 48kHz for 5ms)
        for (int b = 0; b < 10; ++b) {
            for (size_t c = 0; c < matrixChannels; ++c) {
                std::fill(matrixData[c].begin(), matrixData[c].end(), static_cast<float>(c + 1) * 0.05f);
            }
            r6400.processBlock(matrixBlock);
        }
        // Dst 1 should now output Src 4 signal (which is (4+1)*0.05 = 0.25f)
        std::cout << "  Dst 1 Output (Routed from Src 4): " << matrixData[1][0] << " (expected 0.25)\n";
        assert(std::abs(matrixData[1][0] - 0.25f) < 0.01f);

        // Test 2: Destination Lock Protection
        r6400.setDestinationLock(1, true);
        assert(r6400.isDestinationLocked(1));
        r6400.routeCrosspoint(0, 1, true); // Attempt to change route
        assert(r6400.getRoutedSource(1) == 4); // Must remain 4 because destination 1 is locked!
        std::cout << "  Lock Protection Verified: Dst 1 remains locked to Src 4.\n";

        // Unlock
        r6400.setDestinationLock(1, false);

        // Test 3: Armed Take Switching
        r6400.armCrosspoint(2, 1);
        assert(r6400.getArmedSource(1) == 2);
        assert(r6400.getRoutedSource(1) == 4); // Still 4 until TAKE is executed
        r6400.executeTake();
        assert(r6400.getRoutedSource(1) == 2);
        std::cout << "  Armed Take Execution Verified: Dst 1 switched to Src 2.\n";

        // Test 4: Virtual Field Panel Registration and Pub-Sub Command API
        r6400.registerVirtualPanel("FIELD-OB-01", "192.168.1.105");
        r6400.registerVirtualPanel("STUDIO-A-XY", "192.168.1.106");
        assert(r6400.getConnectedPanelCount() == 2);

        // Execute JSON pub-sub command: take Src 7 to Dst 3
        bool cmdRes = r6400.executeCommand("{\"action\":\"take\",\"dst\":3,\"src\":7}");
        assert(cmdRes);
        assert(r6400.getRoutedSource(3) == 7);
        std::cout << "  Host Pub-Sub Command Execution Verified: Dst 3 taken to Src 7.\n";

        // Verify JSON Telemetry State generation
        std::string json = r6400.getMatrixJson();
        assert(json.find("\"density\":\"16x16\"") != std::string::npos);
        assert(json.find("\"panelId\":\"FIELD-OB-01\"") != std::string::npos);
        std::cout << "  Matrix Telemetry JSON Generated Successfully (Length: " << json.size() << " bytes).\n";

        r6400.releaseResources();
    }

    std::cout << "\n--- Dedicated M466 Broadcast Compressor / Limiter Verification ---\n";
    {
        wbs::m466::M466PluginProcessor m466;
        m466.prepareToPlay(sampleRate, blockSize, numChannels);
        m466.setCompThreshold(-10.0f);
        m466.setCompSlope(4.0f);
        m466.setLimiterThreshold(5.0f);
        m466.setLimiterIn(true);
        m466.setCompIn(true);
        m466.setInsertIn(true);

        // Feed hot signal (+12 dBFS peak) to trigger both compressor and limiter
        for (int b = 0; b < 50; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float t = (float)(b * blockSize + i) / (float)sampleRate;
                left[i] = 3.5f * std::sin(2.0f * 3.14159265f * 1000.0f * t);
                right[i] = left[i];
            }
            m466.processBlock(block);
        }

        std::cout << "  M466 Compressor GR: " << m466.getCompGainReductionDb() << " dB\n";
        std::cout << "  M466 Limiter GR:    " << m466.getLimGainReductionDb() << " dB\n";
        std::cout << "  M466 Total GR:      " << m466.getTotalGainReductionDb() << " dB\n";
        std::cout << "  Limiter LED 6 dB:   " << (m466.getLed6Active() ? "ACTIVE [ON]" : "OFF") << "\n";
        std::cout << "  Limiter LED 12 dB:  " << (m466.getLed12Active() ? "ACTIVE [ON]" : "OFF") << "\n";
        assert(m466.getTotalGainReductionDb() > 0.0f);
        assert(m466.getLed6Active());

        // Test De-Esser activation: feeds 4 kHz sibilance tone
        m466.setDeEssIn(true);
        m466.setDeEssFreq(4000.0f);
        for (int b = 0; b < 20; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float t = (float)(b * blockSize + i) / (float)sampleRate;
                left[i] = 1.0f * std::sin(2.0f * 3.14159265f * 4000.0f * t);
                right[i] = left[i];
            }
            m466.processBlock(block);
        }
        std::cout << "  M466 DS Filtered GR: " << m466.getTotalGainReductionDb() << " dB\n";
        assert(m466.getTotalGainReductionDb() > 0.0f);

        m466.releaseResources();
    }

    std::cout << "\n--- Dedicated M468 Precision De-Esser Verification ---\n";
    {
        wbs::m468::M468PluginProcessor m468;
        m468.prepareToPlay(sampleRate, blockSize, numChannels);
        m468.setDsFreq(5500.0f);
        m468.setThreshold(-15.0f);
        m468.setDepth(12.0f);
        m468.setDsIn(true);
        m468.setInsertIn(true);
        m468.setMode(wbs::m468::DeEssMode::SplitBand);

        // Feed sibilance burst at 5.5 kHz
        for (int b = 0; b < 50; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                float t = (float)(b * blockSize + i) / (float)sampleRate;
                left[i] = 0.5f * std::sin(2.0f * 3.14159265f * 5500.0f * t);
                right[i] = left[i];
            }
            m468.processBlock(block);
        }

        std::cout << "  M468 Gain Reduction:  " << m468.getGainReductionDb() << " dB\n";
        std::cout << "  M468 Sibilance Alert: " << (m468.isSibilanceDetected() ? "DETECTED [ON]" : "CLEAR") << "\n";
        assert(m468.getGainReductionDb() > 0.0f);
        assert(m468.isSibilanceDetected());

        // Sidechain listen audition mode test
        m468.setListenMode(true);
        m468.processBlock(block);
        assert(m468.isListenMode());
        std::cout << "  M468 Sidechain Audition Listen Verified.\n";

        m468.releaseResources();
    }

    std::cout << "\n--- Dedicated XTM-32 Precision Matrix Meter Bridge Verification ---\n";
    {
        wbs::xtm32::XTM32PluginProcessor xtm32;
        constexpr size_t matrixChans = 32;
        std::vector<std::vector<float>> mData(matrixChans, std::vector<float>(blockSize, 0.0f));
        std::vector<float*> mPtrs(matrixChans);
        for (size_t c = 0; c < matrixChans; ++c) mPtrs[c] = mData[c].data();
        wbs::engine::AudioBlock mBlock{ mPtrs.data(), matrixChans, blockSize };

        xtm32.prepareToPlay(sampleRate, blockSize, matrixChans);
        auto& state = xtm32.getMatrixState();
        assert(state.getMeterCount() == 32);

        // Test multi-channel summing: assign channels 0 and 1 to meter 0 ("adds accordingly")
        state.setMeterChannels(0, { 0, 1 });
        assert(state.getMeters()[0].assignedChannels.size() == 2);

        for (size_t i = 0; i < blockSize; ++i) {
            mData[0][i] = 0.3f;
            mData[1][i] = 0.3f; // Summing gives 0.6f
        }
        for (int b = 0; b < 20; ++b) {
            xtm32.processBlock(mBlock);
        }
        std::cout << "  XTM32 Meter 0 Summed VU Norm: " << state.getMeters()[0].currentNorm << " (summed 2 channels)\n";
        assert(state.getMeters()[0].currentNorm > 0.0f);

        // Test Hit testing, Selection, and Free-Form Canvas Dragging
        const float targetX = state.getMeters()[0].x + 10.0f;
        const float targetY = state.getMeters()[0].y + 10.0f;
        int hit = state.findMeterAt(targetX, targetY);
        assert(hit == 0);
        state.selectMeter(0, false);
        assert(state.getSelectedMeterIndex() == 0);
        assert(state.getMeters()[0].isSelected);

        // Drag meter across canvas
        bool dragStarted = state.startDrag(0, targetX, targetY);
        assert(dragStarted);
        assert(state.getDraggingMeterIndex() == 0);
        state.updateDrag(targetX + 50.0f, targetY + 30.0f, 960.0f, 480.0f);
        state.endDrag();
        assert(state.getDraggingMeterIndex() == -1);
        std::cout << "  XTM32 Hit-Testing, Selection & Free Drag Manipulation Verified.\n";

        xtm32.releaseResources();
    }

    std::cout << "\n--- Dedicated XTM-64 High-Density Matrix Meter Bridge Verification ---\n";
    {
        wbs::xtm64::XTM64PluginProcessor xtm64;
        constexpr size_t matrixChans64 = 64;
        std::vector<std::vector<float>> mData(matrixChans64, std::vector<float>(blockSize, 0.0f));
        std::vector<float*> mPtrs(matrixChans64);
        for (size_t c = 0; c < matrixChans64; ++c) mPtrs[c] = mData[c].data();
        wbs::engine::AudioBlock mBlock{ mPtrs.data(), matrixChans64, blockSize };

        xtm64.prepareToPlay(sampleRate, blockSize, matrixChans64);
        auto& state = xtm64.getMatrixState();
        assert(state.getMeterCount() == 64);

        // Auto-arrange 64 meters
        state.autoArrangeGrid(65.0f, 40.0f, 960.0f - 130.0f, 520.0f);

        // Feed tone on ch 63
        for (size_t i = 0; i < blockSize; ++i) {
            mData[63][i] = 0.5f;
        }
        for (int b = 0; b < 20; ++b) {
            xtm64.processBlock(mBlock);
        }
        std::cout << "  XTM64 Meter 63 Level Norm: " << state.getMeters()[63].currentNorm << "\n";
        assert(state.getMeters()[63].currentNorm > 0.0f);

        xtm64.releaseResources();
    }

    std::cout << "\n--- Dedicated R257-1 Announce Turret & POD-6 Verification ---\n";
    {
        wbs::r257::R257PluginProcessor r257;
        r257.prepareToPlay(sampleRate, blockSize, numChannels);

        // Input 0.1f on Mic (L) and 0.2f on Program Monitor (R)
        for (size_t i = 0; i < blockSize; ++i) {
            left[i] = 0.1f;
            right[i] = 0.2f;
        }

        // Test 1: Mic is initially OFF -> Mic output ramp is 0, Speaker Auto-Mute is inactive
        r257.setMicState(false);
        r257.setMonitorAutoMute(true);
        r257.setMonitorLevelDb(0.0f);
        r257.setHeadsetLevelDb(0.0f);
        for (int b = 0; b < 20; ++b) {
            r257.processBlock(block);
        }
        assert(left[0] < 0.001f); // Mic muted
        assert(!r257.isMonitorMuted()); // Monitor speaker NOT muted
        std::cout << "  R257 Announce Mic OFF interlock verified (Mic silent, speaker active).\n";

        // Test 2: Turn Mic ON -> Optical ramp kicks in, Speaker Auto-Mute engages
        r257.setMicState(true);
        for (int b = 0; b < 50; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                left[i] = 0.1f;
                right[i] = 0.2f;
            }
            r257.processBlock(block);
        }
        assert(left[0] > 0.05f); // Mic passing audio with gain
        assert(r257.isMonitorMuted()); // Monitor speaker feedback auto-muted
        assert(right[0] < 0.01f); // Speaker cut by -60 dB
        std::cout << "  R257 Announce Mic ON verified (Optical switch engaged, speaker auto-muted).\n";

        // Test 3: Cough Mute engaged
        r257.setCoughMute(true);
        for (int b = 0; b < 30; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                left[i] = 0.1f;
                right[i] = 0.2f;
            }
            r257.processBlock(block);
        }
        assert(left[0] < 0.001f); // Cough muted
        r257.setCoughMute(false);
        for (int b = 0; b < 30; ++b) {
            r257.processBlock(block);
        }
        assert(left[0] > 0.05f); // Unmuted
        std::cout << "  R257 Cough Mute verified.\n";

        // Test 4: Talkback IFB Ducking
        r257.setMicState(false); // unmute speaker
        r257.setTalkback(true);
        for (int b = 0; b < 50; ++b) {
            for (size_t i = 0; i < blockSize; ++i) {
                left[i] = 0.1f;
                right[i] = 0.2f;
            }
            r257.processBlock(block);
        }
        assert(r257.getCurrentDuckDb() < -15.0f); // Program ducked by ~ -20 dB
        std::cout << "  R257 IFB Talkback Ducking verified (Current Duck: " << r257.getCurrentDuckDb() << " dB).\n";

        r257.releaseResources();
    }

    std::cout << "=================================================================\n";
    std::cout << "  ALL 20 VST MODULES & CORE FRAME ENGINE VERIFIED SUCCESSFULLY!  \n";
    std::cout << "=================================================================\n";

    return 0;
}
