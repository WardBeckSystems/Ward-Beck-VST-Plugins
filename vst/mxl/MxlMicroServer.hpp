#pragma once

#include "MxlAudioBridge.hpp"
#include "MxlDomainManager.hpp"

#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <sstream>
#include <iostream>
#include <mutex>
#include <unordered_set>
#include <cstring>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>

namespace wbs::mxl {

class MxlMicroServer {
public:
    MxlMicroServer(MxlAudioBridge& bridge, MxlDomainManager& domainMgr, int httpPort = 8040)
        : bridge_(bridge), domainMgr_(domainMgr), httpPort_(httpPort)
    {
    }

    ~MxlMicroServer() {
        stop();
    }

    bool start() {
        if (isRunning_.load()) return true;

        serverFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (serverFd_ < 0) {
            std::cerr << "❌ Failed to create micro-server socket\n";
            return false;
        }

        int opt = 1;
        ::setsockopt(serverFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(static_cast<uint16_t>(httpPort_));

        if (::bind(serverFd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
            std::cerr << "⚠️ Port " << httpPort_ << " unavailable for MXL Micro-Server. Trying fallback port " << (httpPort_ + 1) << "...\n";
            httpPort_++;
            addr.sin_port = htons(static_cast<uint16_t>(httpPort_));
            if (::bind(serverFd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
                std::cerr << "❌ Failed to bind micro-server socket on port " << httpPort_ << "\n";
                ::close(serverFd_);
                serverFd_ = -1;
                return false;
            }
        }

        if (::listen(serverFd_, 16) < 0) {
            std::cerr << "❌ Failed to listen on socket\n";
            ::close(serverFd_);
            serverFd_ = -1;
            return false;
        }

        isRunning_.store(true);
        serverThread_ = std::thread(&MxlMicroServer::serverWorkerLoop, this);

        std::cout << "  ✓ WBS MXL Micro-Server HTTP REST API online at http://0.0.0.0:" << httpPort_ << "\n";
        return true;
    }

    void stop() {
        if (!isRunning_.load()) return;
        isRunning_.store(false);

        if (serverFd_ >= 0) {
            ::shutdown(serverFd_, SHUT_RDWR);
            ::close(serverFd_);
            serverFd_ = -1;
        }

        if (serverThread_.joinable()) {
            serverThread_.join();
        }
    }

    int getPort() const noexcept { return httpPort_; }

private:
    void serverWorkerLoop() {
        while (isRunning_.load()) {
            sockaddr_in clientAddr{};
            socklen_t clientLen = sizeof(clientAddr);
            int clientFd = ::accept(serverFd_, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
            if (clientFd < 0) {
                if (!isRunning_.load()) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }

            // Handle HTTP client request in worker thread or synchronously for simplicity
            handleClient(clientFd);
            ::close(clientFd);
        }
    }

    void handleClient(int clientFd) {
        char buffer[4096];
        ssize_t bytesRead = ::recv(clientFd, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) return;
        buffer[bytesRead] = '\0';

        std::string request(buffer, bytesRead);
        std::string method, path;
        {
            std::istringstream iss(request);
            iss >> method >> path;
        }

        // Extract body if POST
        std::string body;
        size_t bodyPos = request.find("\r\n\r\n");
        if (bodyPos != std::string::npos) {
            body = request.substr(bodyPos + 4);
        }

        std::string responseContent;
        std::string contentType = "application/json";
        int statusCode = 200;

        // Route endpoints
        if (path == "/health" || path == "/ready") {
            responseContent = "{\"status\":\"ok\",\"service\":\"wbs-mxl-microserver\",\"healthy\":true}\n";
        } else if (path == "/api/status") {
            responseContent = buildStatusJson();
        } else if (path == "/api/mxl/domain") {
            responseContent = buildDomainJson();
        } else if (path == "/api/mxl/flows") {
            responseContent = buildFlowsJson();
        } else if (path == "/api/dsp/modules") {
            responseContent = buildModulesJson();
        } else if (path == "/api/dsp/meters") {
            responseContent = buildMetersJson();
        } else if (path == "/api/mxl/subscribe" && method == "POST") {
            std::string flowId = parseJsonStringField(body, "flowId");
            bool ok = false;
            if (!flowId.empty()) {
                ok = bridge_.subscribeInputFlow(flowId);
            }
            responseContent = ok ? "{\"success\":true,\"subscribed\":\"" + flowId + "\"}\n"
                                 : "{\"success\":false,\"error\":\"Failed to subscribe to flow\"}\n";
        } else if (path == "/api/dsp/select" && method == "POST") {
            int modIdx = parseJsonIntField(body, "moduleIndex", -1);
            int rack = parseJsonIntField(body, "rack", -1);
            if (rack >= 0) {
                bridge_.setRackMode(rack != 0);
            }
            if (modIdx >= 0) {
                bridge_.selectModule(static_cast<uint32_t>(modIdx));
            }
            responseContent = "{\"success\":true,\"moduleIndex\":" + std::to_string(bridge_.getActiveModuleIndex()) +
                              ",\"rackMode\":" + (bridge_.isRackMode() ? "true" : "false") + "}\n";
        } else if (path == "/api/dsp/bypass" && method == "POST") {
            int bypass = parseJsonIntField(body, "bypass", -1);
            if (bypass >= 0) {
                bridge_.setBypass(bypass != 0);
            }
            responseContent = "{\"success\":true,\"bypassed\":" + std::string(bridge_.isBypassed() ? "true" : "false") + "}\n";
        } else if (path == "/api/mxl/testgen" && method == "POST") {
            int active = parseJsonIntField(body, "active", -1);
            int freq = parseJsonIntField(body, "freq", -1);
            if (active >= 0) bridge_.setTestGenActive(active != 0);
            if (freq > 0) bridge_.setTestGenFrequency(static_cast<float>(freq));
            responseContent = "{\"success\":true,\"testGenActive\":" + std::string(bridge_.isTestGenActive() ? "true" : "false") + "}\n";
        } else if (path == "/" || path == "/index.html") {
            contentType = "text/html; charset=utf-8";
            responseContent = buildDashboardHtml();
        } else {
            statusCode = 404;
            responseContent = "{\"error\":\"Not Found\"}\n";
        }

        std::ostringstream response;
        response << "HTTP/1.1 " << statusCode << " " << (statusCode == 200 ? "OK" : "Not Found") << "\r\n";
        response << "Content-Type: " << contentType << "\r\n";
        response << "Content-Length: " << responseContent.size() << "\r\n";
        response << "Access-Control-Allow-Origin: *\r\n";
        response << "Connection: close\r\n\r\n";
        response << responseContent;

        std::string respStr = response.str();
        ::send(clientFd, respStr.data(), respStr.size(), 0);
    }

    std::string buildStatusJson() {
        MeterLevels m = bridge_.getMeters();
        std::ostringstream oss;
        oss << "{\n";
        oss << "  \"service\": \"Ward-Beck Systems MXL DSP Micro-Server\",\n";
        oss << "  \"version\": \"1.0.0\",\n";
        oss << "  \"domain\": \"" << domainMgr_.getDomainPath().string() << "\",\n";
        oss << "  \"inputFlowId\": \"" << bridge_.getInputFlowId() << "\",\n";
        oss << "  \"outputFlowId\": \"" << bridge_.getOutputFlowId() << "\",\n";
        oss << "  \"activeModuleIndex\": " << bridge_.getActiveModuleIndex() << ",\n";
        oss << "  \"rackMode\": " << (bridge_.isRackMode() ? "true" : "false") << ",\n";
        oss << "  \"bypassed\": " << (bridge_.isBypassed() ? "true" : "false") << ",\n";
        oss << "  \"testGenActive\": " << (bridge_.isTestGenActive() ? "true" : "false") << ",\n";
        oss << "  \"totalFrames\": " << bridge_.getFramesProcessed() << ",\n";
        oss << "  \"meters\": {\n";
        oss << "    \"peakInL\": " << m.peakInL << ",\n";
        oss << "    \"peakInR\": " << m.peakInR << ",\n";
        oss << "    \"peakOutL\": " << m.peakOutL << ",\n";
        oss << "    \"peakOutR\": " << m.peakOutR << ",\n";
        oss << "    \"rmsOutL\": " << m.rmsOutL << ",\n";
        oss << "    \"rmsOutR\": " << m.rmsOutR << ",\n";
        oss << "    \"gainReductionDb\": " << m.gainReductionDb << "\n";
        oss << "  }\n";
        oss << "}\n";
        return oss.str();
    }

    std::string buildDomainJson() {
        std::ostringstream oss;
        oss << "{\n";
        oss << "  \"domainPath\": \"" << domainMgr_.getDomainPath().string() << "\",\n";
        oss << "  \"exists\": true\n";
        oss << "}\n";
        return oss.str();
    }

    std::string buildFlowsJson() {
        auto flows = domainMgr_.discoverFlows();
        std::ostringstream oss;
        oss << "[\n";
        for (size_t i = 0; i < flows.size(); ++i) {
            const auto& f = flows[i];
            oss << "  {\n";
            oss << "    \"id\": \"" << f.flowId << "\",\n";
            oss << "    \"label\": \"" << f.descriptor.label << "\",\n";
            oss << "    \"isAudio\": " << (f.isAudio ? "true" : "false") << ",\n";
            oss << "    \"isActive\": " << (f.isActive ? "true" : "false") << ",\n";
            oss << "    \"channelCount\": " << f.channelCount << ",\n";
            oss << "    \"sampleRate\": " << f.sampleRate << ",\n";
            oss << "    \"headIndex\": " << f.headIndex << ",\n";
            oss << "    \"lastWriteTime\": " << f.lastWriteTime << "\n";
            oss << "  }" << (i + 1 < flows.size() ? "," : "") << "\n";
        }
        oss << "]\n";
        return oss.str();
    }

    std::string buildModulesJson() {
        uint32_t count = wbs::clap::getModuleCount();
        std::ostringstream oss;
        oss << "[\n";
        for (uint32_t i = 0; i < count; ++i) {
            const auto* desc = wbs::clap::getDescriptor(i);
            oss << "  {\n";
            oss << "    \"index\": " << i << ",\n";
            oss << "    \"id\": \"" << (desc ? desc->id : "") << "\",\n";
            oss << "    \"name\": \"" << (desc ? desc->name : "") << "\",\n";
            oss << "    \"description\": \"" << (desc ? desc->description : "") << "\"\n";
            oss << "  }" << (i + 1 < count ? "," : "") << "\n";
        }
        oss << "]\n";
        return oss.str();
    }

    std::string buildMetersJson() {
        MeterLevels m = bridge_.getMeters();
        std::ostringstream oss;
        oss << "{\n";
        oss << "  \"peakInL\": " << m.peakInL << ",\n";
        oss << "  \"peakInR\": " << m.peakInR << ",\n";
        oss << "  \"peakOutL\": " << m.peakOutL << ",\n";
        oss << "  \"peakOutR\": " << m.peakOutR << ",\n";
        oss << "  \"rmsOutL\": " << m.rmsOutL << ",\n";
        oss << "  \"rmsOutR\": " << m.rmsOutR << ",\n";
        oss << "  \"gainReductionDb\": " << m.gainReductionDb << "\n";
        oss << "}\n";
        return oss.str();
    }

    std::string buildDashboardHtml() {
        return R"rawhtml(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Ward-Beck Systems | MXL DSP Micro-Server</title>
<style>
  :root {
    --bg-dark: #0f141c;
    --card-bg: #18202c;
    --card-border: #2c384a;
    --accent-blue: #0099ff;
    --accent-gold: #f5a623;
    --accent-green: #00e676;
    --text-main: #e2e8f0;
    --text-dim: #94a3b8;
  }
  body {
    margin: 0; padding: 24px;
    background: var(--bg-dark);
    color: var(--text-main);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, monospace;
  }
  .header {
    display: flex; justify-content: space-between; align-items: center;
    border-bottom: 2px solid var(--accent-gold); padding-bottom: 16px; margin-bottom: 24px;
  }
  .badge {
    background: #00e67622; color: var(--accent-green);
    border: 1px solid var(--accent-green); border-radius: 4px;
    padding: 4px 8px; font-size: 12px; font-weight: bold;
  }
  .grid {
    display: grid; grid-template-columns: repeat(auto-fit, minmax(360px, 1fr));
    gap: 20px;
  }
  .card {
    background: var(--card-bg); border: 1px solid var(--card-border);
    border-radius: 8px; padding: 20px; box-shadow: 0 4px 12px rgba(0,0,0,0.4);
  }
  h2 { margin-top: 0; font-size: 16px; color: var(--accent-gold); text-transform: uppercase; letter-spacing: 1px; }
  .meter-bar {
    height: 14px; background: #000; border-radius: 3px; overflow: hidden; margin-bottom: 8px;
    border: 1px solid #334155; position: relative;
  }
  .meter-fill {
    height: 100%; width: 0%; transition: width 0.05s linear;
    background: linear-gradient(to right, #00e676 60%, #ffd600 85%, #ff1744 100%);
  }
  button, select {
    background: #1e293b; color: #fff; border: 1px solid #475569;
    padding: 8px 14px; border-radius: 4px; cursor: pointer; font-family: inherit; font-size: 13px;
  }
  button:hover { background: var(--accent-blue); border-color: var(--accent-blue); }
  .btn-gold { background: #d97706; }
  .btn-gold:hover { background: #f59e0b; }
  .flow-item {
    padding: 10px; margin-bottom: 8px; background: #0f172a; border-radius: 4px;
    border-left: 3px solid var(--accent-blue); display: flex; justify-content: space-between; align-items: center;
  }
  pre { background: #0b0f19; padding: 12px; border-radius: 6px; font-size: 12px; overflow-x: auto; color: #38bdf8; }
</style>
</head>
<body>
  <div class="header">
    <div>
      <h1 style="margin:0; font-size: 24px; color: #fff;">Ward-Beck Systems &mdash; MXL DSP Micro-Server</h1>
      <span style="color: var(--text-dim); font-size: 13px;">Dynamic Media Facility (DMF) Media Exchange Layer Audio Host</span>
    </div>
    <div>
      <span class="badge" id="status-badge">● LIVE MICRO-SERVER</span>
    </div>
  </div>

  <div class="grid">
    <!-- Flow Routing Card -->
    <div class="card">
      <h2>MXL Flow Routing</h2>
      <div style="font-size: 13px; margin-bottom: 12px;">
        <div><strong>Input Flow:</strong> <span id="in-flow-id" style="color: #38bdf8;">None (Test Gen Active)</span></div>
        <div style="margin-top: 4px;"><strong>Output Flow:</strong> <span id="out-flow-id" style="color: #4ade80;">Active</span></div>
      </div>
      <div style="margin-bottom: 16px;">
        <button onclick="refreshFlows()">Refresh Available Flows</button>
        <button onclick="toggleTestGen()" id="btn-testgen">Toggle Test Gen</button>
      </div>
      <div id="flow-list">Scanning domain...</div>
    </div>

    <!-- DSP Module Selection & Control -->
    <div class="card">
      <h2>DSP Processor Engine</h2>
      <div style="margin-bottom: 14px;">
        <label style="font-size:13px; display:block; margin-bottom:6px;">Select Ward-Beck Hardware Module:</label>
        <select id="module-select" onchange="switchModule()" style="width: 100%;"></select>
      </div>
      <div style="display:flex; gap: 10px; margin-bottom: 16px;">
        <button onclick="toggleRack()" id="btn-rack">Rack Mode: OFF</button>
        <button onclick="toggleBypass()" id="btn-bypass">Bypass: OFF</button>
      </div>
      <div style="font-size: 12px; color: var(--text-dim);">
        All 13 Ward-Beck analog console modules (M402, M404, M406, M462, M480, M4141, etc.) running zero-copy 32-bit floating point DSP.
      </div>
    </div>

    <!-- Real-Time Telemetry & Metering -->
    <div class="card">
      <h2>Real-Time Metering</h2>
      <div style="font-size: 12px; margin-bottom: 4px;">Input Peak (L / R)</div>
      <div class="meter-bar"><div class="meter-fill" id="meter-in-l"></div></div>
      <div class="meter-bar"><div class="meter-fill" id="meter-in-r"></div></div>

      <div style="font-size: 12px; margin-top: 12px; margin-bottom: 4px;">Output Peak (L / R)</div>
      <div class="meter-bar"><div class="meter-fill" id="meter-out-l"></div></div>
      <div class="meter-bar"><div class="meter-fill" id="meter-out-r"></div></div>

      <div style="margin-top: 14px; font-size: 13px;">
        <span><strong>Frames Processed:</strong> <span id="frames-counter">0</span></span>
      </div>
    </div>
  </div>

<script>
let curStatus = {};

async function fetchStatus() {
  try {
    const res = await fetch('/api/status');
    curStatus = await res.json();
    document.getElementById('in-flow-id').innerText = curStatus.inputFlowId || 'None (Test Gen)';
    document.getElementById('out-flow-id').innerText = curStatus.outputFlowId;
    document.getElementById('btn-rack').innerText = 'Rack Mode: ' + (curStatus.rackMode ? 'ON' : 'OFF');
    document.getElementById('btn-bypass').innerText = 'Bypass: ' + (curStatus.bypassed ? 'ON' : 'OFF');
    document.getElementById('btn-testgen').innerText = curStatus.testGenActive ? 'Test Gen: Active' : 'Enable Test Gen';
    document.getElementById('frames-counter').innerText = curStatus.totalFrames.toLocaleString();

    // Meters
    const inL = Math.min(100, (curStatus.meters.peakInL * 100));
    const inR = Math.min(100, (curStatus.meters.peakInR * 100));
    const outL = Math.min(100, (curStatus.meters.peakOutL * 100));
    const outR = Math.min(100, (curStatus.meters.peakOutR * 100));
    document.getElementById('meter-in-l').style.width = inL + '%';
    document.getElementById('meter-in-r').style.width = inR + '%';
    document.getElementById('meter-out-l').style.width = outL + '%';
    document.getElementById('meter-out-r').style.width = outR + '%';
  } catch(e) {}
}

async function loadModules() {
  try {
    const res = await fetch('/api/dsp/modules');
    const mods = await res.json();
    const sel = document.getElementById('module-select');
    sel.innerHTML = '';
    mods.forEach(m => {
      const opt = document.createElement('option');
      opt.value = m.index;
      opt.innerText = `[Slot ${m.index}] ${m.name}`;
      if (curStatus.activeModuleIndex === m.index) opt.selected = true;
      sel.appendChild(opt);
    });
  } catch(e) {}
}

async function refreshFlows() {
  const container = document.getElementById('flow-list');
  try {
    const res = await fetch('/api/mxl/flows');
    const flows = await res.json();
    if (flows.length === 0) {
      container.innerHTML = '<div style="color: #64748b; font-size: 13px;">No other active flows found in domain.</div>';
      return;
    }
    container.innerHTML = '';
    flows.forEach(f => {
      const div = document.createElement('div');
      div.className = 'flow-item';
      div.innerHTML = `
        <div>
          <div style="font-weight: bold; font-size: 13px;">${f.label || f.id}</div>
          <div style="font-size: 11px; color: #94a3b8;">${f.channelCount}ch @ ${f.sampleRate}Hz &bull; ID: ${f.id.substring(0,8)}...</div>
        </div>
        <button onclick="subscribeFlow('${f.id}')" style="padding: 4px 10px; font-size: 11px;">Connect</button>
      `;
      container.appendChild(div);
    });
  } catch(e) {
    container.innerText = 'Failed to load flows.';
  }
}

async function subscribeFlow(id) {
  await fetch('/api/mxl/subscribe', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ flowId: id })
  });
  fetchStatus();
}

async function switchModule() {
  const idx = parseInt(document.getElementById('module-select').value);
  await fetch('/api/dsp/select', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ moduleIndex: idx })
  });
  fetchStatus();
}

async function toggleRack() {
  await fetch('/api/dsp/select', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ rack: curStatus.rackMode ? 0 : 1 })
  });
  fetchStatus();
}

async function toggleBypass() {
  await fetch('/api/dsp/bypass', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ bypass: curStatus.bypassed ? 0 : 1 })
  });
  fetchStatus();
}

