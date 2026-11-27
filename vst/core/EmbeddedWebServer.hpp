#pragma once

#include <cstdint>
#include <string>
#include <atomic>
#include <thread>
#include <vector>
#include <mutex>
#include <unordered_set>

namespace wbs::web {

/**
 * @brief High-performance embedded HTTP, WebSocket, and Remote Control TCP server
 * Hosted directly inside the Ward-Beck VST/CLAP plugin binary and standalone app.
 */
class EmbeddedWebServer {
public:
    static EmbeddedWebServer& getInstance() {
        static EmbeddedWebServer instance;
        return instance;
    }

    EmbeddedWebServer(const EmbeddedWebServer&) = delete;
    EmbeddedWebServer& operator=(const EmbeddedWebServer&) = delete;

    /**
     * @brief Tries to bind to primaryPort (default: 8030).
     * If port is already bound by another plugin instance in the DAW session,
     * it skips gracefully and lets the existing master host the session.
     */
    bool startIfMaster(int primaryHttpPort = 8030, int tcpRemotePort = 8032);

    void stop();

    [[nodiscard]] bool isRunning() const noexcept { return isRunning_.load(); }
    [[nodiscard]] bool isMasterHost() const noexcept { return isMasterHost_.load(); }
    [[nodiscard]] int getHttpPort() const noexcept { return httpPort_; }
    [[nodiscard]] int getRemotePort() const noexcept { return remotePort_; }

private:
    EmbeddedWebServer() = default;
    ~EmbeddedWebServer() { stop(); }

    void serverWorkerLoop();
    void remoteControlWorkerLoop();

    void handleHttpClient(int clientFd);
    void handleRemoteClient(int clientFd);

    std::string buildSessionJson();
    std::string buildStatusJson();
    bool applyParameterFromWeb(uint32_t instanceId, uint32_t paramId, float value);

    // RFC 6455 WebSocket Handshake and Framing
    bool doWebSocketHandshake(int clientFd, const std::string& requestHeaders);
    void broadcastWebSocketTelemetry();
    void handleWebSocketFrame(int clientFd, const uint8_t* payload, size_t length);

    std::atomic<bool> isRunning_{ false };
    std::atomic<bool> isMasterHost_{ false };
    int httpPort_{ 8030 };
    int remotePort_{ 8032 };
    int serverFd_{ -1 };
    int remoteFd_{ -1 };

    std::thread serverThread_;
    std::thread remoteThread_;
    std::thread telemetryBroadcastThread_;

    std::mutex wsClientsMutex_;
    std::unordered_set<int> wsClients_;
};

} // namespace wbs::web
