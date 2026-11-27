#include "EmbeddedWebServer.hpp"
#include "PluginTelemetryShm.hpp"
#include "ModuleGuiLayouts.hpp"
#include "SharedGraphicsCore.hpp"
#include "MatrixBridge.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <chrono>
#include <algorithm>
#include <csignal>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>

namespace wbs::web {

namespace {

// ============================================================================
// RFC 3174 SHA-1 & Base64 Encoder for WebSocket RFC 6455 Handshake
// ============================================================================

uint32_t rol(uint32_t value, size_t bits) {
    return (value << bits) | (value >> (32 - bits));
}

std::string sha1Raw(const std::string& input) {
    uint32_t h0 = 0x67452301;
    uint32_t h1 = 0xEFCDAB89;
    uint32_t h2 = 0x98BADCFE;
    uint32_t h3 = 0x10325476;
    uint32_t h4 = 0xC3D2E1F0;

    std::vector<uint8_t> msg(input.begin(), input.end());
    uint64_t origBits = static_cast<uint64_t>(msg.size()) * 8;

    msg.push_back(0x80);
    while ((msg.size() % 64) != 56) {
        msg.push_back(0x00);
    }

    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<uint8_t>((origBits >> (i * 8)) & 0xFF));
    }

    for (size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(msg[chunk + i * 4 + 0]) << 24) |
                   (static_cast<uint32_t>(msg[chunk + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(msg[chunk + i * 4 + 2]) << 8)  |
                   (static_cast<uint32_t>(msg[chunk + i * 4 + 3]));
        }
        for (int i = 16; i < 80; ++i) {
            w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }

        uint32_t a = h0;
        uint32_t b = h1;
        uint32_t c = h2;
        uint32_t d = h3;
        uint32_t e = h4;

        for (int i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }

            uint32_t temp = rol(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = temp;
        }

        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
    }

    std::string digest;
    digest.resize(20);
    uint32_t h[5] = { h0, h1, h2, h3, h4 };
    for (int i = 0; i < 5; ++i) {
        digest[i * 4 + 0] = static_cast<char>((h[i] >> 24) & 0xFF);
        digest[i * 4 + 1] = static_cast<char>((h[i] >> 16) & 0xFF);
        digest[i * 4 + 2] = static_cast<char>((h[i] >> 8) & 0xFF);
        digest[i * 4 + 3] = static_cast<char>(h[i] & 0xFF);
    }
    return digest;
}

