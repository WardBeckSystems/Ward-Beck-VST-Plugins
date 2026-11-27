#include "../mxl/MxlFlowTypes.hpp"
#include "../mxl/MxlDomainManager.hpp"
#include "../mxl/MxlContinuousFlowReader.hpp"
#include "../mxl/MxlContinuousFlowWriter.hpp"
#include "../mxl/MxlAudioBridge.hpp"
#include "../mxl/MxlMicroServer.hpp"
#include "../clap_wrapper/ClapModuleRegistry.hpp"

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <csignal>
#include <chrono>
#include <thread>
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>

namespace {

std::atomic<bool> gKeepRunning{ true };

void signalHandler(int sig) {
    (void)sig;
    gKeepRunning.store(false);
}

class NonBlockingTerminal {
public:
    NonBlockingTerminal() {
        if (::isatty(STDIN_FILENO)) {
            ::tcgetattr(STDIN_FILENO, &orig_);
            termios raw = orig_;
            raw.c_lflag &= ~(ECHO | ICANON);
            raw.c_cc[VMIN] = 0;
            raw.c_cc[VTIME] = 0;
            ::tcsetattr(STDIN_FILENO, TCSANOW, &raw);
            active_ = true;
        }
    }
    ~NonBlockingTerminal() {
        if (active_) {
            ::tcsetattr(STDIN_FILENO, TCSANOW, &orig_);
        }
    }
    int readKey() {
        if (!active_) return -1;
        char c;
        if (::read(STDIN_FILENO, &c, 1) == 1) return static_cast<unsigned char>(c);
        return -1;
    }
private:
    termios orig_{};
    bool active_{ false };
};

void printMeterBar(float val, int width = 24) {
    int filled = std::min(width, static_cast<int>(val * width));
    std::cout << "[";
    for (int i = 0; i < width; ++i) {
        if (i < filled) {
            if (i > width * 0.85) std::cout << "\033[91m#\033[0m"; // Red
            else if (i > width * 0.65) std::cout << "\033[93m#\033[0m"; // Yellow
            else std::cout << "\033[92m#\033[0m"; // Green
        } else {
            std::cout << " ";
        }
    }
    std::cout << "]";
}

} // anonymous namespace