async function toggleTestGen() {
  await fetch('/api/mxl/testgen', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ active: curStatus.testGenActive ? 0 : 1 })
  });
  fetchStatus();
}

setInterval(fetchStatus, 250);
fetchStatus().then(loadModules);
refreshFlows();
</script>
</body>
</html>
)rawhtml";
    }

    std::string parseJsonStringField(const std::string& json, const std::string& key) {
        auto pos = json.find("\"" + key + "\"");
        if (pos == std::string::npos) return "";
        auto colon = json.find(':', pos);
        if (colon == std::string::npos) return "";
        auto q1 = json.find('"', colon);
        if (q1 == std::string::npos) return "";
        auto q2 = json.find('"', q1 + 1);
        if (q2 == std::string::npos) return "";
        return json.substr(q1 + 1, q2 - q1 - 1);
    }

    int parseJsonIntField(const std::string& json, const std::string& key, int defaultVal) {
        auto pos = json.find("\"" + key + "\"");
        if (pos == std::string::npos) return defaultVal;
        auto colon = json.find(':', pos);
        if (colon == std::string::npos) return defaultVal;
        try {
            size_t p = colon + 1;
            while (p < json.size() && (json[p] == ' ' || json[p] == '\t')) p++;
            return std::stoi(json.substr(p));
        } catch (...) {
            return defaultVal;
        }
    }

    MxlAudioBridge& bridge_;
    MxlDomainManager& domainMgr_;
    int httpPort_{ 8040 };
    int serverFd_{ -1 };
    std::atomic<bool> isRunning_{ false };
    std::thread serverThread_;
};

} // namespace wbs::mxl