std::string base64Encode(const std::string& in) {
    static const char* tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    int val = 0, valb = -6;
    for (uint8_t c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(tbl[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(tbl[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

void setNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }
}

} // anonymous namespace

bool EmbeddedWebServer::startIfMaster(int primaryHttpPort, int tcpRemotePort) {
    if (isRunning_.load()) return true;

    httpPort_ = primaryHttpPort;
    remotePort_ = tcpRemotePort;

    // Ignore SIGPIPE so disconnected sockets don't kill the DAW process
    signal(SIGPIPE, SIG_IGN);

    // 1. Try binding HTTP port (8030)
    serverFd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd_ < 0) {
        return false;
    }

    int opt = 1;
    setsockopt(serverFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(httpPort_));

    if (bind(serverFd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        // Port is already bound by another plugin instance in the REAPER session or daemon.
        // That existing master will host the web view and aggregate our telemetry!
        close(serverFd_);
        serverFd_ = -1;
        isMasterHost_ = false;
        return false;
    }

    if (listen(serverFd_, 32) < 0) {
        close(serverFd_);
        serverFd_ = -1;
        isMasterHost_ = false;
        return false;
    }

    setNonBlocking(serverFd_);

    // 2. Try binding Remote Control TCP port (8032)
    remoteFd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (remoteFd_ >= 0) {
        setsockopt(remoteFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        sockaddr_in rAddr{};
        rAddr.sin_family = AF_INET;
        rAddr.sin_addr.s_addr = INADDR_ANY;
        rAddr.sin_port = htons(static_cast<uint16_t>(remotePort_));
        if (bind(remoteFd_, reinterpret_cast<sockaddr*>(&rAddr), sizeof(rAddr)) >= 0) {
            listen(remoteFd_, 16);
            setNonBlocking(remoteFd_);
        } else {
            close(remoteFd_);
            remoteFd_ = -1;
        }
    }

    isRunning_ = true;
    isMasterHost_ = true;

    std::cout << "\n=================================================================\n";
    std::cout << " 🌐 WBS EMBEDDED CONSOLE WEB SERVER HOSTED BY VST PLUGIN\n";
    std::cout << "=================================================================\n";
    std::cout << "  Web Console URL:    http://127.0.0.1:" << httpPort_ << "/\n";
    std::cout << "  Aggregated Session: http://127.0.0.1:" << httpPort_ << "/api/session\n";
    std::cout << "  WebSocket Stream:   ws://127.0.0.1:" << httpPort_ << "/ws\n";
    if (remoteFd_ >= 0) {
        std::cout << "  Remote Control TCP: tcp://127.0.0.1:" << remotePort_ << "\n";
    }
    std::cout << "=================================================================\n\n";

    // Start background listener threads
    serverThread_ = std::thread(&EmbeddedWebServer::serverWorkerLoop, this);
    if (remoteFd_ >= 0) {
        remoteThread_ = std::thread(&EmbeddedWebServer::remoteControlWorkerLoop, this);
    }
    telemetryBroadcastThread_ = std::thread(&EmbeddedWebServer::broadcastWebSocketTelemetry, this);

    return true;
}

void EmbeddedWebServer::stop() {
    if (!isRunning_.exchange(false)) return;

    if (serverFd_ >= 0) {
        close(serverFd_);
        serverFd_ = -1;
    }
    if (remoteFd_ >= 0) {
        close(remoteFd_);
        remoteFd_ = -1;
    }

    {
        std::lock_guard<std::mutex> lock(wsClientsMutex_);
        for (int fd : wsClients_) {
            close(fd);
        }
        wsClients_.clear();
    }

    if (serverThread_.joinable()) serverThread_.join();
    if (remoteThread_.joinable()) remoteThread_.join();
    if (telemetryBroadcastThread_.joinable()) telemetryBroadcastThread_.join();
}

void EmbeddedWebServer::serverWorkerLoop() {
    std::vector<pollfd> fds;

    while (isRunning_.load()) {
        fds.clear();
        pollfd p{};
        p.fd = serverFd_;
        p.events = POLLIN;
        fds.push_back(p);

        {
            std::lock_guard<std::mutex> lock(wsClientsMutex_);
            for (int cfd : wsClients_) {
                pollfd cp{};
                cp.fd = cfd;
                cp.events = POLLIN | POLLERR | POLLHUP;
                fds.push_back(cp);
            }
        }

        int ret = poll(fds.data(), fds.size(), 20); // 20ms poll
        if (ret <= 0) continue;

        // Check new HTTP incoming connection
        if (fds[0].revents & POLLIN) {
            sockaddr_in clientAddr{};
            socklen_t clientLen = sizeof(clientAddr);
            int clientFd = accept(serverFd_, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
            if (clientFd >= 0) {
                struct timeval tv{};
                tv.tv_sec = 2;
                tv.tv_usec = 0;
                setsockopt(clientFd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
                setsockopt(clientFd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
                handleHttpClient(clientFd);
            }
        }

        // Check WebSocket clients
        std::vector<int> toRemove;
        for (size_t i = 1; i < fds.size(); ++i) {
            int cfd = fds[i].fd;
            if (fds[i].revents & (POLLERR | POLLHUP)) {
                toRemove.push_back(cfd);
                continue;
            }

            if (fds[i].revents & POLLIN) {
                uint8_t buf[2048];
                ssize_t bytes = recv(cfd, buf, sizeof(buf), 0);
                if (bytes <= 0) {
                    toRemove.push_back(cfd);
                } else {
                    handleWebSocketFrame(cfd, buf, static_cast<size_t>(bytes));
                }
            }
        }

        if (!toRemove.empty()) {
            std::lock_guard<std::mutex> lock(wsClientsMutex_);
            for (int cfd : toRemove) {
                wsClients_.erase(cfd);
                close(cfd);
            }
        }
    }
}

void EmbeddedWebServer::handleHttpClient(int clientFd) {
    char buf[4096];
    ssize_t bytes = recv(clientFd, buf, sizeof(buf) - 1, 0);
    if (bytes <= 0) {
        close(clientFd);
        return;
    }
    buf[bytes] = '\0';
    std::string req(buf);

    // 1. WebSocket Upgrade Check
    if (req.find("Upgrade: websocket") != std::string::npos || req.find("Upgrade: WebSocket") != std::string::npos) {
        if (doWebSocketHandshake(clientFd, req)) {
            setNonBlocking(clientFd);
            std::lock_guard<std::mutex> lock(wsClientsMutex_);
            wsClients_.insert(clientFd);
            return;
        }
        close(clientFd);
        return;
    }

    // 2. HTTP Routing
    std::string method = "GET";
    std::string path = "/";
    {
        std::istringstream iss(req);
        iss >> method >> path;
    }

    std::string response;

    if (path == "/api/session" || path == "/api/instances") {
        std::string json = buildSessionJson();
        response = "HTTP/1.1 200 OK\r\n"
                   "Content-Type: application/json\r\n"
                   "Access-Control-Allow-Origin: *\r\n"
                   "Content-Length: " + std::to_string(json.size()) + "\r\n"
                   "Connection: close\r\n\r\n" + json;
    } else if (path == "/api/status") {
        std::string json = buildStatusJson();
        response = "HTTP/1.1 200 OK\r\n"
                   "Content-Type: application/json\r\n"
                   "Access-Control-Allow-Origin: *\r\n"
                   "Content-Length: " + std::to_string(json.size()) + "\r\n"
                   "Connection: close\r\n\r\n" + json;
    } else if (path == "/api/matrix/state" || path == "/api/matrix") {
        auto* ctrl = wbs::r6400::MatrixBridge::getController();
        std::string json = ctrl ? ctrl->getMatrixJson() : "{\"active\":false,\"message\":\"No R6400 matrix online\"}";
        response = "HTTP/1.1 200 OK\r\n"
                   "Content-Type: application/json\r\n"
                   "Access-Control-Allow-Origin: *\r\n"
                   "Content-Length: " + std::to_string(json.size()) + "\r\n"
                   "Connection: close\r\n\r\n" + json;
    } else if (path == "/api/matrix/command" && method == "POST") {
        size_t bodyPos = req.find("\r\n\r\n");
        bool ok = false;
        if (bodyPos != std::string::npos) {
            std::string body = req.substr(bodyPos + 4);
            auto* ctrl = wbs::r6400::MatrixBridge::getController();
            if (ctrl) {
                ok = ctrl->executeCommand(body);
            }
        }
        std::string resBody = ok ? "{\"status\":\"ok\"}" : "{\"status\":\"error\"}";
        response = "HTTP/1.1 200 OK\r\n"
                   "Content-Type: application/json\r\n"
                   "Access-Control-Allow-Origin: *\r\n"
                   "Content-Length: " + std::to_string(resBody.size()) + "\r\n"
                   "Connection: close\r\n\r\n" + resBody;
    } else if (path == "/api/parameter" && method == "POST") {
        // Extract body
        size_t bodyPos = req.find("\r\n\r\n");
        bool ok = false;
        if (bodyPos != std::string::npos) {
            std::string body = req.substr(bodyPos + 4);
            // Parse: instanceId, paramId, value
            uint32_t instId = 0, pId = 0;
            float val = 0.0f;
            if (sscanf(body.c_str(), "{\"instanceId\":%u,\"paramId\":%u,\"value\":%f", &instId, &pId, &val) >= 3 ||
                sscanf(body.c_str(), "{\"instanceId\": %u, \"paramId\": %u, \"value\": %f", &instId, &pId, &val) >= 3) {
                ok = applyParameterFromWeb(instId, pId, val);
            }
        }
        std::string resBody = ok ? "{\"status\":\"ok\"}" : "{\"status\":\"error\"}";
        response = "HTTP/1.1 200 OK\r\n"
                   "Content-Type: application/json\r\n"
                   "Access-Control-Allow-Origin: *\r\n"
                   "Content-Length: " + std::to_string(resBody.size()) + "\r\n"
                   "Connection: close\r\n\r\n" + resBody;
    } else if (path.rfind("/api/render_svg", 0) == 0 || path.rfind("/api/module_svg", 0) == 0) {
        uint32_t modIdx = 0;
        size_t modPos = path.find("module=");
        if (modPos == std::string::npos) modPos = path.find("index=");
        if (modPos != std::string::npos) {
            modIdx = std::clamp(std::atoi(path.c_str() + modPos + (path[modPos] == 'm' ? 7 : 6)), 0, 12);
        }
        const bool cadMode = (path.find("theme=cad") != std::string::npos);
        const bool signalPath = (path.find("signal=1") != std::string::npos);
        const auto theme = cadMode ? wbs::gui::AestheticTheme::TechnicalManualDrawing : wbs::gui::AestheticTheme::PhotoRealisticHardware;

        std::string svg = wbs::gui::SharedGraphicsCore::renderModuleSvg(modIdx, theme, signalPath);
        response = "HTTP/1.1 200 OK\r\n"
                   "Content-Type: image/svg+xml; charset=utf-8\r\n"
                   "Access-Control-Allow-Origin: *\r\n"
                   "Content-Length: " + std::to_string(svg.size()) + "\r\n"
                   "Connection: close\r\n\r\n" + svg;
    } else if (path.rfind("/api/module_layout", 0) == 0 || path.rfind("/api/layout", 0) == 0) {
        uint32_t modIdx = 0;
        size_t modPos = path.find("module=");
        if (modPos == std::string::npos) modPos = path.find("index=");
        if (modPos != std::string::npos) {
            modIdx = std::clamp(std::atoi(path.c_str() + modPos + (path[modPos] == 'm' ? 7 : 6)), 0, 12);
        }
        wbs::gui::PluginGuiModel m = wbs::gui::createPluginGuiModel(modIdx);
        std::ostringstream ss;
        ss << "{"
           << "\"moduleIndex\":" << modIdx << ","
           << "\"width\":" << m.width << ","
           << "\"height\":" << m.height << ","
           << "\"title\":\"" << m.title << "\","
           << "\"subtitle\":\"" << m.subtitle << "\","
           << "\"modelCode\":\"" << m.modelCode << "\","
           << "\"isRackmount\":" << (m.isRackmount ? "true" : "false") << ","
           << "\"isComposite\":" << (m.isCompositeConsole ? "true" : "false") << ","
           << "\"isIntercom\":" << (m.isIntercomStation ? "true" : "false") << ","
           << "\"hasMeters\":" << (m.hasMeters ? "true" : "false") << ","
           << "\"hasEdgewiseMeters\":" << (m.hasEdgewiseMeters ? "true" : "false") << ","
           << "\"hasAnalogMeters\":" << (m.hasAnalogMeters ? "true" : "false") << ","
           << "\"knobs\":[";
        for (size_t i = 0; i < m.knobs.size(); ++i) {
            if (i > 0) ss << ",";
            const auto& k = m.knobs[i];
            ss << "{\"paramId\":" << k.paramId << ",\"label\":\"" << k.label << "\",\"unit\":\"" << k.unit
               << "\",\"cx\":" << k.centerX << ",\"cy\":" << k.centerY << ",\"r\":" << k.radius
               << ",\"min\":" << k.minVal << ",\"max\":" << k.maxVal << ",\"default\":" << k.currentVal
               << ",\"stepped\":" << (k.isStepped ? "true" : "false") << "}";
        }
        ss << "],\"buttons\":[";
        for (size_t i = 0; i < m.buttons.size(); ++i) {
            if (i > 0) ss << ",";
            const auto& b = m.buttons[i];
            ss << "{\"paramId\":" << b.paramId << ",\"label\":\"" << b.label
               << "\",\"x\":" << b.bounds.x << ",\"y\":" << b.bounds.y
               << ",\"w\":" << b.bounds.w << ",\"h\":" << b.bounds.h
               << ",\"latching\":" << (b.style == wbs::gui::ButtonStyle::LatchingPush ? "true" : "false") << "}";
        }
        ss << "],\"faders\":[";
        for (size_t i = 0; i < m.faders.size(); ++i) {
            if (i > 0) ss << ",";
            const auto& f = m.faders[i];
            ss << "{\"paramId\":" << f.paramId << ",\"label\":\"" << f.label
               << "\",\"x\":" << f.trackBounds.x << ",\"y\":" << f.trackBounds.y
               << ",\"w\":" << f.trackBounds.w << ",\"h\":" << f.trackBounds.h
               << ",\"min\":" << f.minVal << ",\"max\":" << f.maxVal << ",\"default\":" << f.currentVal << "}";
        }
        ss << "],\"intercomKeys\":[";
        for (size_t i = 0; i < m.intercomKeys.size(); ++i) {
            if (i > 0) ss << ",";
            const auto& k = m.intercomKeys[i];
            ss << "{\"keyIndex\":" << k.keyIndex << ",\"mnemonic\":\"" << k.mnemonic
               << "\",\"x\":" << k.bounds.x << ",\"y\":" << k.bounds.y
               << ",\"w\":" << k.bounds.w << ",\"h\":" << k.bounds.h
               << ",\"isFunction\":" << (k.isFunctionKey ? "true" : "false") << "}";
        }
        ss << "],\"themeToggleRect\":{\"x\":" << m.themeToggleRect.x << ",\"y\":" << m.themeToggleRect.y
           << ",\"w\":" << m.themeToggleRect.w << ",\"h\":" << m.themeToggleRect.h << "}"
           << ",\"bottomScrewRect\":{\"x\":" << m.bottomScrewRect.x << ",\"y\":" << m.bottomScrewRect.y
           << ",\"w\":" << m.bottomScrewRect.w << ",\"h\":" << m.bottomScrewRect.h << "}"
           << "}";
        std::string jsonStr = ss.str();
        response = "HTTP/1.1 200 OK\r\n"
                   "Content-Type: application/json; charset=utf-8\r\n"
                   "Access-Control-Allow-Origin: *\r\n"
                   "Content-Length: " + std::to_string(jsonStr.size()) + "\r\n"
                   "Connection: close\r\n\r\n" + jsonStr;
    } else {
        // Strip query string for static file path lookup
        std::string cleanPath = path;
        size_t qPos = cleanPath.find('?');
        if (qPos != std::string::npos) {
            cleanPath = cleanPath.substr(0, qPos);
        }

        // Serve Static Files from 2030.env/web/static
        std::string filePath = "/home/anthony/Documents/GitProjects/WBSps.ca/2030.env/web/static";
        if (cleanPath.rfind("/static/", 0) == 0) {
            filePath += cleanPath.substr(7);
        } else if (cleanPath.find('.') != std::string::npos) {
            filePath += cleanPath;
        } else {
            // Single Page Application routing: serve index.html for root, /focus, or clean module slugs (/strip, /m404, etc.)
            filePath += "/index.html";
        }

        std::ifstream file(filePath, std::ios::binary);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            std::string mime = "text/plain";
            if (filePath.find(".html") != std::string::npos) mime = "text/html; charset=utf-8";
            else if (filePath.find(".css") != std::string::npos) mime = "text/css";
            else if (filePath.find(".js") != std::string::npos) mime = "application/javascript";
            else if (filePath.find(".svg") != std::string::npos) mime = "image/svg+xml";

            response = "HTTP/1.1 200 OK\r\n"
                       "Content-Type: " + mime + "\r\n"
                       "Content-Length: " + std::to_string(content.size()) + "\r\n"
                       "Connection: close\r\n\r\n" + content;
        } else {
            // Built-in Minimal Console Fallback
            std::string html = "<!DOCTYPE html><html><head><title>WBS Embedded Console</title></head>"
                               "<body style='background:#111;color:#e6b85c;font-family:sans-serif;padding:30px;'>"
                               "<h1>Ward-Beck Systems 2030 Virtual Console</h1>"
                               "<p>VST Plugin Embedded Web Server Active on port " + std::to_string(httpPort_) + "</p>"
                               "<p><a href='/api/session' style='color:#fff;'>View Aggregated Session JSON</a></p>"
                               "</body></html>";
            response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: " +
                       std::to_string(html.size()) + "\r\nConnection: close\r\n\r\n" + html;
        }
    }

    send(clientFd, response.data(), response.size(), 0);
    close(clientFd);
}

bool EmbeddedWebServer::doWebSocketHandshake(int clientFd, const std::string& requestHeaders) {
    const std::string keyHeader = "Sec-WebSocket-Key: ";
    size_t keyPos = requestHeaders.find(keyHeader);
    if (keyPos == std::string::npos) return false;

    size_t keyEnd = requestHeaders.find("\r\n", keyPos);
    if (keyEnd == std::string::npos) return false;

    std::string key = requestHeaders.substr(keyPos + keyHeader.size(), keyEnd - (keyPos + keyHeader.size()));
    // Trim spaces
    key.erase(std::remove_if(key.begin(), key.end(), ::isspace), key.end());

    const std::string guid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    std::string acceptRaw = sha1Raw(key + guid);
    std::string acceptB64 = base64Encode(acceptRaw);

    std::string response =
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: " + acceptB64 + "\r\n\r\n";

    ssize_t sent = send(clientFd, response.data(), response.size(), 0);
    return (sent > 0);
}

void EmbeddedWebServer::handleWebSocketFrame(int clientFd, const uint8_t* payload, size_t length) {
    if (length < 2) return;

    uint8_t opcode = payload[0] & 0x0F;
    bool isMasked = (payload[1] & 0x80) != 0;
    uint64_t payloadLen = payload[1] & 0x7F;

    size_t offset = 2;
    if (payloadLen == 126) {
        if (length < 4) return;
        payloadLen = (static_cast<uint64_t>(payload[2]) << 8) | payload[3];
        offset = 4;
    } else if (payloadLen == 127) {
        if (length < 10) return;
        payloadLen = 0;
        for (int i = 0; i < 8; ++i) {
            payloadLen = (payloadLen << 8) | payload[2 + i];
        }
        offset = 10;
    }

    if (opcode == 0x8) { // Close frame
        return;
    }

    if (!isMasked || length < offset + 4 + payloadLen) {
        return;
    }

    const uint8_t* mask = payload + offset;
    offset += 4;

    std::string text;
    text.resize(payloadLen);
    for (size_t i = 0; i < payloadLen; ++i) {
        text[i] = static_cast<char>(payload[offset + i] ^ mask[i % 4]);
    }

    // Parse remote parameter command
    if (text.find("\"set_parameter\"") != std::string::npos) {
        uint32_t instId = 0, pId = 0;
        float val = 0.0f;
        size_t posInst = text.find("\"instanceId\":");
        size_t posP = text.find("\"paramId\":");
        size_t posV = text.find("\"value\":");

        if (posInst != std::string::npos && posP != std::string::npos && posV != std::string::npos) {
            instId = static_cast<uint32_t>(std::stoul(text.substr(posInst + 13)));
            pId = static_cast<uint32_t>(std::stoul(text.substr(posP + 10)));
            val = std::stof(text.substr(posV + 8));
            applyParameterFromWeb(instId, pId, val);
        }
    }

    // Parse matrix pub-sub commands from virtual field panels or web UI
    if (text.find("\"matrix_cmd\"") != std::string::npos || text.find("\"action\"") != std::string::npos) {
        auto* ctrl = wbs::r6400::MatrixBridge::getController();
        if (ctrl) {
            ctrl->executeCommand(text);
        }
    }
}

void EmbeddedWebServer::broadcastWebSocketTelemetry() {
    while (isRunning_.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(33)); // ~30 Hz broadcast

        bool hasClients = false;
        {
            std::lock_guard<std::mutex> lock(wsClientsMutex_);
            hasClients = !wsClients_.empty();
        }
        if (!hasClients) continue;

        auto* matrixCtrl = wbs::r6400::MatrixBridge::getController();
        std::string matrixPart = matrixCtrl ? (",\"matrix\":" + matrixCtrl->getMatrixJson()) : "";

        std::string json = "{\"type\":\"telemetry\",\"timestamp\":" +
                           std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                               std::chrono::system_clock::now().time_since_epoch()).count()) +
                           ",\"instances\":" + buildSessionJson() + matrixPart + "}";

        // Prepare RFC 6455 unmasked frame
        std::vector<uint8_t> frame;
        frame.push_back(0x81); // FIN + Text frame
        size_t len = json.size();
        if (len < 126) {
            frame.push_back(static_cast<uint8_t>(len));
        } else if (len <= 0xFFFF) {
            frame.push_back(126);
            frame.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
            frame.push_back(static_cast<uint8_t>(len & 0xFF));
        } else {
            frame.push_back(127);
            for (int i = 7; i >= 0; --i) {
                frame.push_back(static_cast<uint8_t>((len >> (i * 8)) & 0xFF));
            }
        }
        frame.insert(frame.end(), json.begin(), json.end());

        // Broadcast to clients
        std::vector<int> deadClients;
        {
            std::lock_guard<std::mutex> lock(wsClientsMutex_);
            for (int cfd : wsClients_) {
                ssize_t s = send(cfd, frame.data(), frame.size(), MSG_NOSIGNAL);
                if (s <= 0) {
                    deadClients.push_back(cfd);
                }
            }
            for (int cfd : deadClients) {
                wsClients_.erase(cfd);
                close(cfd);
            }
        }
    }
}

std::string EmbeddedWebServer::buildSessionJson() {
    int shmFd = shm_open(wbs::telemetry::kShmName, O_RDWR, 0666);
    if (shmFd < 0) return "[]";

    void* ptr = mmap(nullptr, sizeof(wbs::telemetry::ShmRegistryHeader), PROT_READ, MAP_SHARED, shmFd, 0);
    if (ptr == MAP_FAILED) {
        close(shmFd);
        return "[]";
    }

    auto* hdr = static_cast<wbs::telemetry::ShmRegistryHeader*>(ptr);
    std::ostringstream ss;
    ss << "[";
    bool first = true;

    for (uint32_t i = 0; i < wbs::telemetry::kMaxSlots; ++i) {
        const auto& slot = hdr->slots[i];
        if (slot.active && slot.magic == wbs::telemetry::kSlotMagic) {
            if (kill(slot.pid, 0) != 0) {
                continue; // Process died
            }

            if (!first) ss << ",";
            first = false;

            ss << "{"
               << "\"slotIndex\":" << i << ","
               << "\"instanceId\":" << slot.instanceId << ","
               << "\"pid\":" << slot.pid << ","
               << "\"moduleIndex\":" << slot.moduleIndex << ","
               << "\"title\":\"" << slot.pluginTitle << "\","
               << "\"modelCode\":\"" << slot.modelCode << "\","
               << "\"hostName\":\"" << slot.hostName << "\","
               << "\"sampleRate\":" << slot.sampleRate << ","
               << "\"blockSize\":" << slot.blockSize << ","
               << "\"latencySamples\":" << slot.latencySamples << ","
               << "\"updateSeq\":" << slot.updateSeq << ","
               << "\"meters\":{"
               << "\"peakInL\":" << slot.peakInL << ","
               << "\"peakInR\":" << slot.peakInR << ","
               << "\"peakOutL\":" << slot.peakOutL << ","
               << "\"peakOutR\":" << slot.peakOutR << ","
               << "\"gainReductionDb\":" << slot.gainReductionDb << ","
               << "\"vuL\":" << slot.vuL << ","
               << "\"vuR\":" << slot.vuR << ","
               << "\"ppmL\":" << slot.ppmL << ","
               << "\"ppmR\":" << slot.ppmR << ","
               << "\"correlation\":" << slot.correlation << ","
               << "\"isLocked\":" << (slot.isLocked ? "true" : "false")
               << "},"
               << "\"paramCount\":" << slot.paramCount << ","
               << "\"parameters\":[";

            for (uint32_t p = 0; p < slot.paramCount; ++p) {
                if (p > 0) ss << ",";
                const auto& param = slot.params[p];
                ss << "{"
                   << "\"index\":" << p << ","
                   << "\"id\":" << param.id << ","
                   << "\"name\":\"" << param.name << "\","
                   << "\"module\":\"" << param.module << "\","
                   << "\"unit\":\"" << param.unit << "\","
                   << "\"min\":" << param.minVal << ","
                   << "\"max\":" << param.maxVal << ","
                   << "\"default\":" << param.defVal << ","
                   << "\"flags\":" << param.flags << ","
                   << "\"value\":" << param.currentValue << ","
                   << "\"formatted\":\"" << param.formattedValue << "\""
                   << "}";
            }
            ss << "]}";
        }
    }

    ss << "]";
    munmap(ptr, sizeof(wbs::telemetry::ShmRegistryHeader));
    close(shmFd);
    return ss.str();
}

std::string EmbeddedWebServer::buildStatusJson() {
    std::ostringstream ss;
    ss << "{\"status\":\"online\",\"embeddedInPlugin\":true,"
       << "\"httpPort\":" << httpPort_ << ","
       << "\"remoteTcpPort\":" << remotePort_ << "}";
    return ss.str();
}

bool EmbeddedWebServer::applyParameterFromWeb(uint32_t instanceId, uint32_t paramId, float value) {
    int shmFd = shm_open(wbs::telemetry::kShmName, O_RDWR, 0666);
    if (shmFd < 0) return false;

    void* ptr = mmap(nullptr, sizeof(wbs::telemetry::ShmRegistryHeader), PROT_READ | PROT_WRITE, MAP_SHARED, shmFd, 0);
    if (ptr == MAP_FAILED) {
        close(shmFd);
        return false;
    }

    auto* hdr = static_cast<wbs::telemetry::ShmRegistryHeader*>(ptr);
    bool ok = false;

    for (uint32_t i = 0; i < wbs::telemetry::kMaxSlots; ++i) {
        auto& slot = hdr->slots[i];
        if (slot.active && slot.magic == wbs::telemetry::kSlotMagic && slot.instanceId == instanceId) {
            uint32_t w = slot.commands.writeSeq;
            uint32_t idx = w % wbs::telemetry::kMaxCmdQueue;
            slot.commands.entries[idx].paramId = paramId;
            slot.commands.entries[idx].targetValue = value;
            slot.commands.writeSeq = w + 1;

            // Direct cache update
            for (uint32_t p = 0; p < slot.paramCount; ++p) {
                if (slot.params[p].id == paramId) {
                    slot.params[p].currentValue = value;
                    slot.updateSeq++;
                    break;
                }
            }
            ok = true;
            break;
        }
    }

    munmap(ptr, sizeof(wbs::telemetry::ShmRegistryHeader));
    close(shmFd);
    return ok;
}

void EmbeddedWebServer::remoteControlWorkerLoop() {
    std::vector<pollfd> fds;

    while (isRunning_.load()) {
        fds.clear();
        pollfd p{};
        p.fd = remoteFd_;
        p.events = POLLIN;
        fds.push_back(p);

        int ret = poll(fds.data(), fds.size(), 100);
        if (ret <= 0) continue;

        if (fds[0].revents & POLLIN) {
            sockaddr_in cAddr{};
            socklen_t cLen = sizeof(cAddr);
            int cFd = accept(remoteFd_, reinterpret_cast<sockaddr*>(&cAddr), &cLen);
            if (cFd >= 0) {
                std::thread(&EmbeddedWebServer::handleRemoteClient, this, cFd).detach();
            }
        }
    }
}

void EmbeddedWebServer::handleRemoteClient(int clientFd) {
    std::string welcome = "=== WARD-BECK SYSTEMS REMOTE CONTROL SOCKET (WBS 2030) ===\r\n"
                          "Commands: HELP, SESSION, SET <inst> <param> <val>, GET <inst> <param>, QUIT\r\n> ";
    send(clientFd, welcome.data(), welcome.size(), 0);

    char buf[1024];
    while (isRunning_.load()) {
        ssize_t r = recv(clientFd, buf, sizeof(buf) - 1, 0);
        if (r <= 0) break;
        buf[r] = '\0';
        std::string cmd(buf);
        cmd.erase(std::remove(cmd.begin(), cmd.end(), '\r'), cmd.end());
        cmd.erase(std::remove(cmd.begin(), cmd.end(), '\n'), cmd.end());

        if (cmd == "QUIT" || cmd == "EXIT") {
            break;
        } else if (cmd == "HELP") {
            std::string help = "Commands:\r\n"
                               "  SESSION                   Dump aggregated session JSON\r\n"
                               "  SET <inst_id> <param> <v> Set parameter value\r\n"
                               "  GET <inst_id> <param>     Read parameter\r\n"
                               "  STATUS                    Server info\r\n"
                               "  QUIT                      Close socket\r\n> ";
            send(clientFd, help.data(), help.size(), 0);
        } else if (cmd == "SESSION") {
            std::string sess = buildSessionJson() + "\r\n> ";
            send(clientFd, sess.data(), sess.size(), 0);
        } else if (cmd.rfind("SET ", 0) == 0) {
            uint32_t instId = 0, pId = 0;
            float val = 0.0f;
            if (sscanf(cmd.c_str() + 4, "%u %u %f", &instId, &pId, &val) == 3) {
                bool ok = applyParameterFromWeb(instId, pId, val);
                std::string reply = ok ? "OK: Parameter updated\r\n> " : "ERR: Instance/param not found\r\n> ";
                send(clientFd, reply.data(), reply.size(), 0);
            } else {
                std::string reply = "ERR: Usage: SET <inst_id> <param_id> <val>\r\n> ";
                send(clientFd, reply.data(), reply.size(), 0);
            }
        } else if (cmd.rfind("GET ", 0) == 0) {
            uint32_t instId = 0, pId = 0;
            if (sscanf(cmd.c_str() + 4, "%u %u", &instId, &pId) == 2) {
                int shmFd = shm_open(wbs::telemetry::kShmName, O_RDONLY, 0666);
                bool found = false;
                std::string reply;
                if (shmFd >= 0) {
                    void* ptr = mmap(nullptr, sizeof(wbs::telemetry::ShmRegistryHeader), PROT_READ, MAP_SHARED, shmFd, 0);
                    if (ptr != MAP_FAILED) {
                        auto* hdr = static_cast<wbs::telemetry::ShmRegistryHeader*>(ptr);
                        for (uint32_t i = 0; i < wbs::telemetry::kMaxSlots; ++i) {
                            auto& slot = hdr->slots[i];
                            if (slot.active && slot.magic == wbs::telemetry::kSlotMagic && slot.instanceId == instId) {
                                for (uint32_t p = 0; p < slot.paramCount; ++p) {
                                    if (slot.params[p].id == pId) {
                                        reply = "OK: " + std::to_string(slot.params[p].currentValue) + " " + std::string(slot.params[p].formattedValue) + "\r\n> ";
                                        found = true;
                                        break;
                                    }
                                }
                                break;
                            }
                        }
                        munmap(ptr, sizeof(wbs::telemetry::ShmRegistryHeader));
                    }
                    close(shmFd);
                }
                if (!found) reply = "ERR: Parameter not found\r\n> ";
                send(clientFd, reply.data(), reply.size(), 0);
            } else {
                std::string reply = "ERR: Usage: GET <inst_id> <param_id>\r\n> ";
                send(clientFd, reply.data(), reply.size(), 0);
            }
        } else if (cmd == "STATUS") {
            std::string stat = buildStatusJson() + "\r\n> ";
            send(clientFd, stat.data(), stat.size(), 0);
        } else if (!cmd.empty()) {
            std::string unknown = "UNKNOWN COMMAND. Type HELP for commands.\r\n> ";
            send(clientFd, unknown.data(), unknown.size(), 0);
        }
    }

    close(clientFd);
}

} // namespace wbs::web