int main(int argc, char* argv[]) {
    std::string domain = wbs::mxl::kDefaultDomainPath;
    std::string inputFlowId;
    std::string outputLabel = "Ward-Beck Systems DSP Flow";
    uint32_t activeModule = 6; // M480 Limiter
    bool rackMode = false;
    int httpPort = 8040;
    bool daemonMode = false;
    bool forceTestGen = false;
    bool doListFlows = false;
    bool doGc = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--domain" && i + 1 < argc) {
            domain = argv[++i];
        } else if (arg == "--in-flow" && i + 1 < argc) {
            inputFlowId = argv[++i];
        } else if (arg == "--out-label" && i + 1 < argc) {
            outputLabel = argv[++i];
        } else if (arg == "--module" && i + 1 < argc) {
            activeModule = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "--rack") {
            rackMode = true;
        } else if (arg == "--port" && i + 1 < argc) {
            httpPort = std::stoi(argv[++i]);
        } else if (arg == "--daemon" || arg == "-d") {
            daemonMode = true;
        } else if (arg == "--test-gen") {
            forceTestGen = true;
        } else if (arg == "--list-flows") {
            doListFlows = true;
        } else if (arg == "--gc") {
            doGc = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "=================================================================\n";
            std::cout << "  Ward-Beck Systems: MXL DSP Micro-Server Host                   \n";
            std::cout << "  DMF (Dynamic Media Facility) Media Exchange Layer              \n";
            std::cout << "=================================================================\n\n";
            std::cout << "Usage: " << argv[0] << " [options]\n\n";
            std::cout << "Options:\n";
            std::cout << "  --domain <path>       MXL domain directory (default: /dev/shm/mxl)\n";
            std::cout << "  --in-flow <uuid>      Input MXL audio flow UUID to subscribe\n";
            std::cout << "  --out-label <label>   Label for published MXL output flow\n";
            std::cout << "  --module <index>      Active DSP module index (0-12, default: 6)\n";
            std::cout << "  --rack                Enable multi-module DSP rack chain\n";
            std::cout << "  --port <port>         HTTP REST API & Web Dashboard port (default: 8040)\n";
            std::cout << "  --daemon, -d          Run as headless container/daemon microservice\n";
            std::cout << "  --test-gen            Enable built-in test tone generator\n";
            std::cout << "  --list-flows          Enumerate all flows in the MXL domain and exit\n";
            std::cout << "  --gc                  Garbage collect inactive/stale flows and exit\n";
            std::cout << "  --help, -h            Show this help text\n\n";
            std::cout << "Available DSP Modules:\n";
            for (uint32_t m = 0; m < wbs::clap::getModuleCount(); ++m) {
                const auto* desc = wbs::clap::getDescriptor(m);
                std::cout << "  [" << std::setw(2) << m << "] " << (desc ? desc->name : "Unknown") << "\n";
            }
            std::cout << "\n";
            return 0;
        }
    }

    wbs::mxl::MxlDomainManager domainMgr(domain);

    if (doGc) {
        std::cout << "🧹 Running MXL garbage collection on domain: " << domain << "...\n";
        bool cleaned = domainMgr.garbageCollectDeadFlows();
        std::cout << (cleaned ? "  ✓ Stale flows removed.\n" : "  ℹ️ No stale flows found.\n");
        return 0;
    }

    if (doListFlows) {
        std::cout << "🔍 Scanning MXL Domain: " << domain << "...\n";
        auto flows = domainMgr.discoverFlows();
        if (flows.empty()) {
            std::cout << "  (No flows found in domain directory)\n";
        } else {
            for (const auto& f : flows) {
                std::cout << "  • ID: " << f.flowId << "\n";
                std::cout << "    Label:       " << f.descriptor.label << "\n";
                std::cout << "    Type:        " << (f.isAudio ? "Audio (Continuous)" : "Discrete/Other") << "\n";
                std::cout << "    Active:      " << (f.isActive ? "YES (Writer Lock Held)" : "NO") << "\n";
                std::cout << "    Channels:    " << f.channelCount << " @ " << f.sampleRate << " Hz\n";
                std::cout << "    Head Index:  " << f.headIndex << "\n\n";
            }
        }
        return 0;
    }

    // Install signal handlers
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    std::cout << "\n";
    std::cout << "=================================================================\n";
    std::cout << "  Ward-Beck Systems: MXL DSP Micro-Server Host Starting...       \n";
    std::cout << "  Framework: DMF-MXL (Dynamic Media Facility - Media Exchange Layer)\n";
    std::cout << "=================================================================\n";
    std::cout << "  Domain:         " << domainMgr.getDomainPath().string() << "\n";
    std::cout << "  Input Flow:     " << (inputFlowId.empty() ? "(Auto / Test Generator)" : inputFlowId) << "\n";
    std::cout << "  Output Label:   " << outputLabel << "\n";
    std::cout << "  DSP Mode:       " << (rackMode ? "Full Console DSP Rack" : "Single Module") << "\n";
    std::cout << "=================================================================\n\n";

    wbs::mxl::MxlAudioBridge bridge;
    if (!bridge.init(domainMgr.getDomainPath().string(), inputFlowId, outputLabel, activeModule)) {
        std::cerr << "❌ Failed to initialize MXL Audio Bridge\n";
        return 1;
    }

    if (rackMode) {
        bridge.setRackMode(true);
    }
    if (forceTestGen) {
        bridge.setTestGenActive(true);
    }

    bridge.start();

    wbs::mxl::MxlMicroServer microServer(bridge, domainMgr, httpPort);
    microServer.start();

    if (daemonMode) {
        std::cout << "  🚀 Micro-server running in headless daemon mode. Press Ctrl+C to terminate.\n";
        while (gKeepRunning.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    } else {
        NonBlockingTerminal term;
        std::cout << "\nInteractive Host Controls:\n";
        std::cout << "  [0-9] Select Module  |  [r] Toggle Rack  |  [b] Toggle Bypass  |  [t] Toggle Test Gen  |  [q] Quit\n\n";

        auto lastPrint = std::chrono::steady_clock::now();
        while (gKeepRunning.load()) {
            int key = term.readKey();
            if (key >= '0' && key <= '9') {
                uint32_t m = static_cast<uint32_t>(key - '0');
                bridge.selectModule(m);
            } else if (key == 'r' || key == 'R') {
                bridge.setRackMode(!bridge.isRackMode());
            } else if (key == 'b' || key == 'B') {
                bridge.setBypass(!bridge.isBypassed());
            } else if (key == 't' || key == 'T') {
                bridge.setTestGenActive(!bridge.isTestGenActive());
            } else if (key == 'q' || key == 'Q' || key == 27) { // 27 = ESC
                break;
            }

            auto now = std::chrono::steady_clock::now();
            if (now - lastPrint >= std::chrono::milliseconds(100)) {
                lastPrint = now;
                auto meters = bridge.getMeters();
                const auto* desc = wbs::clap::getDescriptor(bridge.getActiveModuleIndex());
                std::string modName = desc ? desc->name : "Unknown";

                std::cout << "\r\033[K"
                          << "[" << (bridge.isRackMode() ? "RACK" : modName.substr(0, 18)) << "] "
                          << "In L:";
                printMeterBar(meters.peakInL, 10);
                std::cout << " R:";
                printMeterBar(meters.peakInR, 10);
                std::cout << " | Out L:";
                printMeterBar(meters.peakOutL, 10);
                std::cout << " R:";
                printMeterBar(meters.peakOutR, 10);
                std::cout << " | Frames: " << bridge.getFramesProcessed()
                          << std::flush;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        std::cout << "\n\n";
    }

    std::cout << "🛑 Shutting down MXL Micro-Server...\n";
    microServer.stop();
    bridge.stop();
    std::cout << "✓ Shutdown complete.\n";

    return 0;
}
