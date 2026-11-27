/**
 * Ward-Beck Systems (WBSps.ca) - 2030 Virtual Console Surface
 * Real-Time Bidirectional Parameter Sync & Audio Metering Engine
 * Full Aggregated Broadcast Desk, Module Zoom Rack & Parameter Matrix
 */

class WbsTelemetryClient {
  constructor() {
    this.ws = null;
    this.instances = [];
    this.activeInstanceId = null;
    this.catalog = [];
    this.offlineModuleIndex = 0;
    this.isConnected = false;
    this.lastPing = 0;
    this.pingMs = 0;

    // Parse URL query parameters and pathname (e.g. /strip or ?module=STRIP or ?instance=... or ?view=focus)
    const urlParams = new URLSearchParams(window.location.search);
    const targetInst = urlParams.get("instance");
    let targetMod = urlParams.get("module") || urlParams.get("channel");
    const reqView = urlParams.get("view");

    // Also parse clean SPA path (e.g. /strip, /m404, /focus, /channel/strip, /r6400, /matrix)
    const cleanPath = window.location.pathname.replace(/^\/+|\/+$/g, "").toLowerCase();
    if (!targetMod && cleanPath && cleanPath !== "index.html") {
      const segs = cleanPath.split("/");
      const lastSeg = segs[segs.length - 1];
      if (lastSeg !== "focus" && lastSeg !== "console" && lastSeg !== "matrix" && lastSeg !== "buckets" && lastSeg !== "router") {
        targetMod = lastSeg.toUpperCase();
      }
    }

    this.initialTargetInstanceId = targetInst ? parseInt(targetInst, 10) : null;
    this.initialTargetModuleCode = targetMod ? targetMod.toUpperCase() : null;

    if (cleanPath === "r6400" || cleanPath === "matrix" || cleanPath === "router" || reqView === "router" || this.initialTargetModuleCode === "R6400") {
      this.viewMode = "router";
    } else if (this.initialTargetInstanceId || this.initialTargetModuleCode || reqView === "focus" || reqView === "channel" || cleanPath === "focus" || cleanPath.startsWith("channel")) {
      this.viewMode = "focus"; // Open directly to JUST that fader and channel!
    } else {
      this.viewMode = "console"; // Default: full aggregated desk
    }
    this.searchFilter = "";
    this.cadTheme = false;
    this.showSignalPath = false;
    this.pod22Variant = "stereo";

    // Drag states
    this.activeKnob = null;   // { instId, paramId, startY, startVal, min, max, step, canvas, badge, isCompact }
    this.activeFader = null;  // { instId, paramId, startY, startVal, min, max, handleEl, badgeEl, trackHeight }
    this.soloInstances = new Set();
    this.muteInstances = new Set();

    // DOM cache for fast meter updates without full re-render
    this.renderedConsoleInstIds = [];
    this.renderedFocusInstId = null;
    this.isRenderingConsole = false;

    this.initElements();
    this.initEvents();
    this.switchViewMode(this.viewMode);
    this.fetchCatalog();
    this.connectWs();
  }

  initElements() {
    // Header telemetry
    this.elStatusDot = document.getElementById("statusDot");
    this.elStatusText = document.getElementById("statusText");
    this.elHeaderWebUrl = document.getElementById("headerWebUrl");
    this.elPingText = document.getElementById("pingText");
    this.elInstanceCount = document.getElementById("instanceCount");
    this.elInstanceTabs = document.getElementById("instanceTabs");
    this.elOfflineBanner = document.getElementById("offlineBanner");
    this.elSelectModule = document.getElementById("selectModule");
    this.elBtnLaunchStandalone = document.getElementById("btnLaunchStandalone");
    this.elBtnRescan = document.getElementById("btnRescanReaper");

    // View switchers
    this.elBtnViewFocus = document.getElementById("btnViewFocus");
    this.elBtnViewBuckets = document.getElementById("btnViewBuckets");
    this.elBtnViewConsole = document.getElementById("btnViewConsole");
    this.elBtnViewModule = document.getElementById("btnViewModule");
    this.elBtnViewRouter = document.getElementById("btnViewRouter");
    this.elBtnViewMatrix = document.getElementById("btnViewMatrix");

    // 0. Dedicated Single Channel Strip Focus Remote
    this.elSingleChannelFocus = document.getElementById("singleChannelFocus");
    this.elConsoleBucketsShell = document.getElementById("consoleBucketsShell");
    this.elChannelFocusStrip = document.getElementById("channelFocusStrip");
    this.elFocusChBadge = document.getElementById("focusChBadge");
    this.elFocusChTitle = document.getElementById("focusChTitle");
    this.elFocusChModel = document.getElementById("focusChModel");
    this.elFocusChHost = document.getElementById("focusChHost");
    this.elBtnFocusPrevCh = document.getElementById("btnFocusPrevCh");
    this.elBtnFocusNextCh = document.getElementById("btnFocusNextCh");
    this.elBtnFocusShowAll = document.getElementById("btnFocusShowAll");

    // 1. Full Console Desk
    this.elFullConsoleDesk = document.getElementById("fullConsoleDesk");
    this.elConsoleChannelsWrap = document.getElementById("consoleChannelsWrap");
    this.elDeskStatsBadge = document.getElementById("deskStatsBadge");

    // 2. Module Zoom Chassis Rack
    this.elChassisRack = document.getElementById("chassisRack");
    this.elModuleTitle = document.getElementById("moduleTitle");
    this.elModuleSubtitle = document.getElementById("moduleSubtitle");
    this.elMetaHost = document.getElementById("metaHost");
    this.elMetaPid = document.getElementById("metaPid");
    this.elMetaRate = document.getElementById("metaRate");
    this.elMetaLatency = document.getElementById("metaLatency");
    this.elKnobsGrid = document.getElementById("knobsGrid");
    this.elSwitchesGrid = document.getElementById("switchesGrid");
    this.elMeterL = document.getElementById("meterL");
    this.elMeterR = document.getElementById("meterR");
    this.elVuReadoutL = document.getElementById("vuReadoutL");
    this.elVuReadoutR = document.getElementById("vuReadoutR");
    this.elCorrNeedle = document.getElementById("corrNeedle");
    this.elCorrValue = document.getElementById("corrValue");
    this.elSchematicSvg = document.getElementById("schematicSvg");
    this.elSchematicCaption = document.getElementById("schematicCaption");

    // 3. Raw Parameters Matrix
    this.elRawParamsCard = document.getElementById("rawParamsCard");
    this.elParamsTableBody = document.getElementById("paramsTableBody");
    this.elSearchInput = document.getElementById("paramSearchInput");

    // 4. R6400 Broadcast Matrix Router & Field Panels
    this.elMatrixRouterShell = document.getElementById("matrixRouterShell");
    this.elCrosspointGridWrap = document.getElementById("crosspointGridWrap");
    this.elFieldPanelsTableBody = document.getElementById("fieldPanelsTableBody");
    this.elFieldSimDestSelect = document.getElementById("fieldSimDestSelect");
    this.elFieldSimSrcSelect = document.getElementById("fieldSimSrcSelect");
    this.elBtnFieldSimTake = document.getElementById("btnFieldSimTake");
    this.elFieldSimStatusLog = document.getElementById("fieldSimStatusLog");
    this.elBtnSimulateFieldPanel = document.getElementById("btnSimulateFieldPanel");
    this.elSalvoButtonsContainer = document.getElementById("salvoButtonsContainer");
    this.elBtnSalvoStoreMode = document.getElementById("btnSalvoStoreMode");
    this.elRouterDestIndexDisplay = document.getElementById("routerDestIndexDisplay");
    this.elRouterDestLabelDisplay = document.getElementById("routerDestLabelDisplay");
    this.elRouterDestLockedBadge = document.getElementById("routerDestLockedBadge");
    this.elRouterSrcIndexDisplay = document.getElementById("routerSrcIndexDisplay");
    this.elRouterSrcLabelDisplay = document.getElementById("routerSrcLabelDisplay");
    this.elRouterTakeModeBadge = document.getElementById("routerTakeModeBadge");
    this.elBtnRouterTake = document.getElementById("btnRouterTake");
    this.elBtnRouterLock = document.getElementById("btnRouterLock");
    this.elBtnRouterDisconnect = document.getElementById("btnRouterDisconnect");
    this.elBtnDestPrev = document.getElementById("btnDestPrev");
    this.elBtnDestNext = document.getElementById("btnDestNext");
    this.elBtnSrcPrev = document.getElementById("btnSrcPrev");
    this.elBtnSrcNext = document.getElementById("btnSrcNext");
    this.elLblArmState = document.getElementById("lblArmState");

    // Pre-build 36-segment LED ladder elements for chassis rack
    this.buildMeterSegments(this.elMeterL, 36);
    this.buildMeterSegments(this.elMeterR, 36);
  }

  buildMeterSegments(parentEl, totalSegs = 36) {
    if (!parentEl) return;
    parentEl.innerHTML = "";
    for (let i = 0; i < totalSegs; i++) {
      const seg = document.createElement("div");
      seg.className = "meter-segment";
      seg.dataset.index = i;
      parentEl.appendChild(seg);
    }
  }

  initEvents() {
    // View mode switching
    if (this.elBtnViewFocus) {
      this.elBtnViewFocus.addEventListener("click", () => this.switchViewMode("focus"));
    }
    if (this.elBtnViewBuckets) {
      this.elBtnViewBuckets.addEventListener("click", () => this.switchViewMode("buckets"));
    }
    if (this.elBtnViewConsole) {
      this.elBtnViewConsole.addEventListener("click", () => this.switchViewMode("console"));
    }
    if (this.elBtnViewModule) {
      this.elBtnViewModule.addEventListener("click", () => this.switchViewMode("module"));
    }
    if (this.elBtnViewRouter) {
      this.elBtnViewRouter.addEventListener("click", () => this.switchViewMode("router"));
    }
    if (this.elBtnViewMatrix) {
      this.elBtnViewMatrix.addEventListener("click", () => this.switchViewMode("matrix"));
    }

    if (this.elBtnFocusPrevCh) {
      this.elBtnFocusPrevCh.addEventListener("click", () => this.stepFocusChannel(-1));
    }
    if (this.elBtnFocusNextCh) {
      this.elBtnFocusNextCh.addEventListener("click", () => this.stepFocusChannel(1));
    }
    if (this.elBtnFocusShowAll) {
      this.elBtnFocusShowAll.addEventListener("click", () => this.switchViewMode("console"));
    }

    // Search filter in matrix view
    if (this.elSearchInput) {
      this.elSearchInput.addEventListener("input", (e) => {
        this.searchFilter = e.target.value.toLowerCase();
        this.renderParamsTable();
      });
    }

    // Header actions
    if (this.elBtnLaunchStandalone) {
      this.elBtnLaunchStandalone.addEventListener("click", () => {
        const modIdx = parseInt(this.elSelectModule ? this.elSelectModule.value : "0", 10);
        this.launchStandalone(modIdx);
      });
    }

    if (this.elBtnRescan) {
      this.elBtnRescan.addEventListener("click", () => {
        this.rescanReaper();
      });
    }

    // Global drag & release tracking for knobs and 100mm faders
    window.addEventListener("mousemove", (e) => this.handleGlobalMouseMove(e));
    window.addEventListener("mouseup", (e) => this.handleGlobalMouseUp(e));

    this.initRouterEvents();
  }

  switchViewMode(mode) {
    this.viewMode = mode;

    // Toggle button active classes
    if (this.elBtnViewFocus) this.elBtnViewFocus.classList.toggle("active", mode === "focus");
    if (this.elBtnViewBuckets) this.elBtnViewBuckets.classList.toggle("active", mode === "buckets");
    if (this.elBtnViewConsole) this.elBtnViewConsole.classList.toggle("active", mode === "console");
    if (this.elBtnViewModule) this.elBtnViewModule.classList.toggle("active", mode === "module");
    if (this.elBtnViewRouter) this.elBtnViewRouter.classList.toggle("active", mode === "router");
    if (this.elBtnViewMatrix) this.elBtnViewMatrix.classList.toggle("active", mode === "matrix");

    // Toggle container visibilities
    if (this.elSingleChannelFocus) this.elSingleChannelFocus.style.display = (mode === "focus") ? "flex" : "none";
    if (this.elConsoleBucketsShell) this.elConsoleBucketsShell.style.display = (mode === "buckets") ? "flex" : "none";
    if (this.elFullConsoleDesk) this.elFullConsoleDesk.style.display = (mode === "console") ? "flex" : "none";
    if (this.elChassisRack) this.elChassisRack.style.display = (mode === "module") ? "block" : "none";
    if (this.elMatrixRouterShell) this.elMatrixRouterShell.style.display = (mode === "router") ? "flex" : "none";
    if (this.elRawParamsCard) this.elRawParamsCard.style.display = (mode === "matrix") ? "block" : "none";

    // Re-render corresponding view
    if (mode === "focus") {
      this.renderChannelFocusView(true);
    } else if (mode === "console") {
      this.renderFullConsoleView(true);
    } else if (mode === "module") {
      this.renderActiveInstance();
    } else if (mode === "router") {
      this.renderMatrixRouterView();
    } else if (mode === "matrix") {
      this.renderParamsTable();
    }
  }

  setPod22Mode(variant) {
    this.pod22Variant = variant;
    const container = document.getElementById("activeModuleFaceplateContainer");
    if (container) container.remove();
    const inst = this.instances.find((i) => i.instanceId === this.activeInstanceId);
    if (inst) {
      this.renderFocusInstance(inst);
    } else {
      this.renderOfflineCatalog();
    }
  }

  async fetchCatalog() {
    try {
      const res = await fetch("/api/catalog");
      if (res.ok) {
        this.catalog = await res.json();
        this.populateModuleSelect();
      }
    } catch (err) {
      console.warn("Failed to fetch module catalog:", err);
    }
  }

  populateModuleSelect() {
    if (!this.elSelectModule || !this.catalog) return;
    this.elSelectModule.innerHTML = "";
    this.catalog.forEach((m) => {
      const opt = document.createElement("option");
      opt.value = m.index;
      opt.textContent = `[${m.code}] ${m.title}`;
      this.elSelectModule.appendChild(opt);
    });
  }

  connectWs() {
    const proto = window.location.protocol === "https:" ? "wss:" : "ws:";
    const wsUrl = `${proto}//${window.location.host}/ws`;

    this.elStatusText.textContent = "Connecting...";
    this.ws = new WebSocket(wsUrl);

    this.ws.onopen = () => {
      this.isConnected = true;
      this.elStatusDot.className = "status-indicator-dot online";
      this.elStatusText.textContent = "LIVE SHM BUS";
      this.lastPing = performance.now();
    };

    this.ws.onmessage = (event) => {
      try {
        const data = JSON.parse(event.data);
        this.handleMessage(data);
      } catch (err) {
        console.error("WS Parse error:", err);
      }
    };

    this.ws.onclose = () => {
      this.isConnected = false;
      this.elStatusDot.className = "status-indicator-dot offline";
      this.elStatusText.textContent = "OFFLINE (Retrying...)";
      setTimeout(() => this.connectWs(), 1500);
    };

    this.ws.onerror = (err) => {
      console.warn("WebSocket error:", err);
      this.ws.close();
    };
  }

  handleMessage(data) {
    if (data.type === "telemetry") {
      this.pingMs = Math.round(performance.now() - this.lastPing);
      this.lastPing = performance.now();
      if (this.elPingText) {
        this.elPingText.textContent = `${this.pingMs} ms`;
      }

      this.instances = data.instances || [];
      if (data.matrix) {
        this.matrixState = Object.assign(this.matrixState || {}, data.matrix);
        if (this.viewMode === "router") {
          this.updateRouterLiveState();
        }
      }
      this.updateInstancesUi();
    }
  }

  updateInstancesUi() {
    const count = this.instances.length;
    if (this.elInstanceCount) {
      this.elInstanceCount.textContent = `${count} Active`;
    }

    if (count === 0) {
      if (this.elOfflineBanner) this.elOfflineBanner.style.display = "flex";
      this.renderOfflineCatalog();
      this.renderInstanceTabs();
      if (this.elDeskStatsBadge) this.elDeskStatsBadge.textContent = "0 Channels Online (Awaiting Plugins)";
      if (this.elConsoleChannelsWrap) {
        this.elConsoleChannelsWrap.innerHTML = `
          <div style="padding: 40px; text-align: center; color: var(--wbs-text-dim); margin: auto;">
            <h3>⚪ Broadcast Console Waiting for Channels</h3>
            <p style="margin-top: 8px;">Insert any WBS plugin into REAPER, or click "Launch Module" above to assemble the console live.</p>
          </div>
        `;
      }
      return;
    }

    if (this.elOfflineBanner) this.elOfflineBanner.style.display = "none";

    // Auto-select target instance if requested via URL query string (e.g. ?instance=... or ?module=STRIP)
    if (this.initialTargetInstanceId) {
      const match = this.instances.find((i) => i.instanceId === this.initialTargetInstanceId);
      if (match) {
        this.activeInstanceId = match.instanceId;
        this.initialTargetInstanceId = null;
      }
    } else if (this.initialTargetModuleCode) {
      const match = this.instances.find((i) => {
        const c = (i.modelCode || "").toUpperCase();
        return c === this.initialTargetModuleCode || c.includes(this.initialTargetModuleCode) || this.initialTargetModuleCode.includes(c);
      });
      if (match) {
        this.activeInstanceId = match.instanceId;
        this.initialTargetModuleCode = null;
      }
    }

    // Auto-select active instance if current died or not selected
    const currentStillExists = this.instances.some((inst) => inst.instanceId === this.activeInstanceId);
    if (!currentStillExists && count > 0) {
      this.activeInstanceId = this.instances[0].instanceId;
    }

    this.renderInstanceTabs();

    // Render active view
    if (this.viewMode === "focus") {
      this.renderChannelFocusView(false);
    } else if (this.viewMode === "console") {
      this.renderFullConsoleView(false);
    } else if (this.viewMode === "module") {
      this.renderActiveInstance();
    } else if (this.viewMode === "matrix") {
      this.renderParamsTable();
    }
  }

  toggleCadTheme() {
    this.cadTheme = !this.cadTheme;
    if (this.viewMode === "focus") {
      this.renderChannelFocusView(true);
    } else if (this.viewMode === "console") {
      this.renderFullConsoleView(true);
    } else if (this.viewMode === "module") {
      this.renderActiveInstance();
    }
  }

  toggleSignalPath(moduleIndex) {
    this.showSignalPath = !this.showSignalPath;
    if (this.viewMode === "focus") {
      this.renderChannelFocusView(true);
    } else if (this.viewMode === "console") {
      this.renderFullConsoleView(true);
    } else if (this.viewMode === "module") {
      this.renderActiveInstance();
    }
  }

  renderInstanceTabs() {
    if (!this.elInstanceTabs) return;

    // Fast-path: check if tab elements actually need a full rebuild
    const tabKeys = (this.instances.length === 0)
      ? `offline:${this.offlineModuleIndex}:${this.catalog ? this.catalog.length : 0}`
      : this.instances.map((i, idx) => `${i.instanceId}:${i.modelCode}:${idx}`).join(";");
    const stateKey = `${tabKeys}|active:${this.activeInstanceId}`;

    if (this._lastTabsStateKey === stateKey) {
      return; // Tabs structure and active tab are unchanged, skip DOM rebuild!
    }
    this._lastTabsStateKey = stateKey;

    this.elInstanceTabs.innerHTML = "";

    if (this.instances.length === 0) {
      if (this.catalog && this.catalog.length > 0) {
        this.catalog.forEach((m) => {
          const btn = document.createElement("button");
          const isActive = m.index === this.offlineModuleIndex;
          btn.className = `instance-tab-btn ${isActive ? "active" : ""}`;
          btn.innerHTML = `<span class="host-badge">PREVIEW</span> ${m.code}`;
          btn.addEventListener("click", () => {
            this.offlineModuleIndex = m.index;
            this.renderOfflineCatalog();
            this.renderInstanceTabs();
          });
          this.elInstanceTabs.appendChild(btn);
        });
      }
      return;
    }

    this.instances.forEach((inst, idx) => {
      const btn = document.createElement("button");
      const isActive = inst.instanceId === this.activeInstanceId;
      btn.className = `instance-tab-btn ${isActive ? "active" : ""}`;
      btn.innerHTML = `
        <span class="host-badge">CH ${idx + 1}</span>
        <strong>${inst.modelCode || "WBS"}</strong>
        <span>#${inst.instanceId.toString(16).toUpperCase()}</span>
      `;
      btn.addEventListener("click", () => {
        this.activeInstanceId = inst.instanceId;
        this.renderInstanceTabs();
        if (this.viewMode === "module") {
          this.renderActiveInstance();
        } else {
          // In console mode, scroll strip into view
          const stripEl = document.getElementById(`strip_${inst.instanceId}`);
          if (stripEl) stripEl.scrollIntoView({ behavior: "smooth", inline: "center", block: "nearest" });
        }
      });
      this.elInstanceTabs.appendChild(btn);
    });
  }

  getActiveInstance() {
    return this.instances.find((i) => i.instanceId === this.activeInstanceId);
  }

  // =========================================================================
  // 0. DEDICATED SINGLE CHANNEL STRIP FOCUS VIEW (JUST THIS FADER AND CHANNEL)
  // =========================================================================

  stepFocusChannel(delta) {
    if (this.instances.length === 0) return;
    let idx = this.instances.findIndex((i) => i.instanceId === this.activeInstanceId);
    if (idx === -1) idx = 0;
    idx = (idx + delta + this.instances.length) % this.instances.length;
    this.activeInstanceId = this.instances[idx].instanceId;
    this.renderInstanceTabs();
    this.renderChannelFocusView(true);
  }

  renderChannelFocusView(forceRebuild = false) {
    if (!this.elChannelFocusStrip) return;

    const inst = this.getActiveInstance() || this.instances[0];

    if (!inst) {
      if (this.elFocusChBadge) this.elFocusChBadge.textContent = "OFFLINE";
      if (this.elFocusChTitle) this.elFocusChTitle.textContent = "No Plugin Connected";
      if (this.elFocusChModel) this.elFocusChModel.textContent = "WBS 2030";
      if (this.elFocusChHost) this.elFocusChHost.textContent = "Awaiting DAW or Standalone";
      this.elChannelFocusStrip.innerHTML = `
        <div style="padding: 40px; text-align: center; color: var(--wbs-text-dim); margin: auto;">
          <h3>⚪ Waiting for Plugin Connection</h3>
          <p style="margin-top: 8px;">Insert any WBS plugin into REAPER or launch Standalone to control this channel strip.</p>
        </div>
      `;
      return;
    }

    const chIdx = this.instances.findIndex((i) => i.instanceId === inst.instanceId);
    if (this.elFocusChBadge) this.elFocusChBadge.textContent = `CH ${chIdx + 1 >= 1 ? chIdx + 1 : 1}`;
    if (this.elFocusChTitle) this.elFocusChTitle.textContent = inst.title;
    if (this.elFocusChModel) this.elFocusChModel.textContent = `MODEL ${inst.modelCode || "WBS"}`;
    if (this.elFocusChHost) {
      this.elFocusChHost.textContent = `${inst.hostName || "DAW"} (PID ${inst.pid || "-"}) • ${inst.sampleRate / 1000} kHz`;
    }

    const slug = (inst.modelCode || "").toLowerCase().replace("wbs_", "");
    if (this.elHeaderWebUrl) {
      this.elHeaderWebUrl.href = `http://127.0.0.1:8030/${slug}`;
      this.elHeaderWebUrl.textContent = `http://127.0.0.1:8030/${slug}`;
    }

    const needsRebuild = forceRebuild || (this.renderedFocusInstId !== inst.instanceId);

    if (needsRebuild) {
      this.renderedFocusInstId = inst.instanceId;
      this.elChannelFocusStrip.innerHTML = "";

      const stripContent = this.createFocusChannelStrip(inst, chIdx);
      this.elChannelFocusStrip.appendChild(stripContent);
    } else {
      this.updateFocusLiveValues(inst);
    }
  }

  createFocusChannelStrip(inst, chIdx) {
    const wrap = document.createElement("div");
    wrap.className = "focus-console-bays";

    const isStrip = (inst.modelCode === "STRIP") || ((inst.title || "").includes("Channel Strip"));
    const params = inst.parameters || [];

    const getParam = (idOrName) => {
      if (typeof idOrName === "number") {
        return params.find(p => p.id === idOrName);
      }
      return params.find(p => p.name.toUpperCase() === idOrName.toUpperCase()) ||
             params.find(p => p.name.toUpperCase().includes(idOrName.toUpperCase()));
    };

    if (isStrip) {
      // -------------------------------------------------------------------
      // BAY 1: WBS PRE / FILT
      // -------------------------------------------------------------------
      const bay1 = document.createElement("div");
      bay1.className = "focus-bay";
      bay1.innerHTML = `
        <div class="bay-screw" style="align-self: flex-start;"></div>
        <div class="focus-bay-header">
          <span class="focus-bay-title">WBS</span>
          <span class="focus-bay-sub">PRE/FILT</span>
        </div>
      `;

      const pPreGain = getParam(0) || getParam("PRE GAIN") || { id: 0, name: "PRE GAIN", min: -12, max: 30, value: 0, formatted: "0.0 dB", unit: "dB" };
      const pIronDrive = getParam(1) || getParam("IRON DRIVE") || { id: 1, name: "IRON DRIVE", min: 0, max: 100, value: 20, formatted: "20.0 %", unit: "%" };
      const pHpfCut = getParam(4) || getParam("HPF CUT") || { id: 4, name: "HPF CUT", min: 20, max: 400, value: 20, formatted: "20.0 Hz", unit: "Hz" };
      const pLpfCut = getParam(5) || getParam("LPF CUT") || { id: 5, name: "LPF CUT", min: 4000, max: 25000, value: 25000, formatted: "25000 Hz", unit: "Hz" };

      bay1.appendChild(this.createFocusKnob(inst.instanceId, pPreGain, "red"));
      bay1.appendChild(this.createFocusKnob(inst.instanceId, pIronDrive, "amber"));
      bay1.appendChild(this.createFocusKnob(inst.instanceId, pHpfCut, "slate"));
      bay1.appendChild(this.createFocusKnob(inst.instanceId, pLpfCut, "slate"));

      const pEqModel = getParam(2) || getParam("EQ MODEL");
      const pRouting = getParam(3) || getParam("ROUTING");
      if (pEqModel) bay1.appendChild(this.createFocusSwitch(inst.instanceId, pEqModel, "green"));
      if (pRouting) bay1.appendChild(this.createFocusSwitch(inst.instanceId, pRouting, "amber"));

      bay1.innerHTML += `<div class="bay-screw" style="align-self: center; margin-top: auto;"></div>`;
      wrap.appendChild(bay1);

      // -------------------------------------------------------------------
      // BAY 2: WBS M462A EQ
      // -------------------------------------------------------------------
      const bay2 = document.createElement("div");
      bay2.className = "focus-bay";
      bay2.innerHTML = `
        <div class="bay-screw" style="align-self: flex-start;"></div>
        <div class="focus-bay-header">
          <span class="focus-bay-title">WBS</span>
          <span class="focus-bay-sub">M462A EQ</span>
        </div>
      `;

      const pHfGain = getParam(12) || getParam("HF GAIN") || { id: 12, name: "HF GAIN", min: -14, max: 14, value: 0, formatted: "0.0 dB", unit: "dB" };
      const pMidFreq = getParam(13) || getParam("MID FREQ") || { id: 13, name: "MID FREQ", min: 200, max: 7000, value: 1200, formatted: "1200 Hz", unit: "Hz" };
      const pMidGain = getParam(14) || getParam("MID GAIN") || { id: 14, name: "MID GAIN", min: -14, max: 14, value: 0, formatted: "0.0 dB", unit: "dB" };
      const pMidQ = getParam(15) || getParam("MID Q") || { id: 15, name: "MID Q", min: 0.6, max: 2.5, value: 1.2, formatted: "1.2", unit: "" };
      const pLfGain = getParam(16) || getParam("LF GAIN") || { id: 16, name: "LF GAIN", min: -14, max: 14, value: 0, formatted: "0.0 dB", unit: "dB" };
      const pEqIn = getParam(17) || getParam("EQ IN");

      bay2.appendChild(this.createFocusKnob(inst.instanceId, pHfGain, "blue"));

      const midRow = document.createElement("div");
      midRow.style.cssText = "display: flex; gap: 6px; justify-content: center; width: 100%;";
      midRow.appendChild(this.createFocusKnob(inst.instanceId, pMidFreq, "yellow", true));
      midRow.appendChild(this.createFocusKnob(inst.instanceId, pMidGain, "yellow", true));
      bay2.appendChild(midRow);

      bay2.appendChild(this.createFocusKnob(inst.instanceId, pMidQ, "slate"));
      bay2.appendChild(this.createFocusKnob(inst.instanceId, pLfGain, "green"));
      if (pEqIn) bay2.appendChild(this.createFocusSwitch(inst.instanceId, pEqIn, "green"));

      bay2.innerHTML += `<div class="bay-screw" style="align-self: center; margin-top: auto;"></div>`;
      wrap.appendChild(bay2);

      // -------------------------------------------------------------------
      // BAY 3: WBS M466 COMP
      // -------------------------------------------------------------------
      const bay3 = document.createElement("div");
      bay3.className = "focus-bay";
      bay3.innerHTML = `
        <div class="bay-screw" style="align-self: flex-start;"></div>
        <div class="focus-bay-header">
          <span class="focus-bay-title">WBS</span>
          <span class="focus-bay-sub">M466 COMP</span>
        </div>

        <!-- Edgewise Broadcast VU / GR Meters -->
        <div class="edgewise-meters-row">
          <div class="edgewise-meter-box" title="Gain Reduction dB">
            <span class="edgewise-label">GR dB</span>
            <div class="edgewise-scale-line" style="top: 25%;"></div>
            <div class="edgewise-scale-line" style="top: 50%;"></div>
            <div class="edgewise-scale-line" style="top: 75%;"></div>
            <div class="edgewise-pointer" id="focusGrPointer_${inst.instanceId}" style="top: 10%;"></div>
            <span class="edgewise-label" id="focusGrReadout_${inst.instanceId}" style="color: #b71c1c;">0.0 dB</span>
          </div>

          <div class="edgewise-meter-box" title="Channel VU Meter">
            <span class="edgewise-label">VU</span>
            <div class="edgewise-scale-line" style="top: 25%;"></div>
            <div class="edgewise-scale-line" style="top: 50%;"></div>
            <div class="edgewise-scale-line" style="top: 75%;"></div>
            <div class="edgewise-pointer" id="focusVuPointer_${inst.instanceId}" style="top: 85%;"></div>
            <span class="edgewise-label" id="focusVuReadout_${inst.instanceId}" style="color: #1a1e26;">-inf dB</span>
          </div>
        </div>
      `;

      const pThresh = getParam(6) || getParam("COMP THRESH") || { id: 6, name: "COMP THRESH", min: -40, max: 10, value: -12, formatted: "-12.0 dB", unit: "dB" };
      const pRatio = getParam(7) || getParam("COMP RATIO") || { id: 7, name: "COMP RATIO", min: 1.5, max: 10, value: 2.5, formatted: "2.5 :1", unit: ":1" };
      const pMakeup = getParam(8) || getParam("COMP MAKEUP") || { id: 8, name: "COMP MAKEUP", min: 0, max: 20, value: 0, formatted: "0.0 dB", unit: "dB" };
      const pPhase = getParam(10) || getParam("PHASE INV");
      const pBypass = getParam(11) || getParam("BYPASS");

      bay3.appendChild(this.createFocusKnob(inst.instanceId, pThresh, "blue"));
      bay3.appendChild(this.createFocusKnob(inst.instanceId, pRatio, "slate"));
      bay3.appendChild(this.createFocusKnob(inst.instanceId, pMakeup, "red"));
      if (pPhase) bay3.appendChild(this.createFocusSwitch(inst.instanceId, pPhase, "amber"));
      if (pBypass) bay3.appendChild(this.createFocusSwitch(inst.instanceId, pBypass, "red"));

      bay3.innerHTML += `<div class="bay-screw" style="align-self: center; margin-top: auto;"></div>`;
      wrap.appendChild(bay3);

      // -------------------------------------------------------------------
      // BAY 4: WBS P&G FADER
      // -------------------------------------------------------------------
      const bay4 = document.createElement("div");
      bay4.className = "focus-bay";
      bay4.innerHTML = `
        <div class="bay-screw" style="align-self: flex-start;"></div>
        <div class="focus-bay-header">
          <span class="focus-bay-title">WBS</span>
          <span class="focus-bay-sub">P&G FADER</span>
        </div>
      `;

      const pFader = getParam(9) || getParam("FADER") || { id: 9, name: "FADER", min: -70, max: 10, value: 0, formatted: "0.0 dB", unit: "dB" };
      const pCut = getParam(18) || getParam("CUT / MUTE") || getParam("MUTE");
      const pSolo = getParam(19) || getParam("SOLO");

      const faderRow = document.createElement("div");
      faderRow.className = "focus-fader-track-wrap";

      const posPct = this.dbToFaderNorm(pFader.value, pFader.min, pFader.max) * 100;

      faderRow.innerHTML = `
        <div class="focus-fader-track" id="focusFaderSlot_${inst.instanceId}">
          <div class="focus-fader-slot"></div>
          <div class="focus-fader-handle" id="focusFaderHandle_${inst.instanceId}" style="top: ${posPct}%;">
            <div class="focus-fader-handle-line"></div>
          </div>
          <div class="focus-fader-scale">
            <span>+10</span>
            <span>0</span>
            <span>-10</span>
            <span>-20</span>
            <span>-30</span>
            <span>-40</span>
            <span>-inf</span>
          </div>
        </div>

        <div class="focus-meters-pair">
          <div class="focus-meter-ladder" id="focusMeterL_${inst.instanceId}"></div>
          <div class="focus-meter-ladder" id="focusMeterR_${inst.instanceId}"></div>
        </div>
      `;

      bay4.appendChild(faderRow);

      const faderBadge = document.createElement("div");
      faderBadge.className = "focus-knob-readout";
      faderBadge.id = `focusFaderBadge_${inst.instanceId}`;
      faderBadge.style.fontSize = "12px";
      faderBadge.style.padding = "2px 8px";
      faderBadge.textContent = pFader.formatted || "0.0 dB";
      bay4.appendChild(faderBadge);

      if (pCut) bay4.appendChild(this.createFocusSwitch(inst.instanceId, pCut, "red"));
      if (pSolo) bay4.appendChild(this.createFocusSwitch(inst.instanceId, pSolo, "amber"));

      const statusBadge = document.createElement("div");
      statusBadge.style.cssText = "font-family: var(--font-mono); font-size: 8px; color: var(--wbs-gold); border: 1px solid var(--wbs-gold); padding: 2px 6px; border-radius: 3px; background: #0c0f14; margin-top: auto; display: flex; align-items: center; gap: 4px;";
      statusBadge.innerHTML = `<span class="status-indicator-dot online" style="width: 5px; height: 5px;"></span> WEB: 127.0.0.1:8030/${(inst.modelCode || "").toLowerCase().replace("wbs_", "")}`;
      bay4.appendChild(statusBadge);

      bay4.innerHTML += `<div class="bay-screw" style="align-self: center; margin-top: 6px;"></div>`;
      wrap.appendChild(bay4);

      setTimeout(() => {
        const ml = bay4.querySelector(`#focusMeterL_${inst.instanceId}`);
        const mr = bay4.querySelector(`#focusMeterR_${inst.instanceId}`);
        this.buildMeterSegments(ml, 36);
        this.buildMeterSegments(mr, 36);

        const handleEl = bay4.querySelector(`#focusFaderHandle_${inst.instanceId}`);
        const slotEl = bay4.querySelector(`#focusFaderSlot_${inst.instanceId}`);
        if (handleEl && slotEl) {
          const startDrag = (e) => this.startFocusFaderDrag(e, inst.instanceId, pFader, handleEl, faderBadge, slotEl);
          handleEl.addEventListener("mousedown", startDrag);
          slotEl.addEventListener("mousedown", startDrag);
        }
      }, 0);

    } else {
      // Single Module layout (e.g. M404, M462A, M466, POD22, etc.)
      const bay1 = document.createElement("div");
      bay1.className = "focus-bay";
      bay1.style.width = "240px";
      bay1.innerHTML = `
        <div class="bay-screw" style="align-self: flex-start;"></div>
        <div class="focus-bay-header">
          <span class="focus-bay-title">${inst.modelCode || "WBS"}</span>
          <span class="focus-bay-sub">PROCESSOR</span>
        </div>
      `;

      const knobs = params.filter(p => !(p.min === 0 && p.max === 1) && !p.name.toLowerCase().includes("fader"));
      const colors = ["red", "yellow", "amber", "blue", "green", "slate"];
      knobs.slice(0, 6).forEach((p, idx) => {
        bay1.appendChild(this.createFocusKnob(inst.instanceId, p, colors[idx % colors.length]));
      });

      bay1.innerHTML += `<div class="bay-screw" style="align-self: center; margin-top: auto;"></div>`;
      wrap.appendChild(bay1);

      const bay2 = document.createElement("div");
      bay2.className = "focus-bay";
      bay2.style.width = "220px";
      bay2.innerHTML = `
        <div class="bay-screw" style="align-self: flex-start;"></div>
        <div class="focus-bay-header">
          <span class="focus-bay-title">ROUTING</span>
          <span class="focus-bay-sub">CIRCUIT</span>
        </div>
      `;

      const switches = params.filter(p => (p.min === 0 && p.max === 1));
      switches.forEach(p => {
        const isByp = p.name.toLowerCase().includes("bypass") || p.name.toLowerCase().includes("mute");
        bay2.appendChild(this.createFocusSwitch(inst.instanceId, p, isByp ? "red" : "green"));
      });

      bay2.innerHTML += `
        <div style="font-size: 8.5px; font-family: var(--font-mono); color: var(--wbs-text-dim); text-align: center; padding: 10px 4px; border: 1px dashed #2a3342; border-radius: 4px; margin-top: auto; width: 100%;">
          ${inst.title}<br>Slot #${inst.slotIndex} • ${inst.sampleRate / 1000} kHz
        </div>
        <div class="bay-screw" style="align-self: center; margin-top: 6px;"></div>
      `;
      wrap.appendChild(bay2);

      const bay3 = document.createElement("div");
      bay3.className = "focus-bay";
      bay3.innerHTML = `
        <div class="bay-screw" style="align-self: flex-start;"></div>
        <div class="focus-bay-header">
          <span class="focus-bay-title">CHANNEL</span>
          <span class="focus-bay-sub">OUTPUT</span>
        </div>
      `;

      let pFader = params.find(p => p.name.toLowerCase().includes("fader")) ||
                   params.find(p => p.name.toLowerCase().includes("level") || p.name.toLowerCase().includes("gain")) ||
                   { id: 0, name: "FADER", min: -60, max: 10, value: 0, formatted: "0.0 dB", unit: "dB" };

      const faderRow = document.createElement("div");
      faderRow.className = "focus-fader-track-wrap";
      const posPct = this.dbToFaderNorm(pFader.value, pFader.min, pFader.max) * 100;

      faderRow.innerHTML = `
        <div class="focus-fader-track" id="focusFaderSlot_${inst.instanceId}">
          <div class="focus-fader-slot"></div>
          <div class="focus-fader-handle" id="focusFaderHandle_${inst.instanceId}" style="top: ${posPct}%;">
            <div class="focus-fader-handle-line"></div>
          </div>
          <div class="focus-fader-scale">
            <span>+10</span>
            <span>0</span>
            <span>-10</span>
            <span>-20</span>
            <span>-30</span>
            <span>-inf</span>
          </div>
        </div>

        <div class="focus-meters-pair">
          <div class="focus-meter-ladder" id="focusMeterL_${inst.instanceId}"></div>
          <div class="focus-meter-ladder" id="focusMeterR_${inst.instanceId}"></div>
        </div>
      `;
      bay3.appendChild(faderRow);

      const faderBadge = document.createElement("div");
      faderBadge.className = "focus-knob-readout";
      faderBadge.id = `focusFaderBadge_${inst.instanceId}`;
      faderBadge.textContent = pFader.formatted || "0.0 dB";
      bay3.appendChild(faderBadge);

      bay3.innerHTML += `
        <div style="font-family: var(--font-mono); font-size: 8px; color: var(--wbs-gold); border: 1px solid var(--wbs-gold); padding: 2px 6px; border-radius: 3px; background: #0c0f14; margin-top: auto; display: flex; align-items: center; gap: 4px;">
          <span class="status-indicator-dot online" style="width: 5px; height: 5px;"></span> WEB: 127.0.0.1:8030/${(inst.modelCode || "").toLowerCase().replace("wbs_", "")}
        </div>
        <div class="bay-screw" style="align-self: center; margin-top: 6px;"></div>
      `;
      wrap.appendChild(bay3);

      setTimeout(() => {
        const ml = bay3.querySelector(`#focusMeterL_${inst.instanceId}`);
        const mr = bay3.querySelector(`#focusMeterR_${inst.instanceId}`);
        this.buildMeterSegments(ml, 36);
        this.buildMeterSegments(mr, 36);

        const handleEl = bay3.querySelector(`#focusFaderHandle_${inst.instanceId}`);
        const slotEl = bay3.querySelector(`#focusFaderSlot_${inst.instanceId}`);
        if (handleEl && slotEl) {
          const startDrag = (e) => this.startFocusFaderDrag(e, inst.instanceId, pFader, handleEl, faderBadge, slotEl);
          handleEl.addEventListener("mousedown", startDrag);
          slotEl.addEventListener("mousedown", startDrag);
        }
      }, 0);
    }

    return wrap;
  }

  createFocusKnob(instId, param, capColor = "slate", isCompact = false) {
    const unit = document.createElement("div");
    unit.className = "focus-knob-unit";
    unit.title = `${param.name}: ${param.formatted}`;

    const title = document.createElement("div");
    title.className = "focus-knob-title";
    let shortName = param.name.replace("COMP ", "").replace("CUT", "").trim();
    title.textContent = shortName;
    unit.appendChild(title);

    const canvas = document.createElement("canvas");
    canvas.id = `focusCanvas_${instId}_${param.id}`;
    canvas.dataset.capColor = capColor;
    const size = isCompact ? 44 : 52;
    canvas.width = size;
    canvas.height = size;
    unit.appendChild(canvas);

    const readout = document.createElement("div");
    readout.className = "focus-knob-readout";
    readout.id = `focusVal_${instId}_${param.id}`;
    readout.textContent = param.formatted;
    unit.appendChild(readout);

    unit.addEventListener("mousedown", (e) => this.startFocusKnobDrag(e, instId, param, canvas, readout, capColor));
    unit.addEventListener("wheel", (e) => this.handleKnobWheel(e, param, instId), { passive: false });
    unit.addEventListener("dblclick", () => this.sendParameter(instId, param.id, param.default));

    this.drawFocusKnob(canvas, param.value, param.min, param.max, capColor);
    return unit;
  }

  createFocusSwitch(instId, param, ledColor = "green") {
    const btn = document.createElement("button");
    const isEngaged = param.value >= 0.5;
    btn.className = `btn-mini-action ${isEngaged ? "active" : ""}`;
    btn.id = `focusBtn_${instId}_${param.id}`;
    btn.style.cssText = "width: 90px; padding: 4px 6px; font-size: 9px; font-weight: 700; border-radius: 3px; display: flex; align-items: center; justify-content: center; gap: 6px; cursor: pointer;";

    let ledBg = (ledColor === "red") ? "var(--led-red)" : (ledColor === "amber") ? "var(--led-amber)" : "var(--led-green)";
    btn.innerHTML = `
      <span class="focus-sw-led" style="width: 6px; height: 6px; border-radius: 50%; background: ${isEngaged ? ledBg : "#333"}; box-shadow: ${isEngaged ? "0 0 6px " + ledBg : "none"};"></span>
      <span>${param.name}</span>
    `;

    btn.addEventListener("click", () => {
      const target = isEngaged ? 0.0 : 1.0;
      this.sendParameter(instId, param.id, target);
    });
    return btn;
  }

  updateFocusLiveValues(inst) {
    if (!inst) return;

    // 1. Update meters
    const elML = document.getElementById(`focusMeterL_${inst.instanceId}`);
    const elMR = document.getElementById(`focusMeterR_${inst.instanceId}`);
    if (elML && elMR && inst.meters) {
      this.updateInlineMeter(elML, inst.meters.vuL);
      this.updateInlineMeter(elMR, inst.meters.vuR);
    }

    // 2. Update Edgewise meters if present
    const elGrPointer = document.getElementById(`focusGrPointer_${inst.instanceId}`);
    const elVuPointer = document.getElementById(`focusVuPointer_${inst.instanceId}`);
    const elGrReadout = document.getElementById(`focusGrReadout_${inst.instanceId}`);
    const elVuReadout = document.getElementById(`focusVuReadout_${inst.instanceId}`);

    if (inst.meters) {
      const gr = Math.abs(inst.meters.gainReductionDb || 0);
      if (elGrPointer) {
        const grPct = Math.min(90, 10 + (gr / 16) * 80);
        elGrPointer.style.top = `${grPct}%`;
      }
      if (elGrReadout) elGrReadout.textContent = `${gr.toFixed(1)} dB`;

      const vu = inst.meters.vuL !== undefined ? inst.meters.vuL : -60;
      if (elVuPointer) {
        const vuPct = Math.max(10, Math.min(90, 90 - ((vu + 50) / 56) * 80));
        elVuPointer.style.top = `${vuPct}%`;
      }
      if (elVuReadout) elVuReadout.textContent = `${vu > -55 ? vu.toFixed(1) : "-inf"} dB`;
    }

    // 3. Update knobs (if not dragging)
    if (inst.parameters) {
      inst.parameters.forEach((p) => {
        if (this.activeKnob && this.activeKnob.instId === inst.instanceId && this.activeKnob.paramId === p.id) {
          return;
        }
        const badge = document.getElementById(`focusVal_${inst.instanceId}_${p.id}`);
        if (badge) badge.textContent = p.formatted;

        const canvas = document.getElementById(`focusCanvas_${inst.instanceId}_${p.id}`);
        if (canvas) {
          const capColor = canvas.dataset.capColor || "slate";
          this.drawFocusKnob(canvas, p.value, p.min, p.max, capColor);
        }

        const btn = document.getElementById(`focusBtn_${inst.instanceId}_${p.id}`);
        if (btn) {
          const isEngaged = p.value >= 0.5;
          btn.classList.toggle("active", isEngaged);
          const led = btn.querySelector(".focus-sw-led");
          if (led) {
            led.style.background = isEngaged ? "var(--led-green)" : "#333";
            led.style.boxShadow = isEngaged ? "0 0 6px var(--led-green)" : "none";
          }
        }
      });
    }

    // 4. Update Fader (if not dragging)
    if (this.activeFader && this.activeFader.instId === inst.instanceId) {
      return;
    }
    const handleEl = document.getElementById(`focusFaderHandle_${inst.instanceId}`);
    const faderBadge = document.getElementById(`focusFaderBadge_${inst.instanceId}`);
    const params = inst.parameters || [];
    const faderParam = params.find((p) => p.name.toLowerCase().includes("fader")) ||
                       params.find((p) => p.name.toLowerCase().includes("level") || p.name.toLowerCase().includes("volume")) ||
                       params.find((p) => p.name.toLowerCase().includes("drive") || p.name.toLowerCase().includes("gain")) ||
                       params[0];
    if (handleEl && faderParam) {
      const posPct = this.dbToFaderNorm(faderParam.value, faderParam.min, faderParam.max) * 100;
      handleEl.style.top = `${posPct}%`;
    }
    if (faderBadge && faderParam) {
      faderBadge.textContent = faderParam.formatted;
    }
  }

  // =========================================================================
  // 1. FULL AGGREGATED CONSOLE DESK VIEW (FILTER, EQ, COMPRESSOR, 100mm FADER)
  // =========================================================================

  renderFullConsoleView(forceRebuild = false) {
    if (!this.elConsoleChannelsWrap) return;

    if (this.elDeskStatsBadge) {
      this.elDeskStatsBadge.textContent = `${this.instances.length} Channels Online`;
    }

    // Check if the list of instance IDs has changed
    const currentInstIds = this.instances.map((i) => i.instanceId).join(",");
    const needsRebuild = forceRebuild || (this.renderedConsoleInstIds !== currentInstIds);

    if (needsRebuild) {
      this.renderedConsoleInstIds = currentInstIds;
      this.elConsoleChannelsWrap.innerHTML = "";

      // 1. Build each channel strip
      this.instances.forEach((inst, idx) => {
        const strip = this.createConsoleChannelStrip(inst, idx);
        this.elConsoleChannelsWrap.appendChild(strip);
      });

      // 2. Build Master Console Section at far right
      const masterSection = this.createMasterConsoleSection();
      this.elConsoleChannelsWrap.appendChild(masterSection);
    } else {
      // Fast path: update live values, knobs, meters and faders in place without rebuilding DOM
      this.updateConsoleLiveValues();
    }
  }

  createConsoleChannelStrip(inst, idx) {
    const strip = document.createElement("div");
    strip.className = "console-channel-strip";
    strip.id = `strip_${inst.instanceId}`;
    strip.dataset.instanceId = inst.instanceId;

    const isRack = (inst.modelCode === "M7880" || inst.modelCode === "POD22" || inst.modelCode === "XTM4" || inst.modelCode === "XTM51" || inst.modelCode === "R6400");
    const isComposite = (inst.modelCode === "STRIP");
    if (isComposite) {
      strip.classList.add("strip-wide-composite");
    } else if (isRack) {
      strip.classList.add("strip-wide-rack");
    }

    // Top Header Badge
    const header = document.createElement("div");
    header.className = "strip-top-badge";
    header.style.cursor = "pointer";
    header.title = "Click to Focus on this Channel";
    header.innerHTML = `
      <div style="display: flex; justify-content: space-between; align-items: center; width: 100%;">
        <div class="strip-ch-number">CH ${idx + 1} &bull; ${inst.modelCode || "WBS"}</div>
        <button class="btn-mini-action" style="font-size: 10.5px; padding: 2px 6px; border-color: var(--wbs-gold); color: var(--wbs-gold);" title="Focus directly on this fader and channel">🎚️ FOCUS</button>
      </div>
      <div class="strip-track-name" title="${inst.title}">${inst.title}</div>
    `;
    const btnFocus = header.querySelector("button");
    if (btnFocus) {
      btnFocus.addEventListener("click", (e) => {
        e.stopPropagation();
        this.activeInstanceId = inst.instanceId;
        this.switchViewMode("focus");
      });
    }
    header.addEventListener("click", () => {
      this.activeInstanceId = inst.instanceId;
      this.switchViewMode("focus");
    });
    strip.appendChild(header);

    // -----------------------------------------------------------------
    // Authentic Ward-Beck Vector Faceplate (Unified Cairo SVG Renderer)
    // -----------------------------------------------------------------
    const modW = isRack ? 880 : (isComposite ? 880 : 176);
    const modH = (inst.modelCode === "M7880") ? 240 : (inst.modelCode === "POD22" ? 260 : (inst.modelCode === "XTM4" ? 340 : 770));

    const faceplateWrap = document.createElement("div");
    faceplateWrap.className = "strip-faceplate-svg-wrap";
    faceplateWrap.style.cssText = `
      position: relative;
      width: 100%;
      aspect-ratio: ${modW} / ${modH};
      background: #0c0d10;
      border: 1px solid #1c2028;
      border-radius: 2px;
      overflow: hidden;
      cursor: pointer;
      display: flex;
      justify-content: center;
      align-items: center;
    `;
    faceplateWrap.title = "Click to Zoom / Click bottom screw for Signal Path";

    const svgImg = document.createElement("img");
    svgImg.src = `/api/render_svg?module=${inst.moduleIndex !== undefined ? inst.moduleIndex : idx}&theme=${this.cadTheme ? "cad" : "real"}`;
    svgImg.style.cssText = "width: 100%; height: 100%; object-fit: contain; display: block; user-select: none; pointer-events: none;";
    svgImg.alt = `${inst.title} Hardware Faceplate`;
    faceplateWrap.appendChild(svgImg);

    faceplateWrap.addEventListener("click", (e) => {
      const rect = faceplateWrap.getBoundingClientRect();
      const clickY = e.clientY - rect.top;
      if (clickY > rect.height * 0.90) {
        // Bottom screw clicked: toggle signal path
        const curSrc = svgImg.src;
        if (curSrc.includes("signal=1")) {
          svgImg.src = curSrc.replace("&signal=1", "");
        } else {
          svgImg.src = curSrc + "&signal=1";
        }
        return;
      }
      this.activeInstanceId = inst.instanceId;
      this.switchViewMode("focus");
    });
    strip.appendChild(faceplateWrap);

    // 100mm Vertical Console Fader & Strip Mute/Solo Area
    const faderArea = this.createFaderArea(inst);
    strip.appendChild(faderArea);

    return strip;
  }

  createSubCard(title, params, inst, hasGrMeter = false) {
    const card = document.createElement("div");
    card.className = "strip-sub-card";

    const header = document.createElement("div");
    header.className = "strip-sub-header";
    header.textContent = title;
    card.appendChild(header);

    // If it's compressor, add 8-segment Gain Reduction meter
    if (hasGrMeter) {
      const grWrap = document.createElement("div");
      grWrap.style.width = "100%";
      grWrap.style.display = "flex";
      grWrap.style.alignItems = "center";
      grWrap.style.justifyContent = "space-between";
      grWrap.style.padding = "2px 4px";
      grWrap.style.background = "#090c10";
      grWrap.style.borderRadius = "3px";
      grWrap.innerHTML = `
        <span style="font-size: 7.5px; font-family: var(--font-mono); color: var(--wbs-copper);">GR dB:</span>
        <div style="display: flex; gap: 2px;" id="grMeter_${inst.instanceId}">
          ${[0,1,2,3,4,5,6,7].map(() => `<div class="strip-gr-seg" style="width: 8px; height: 4px; background: #1a1e26; border-radius: 1px;"></div>`).join("")}
        </div>
        <span style="font-size: 7.5px; font-family: var(--font-mono); color: var(--wbs-gold);" id="grText_${inst.instanceId}">0 dB</span>
      `;
      card.appendChild(grWrap);
    }

    // Split parameters into continuous knobs and stepped switches
    const knobs = params.filter((p) => !(p.min === 0 && p.max === 1));
    const switches = params.filter((p) => (p.min === 0 && p.max === 1));

    // Render compact knobs (up to 4 in 2x2 grid)
    if (knobs.length > 0) {
      const row = document.createElement("div");
      row.className = "compact-knob-row";
      row.style.flexWrap = "wrap";
      row.style.justifyContent = "center";

      knobs.slice(0, 4).forEach((p) => {
        const unit = document.createElement("div");
        unit.className = "compact-knob-unit";
        unit.dataset.instId = inst.instanceId;
        unit.dataset.paramId = p.id;
        unit.title = `${p.name}: ${p.formatted}`;

        const canvas = document.createElement("canvas");
        canvas.className = "compact-knob-canvas";
        canvas.width = 44;
        canvas.height = 44;

        const label = document.createElement("div");
        label.className = "compact-knob-label";
        // Shorten label for strip
        let shortName = p.name.replace("Frequency", "Freq").replace("Equalizer", "EQ").replace("Compressor", "Comp");
        if (shortName.length > 9) shortName = shortName.substring(0, 9);
        label.textContent = shortName;

        const val = document.createElement("div");
        val.className = "compact-knob-val";
        val.id = `cVal_${inst.instanceId}_${p.id}`;
        val.textContent = p.formatted;

        unit.appendChild(canvas);
        unit.appendChild(label);
        unit.appendChild(val);

        unit.addEventListener("mousedown", (e) => this.startCompactKnobDrag(e, inst.instanceId, p, canvas, val));
        unit.addEventListener("wheel", (e) => this.handleKnobWheel(e, p, inst.instanceId), { passive: false });
        unit.addEventListener("dblclick", () => this.sendParameter(inst.instanceId, p.id, p.default));

        row.appendChild(unit);
        this.drawCompactKnob(canvas, p.value, p.min, p.max);
      });

      card.appendChild(row);
    }

    // Render compact switches (e.g. In / Bypass)
    if (switches.length > 0) {
      const swRow = document.createElement("div");
      swRow.style.display = "flex";
      swRow.style.gap = "4px";
      swRow.style.width = "100%";
      swRow.style.justifyContent = "center";
      swRow.style.marginTop = "4px";

      switches.slice(0, 2).forEach((p) => {
        const btn = document.createElement("button");
        const isEngaged = p.value >= 0.5;
        btn.className = `btn-mini-action ${isEngaged ? "active" : ""}`;
        btn.id = `cSw_${inst.instanceId}_${p.id}`;
        btn.style.fontSize = "8px";
        btn.style.padding = "2px 4px";
        let label = p.name.replace("Bypass", "BYP").replace("Filter", "FLT");
        if (label.length > 7) label = label.substring(0, 7);
        btn.textContent = label;

        btn.addEventListener("click", () => {
          const target = isEngaged ? 0.0 : 1.0;
          this.sendParameter(inst.instanceId, p.id, target);
        });
        swRow.appendChild(btn);
      });
      card.appendChild(swRow);
    }

    return card;
  }

  createFaderArea(inst) {
    const faderWrap = document.createElement("div");
    faderWrap.className = "strip-fader-area";

    // Fader & Mute/Solo button row
    const btnRow = document.createElement("div");
    btnRow.className = "fader-buttons-row";

    const isMuted = this.muteInstances.has(inst.instanceId);
    const isSolo = this.soloInstances.has(inst.instanceId);

    const btnMute = document.createElement("button");
    btnMute.className = `btn-mini-action mute ${isMuted ? "active" : ""}`;
    btnMute.textContent = "MUTE";
    btnMute.id = `btnMute_${inst.instanceId}`;
    btnMute.addEventListener("click", () => this.toggleMute(inst.instanceId));

    const btnSolo = document.createElement("button");
    btnSolo.className = `btn-mini-action solo ${isSolo ? "active" : ""}`;
    btnSolo.textContent = "SOLO";
    btnSolo.id = `btnSolo_${inst.instanceId}`;
    btnSolo.addEventListener("click", () => this.toggleSolo(inst.instanceId));

    btnRow.appendChild(btnMute);
    btnRow.appendChild(btnSolo);
    faderWrap.appendChild(btnRow);

    // Identify primary Fader parameter for this module
    // If WBS_STRIP -> param 9 (Master Fader). If other, check for "Master Fader", "Level", "Gain", or use first gain/drive param
    const params = inst.parameters || [];
    let faderParam = params.find((p) => p.name.toLowerCase().includes("fader")) ||
                     params.find((p) => p.name.toLowerCase().includes("level") || p.name.toLowerCase().includes("volume")) ||
                     params.find((p) => p.name.toLowerCase().includes("drive") || p.name.toLowerCase().includes("gain")) ||
                     params[0] || { id: 0, min: -60, max: 10, value: 0, default: 0, formatted: "+0.0 dB" };

    // Fader component row (Fader track + Inline stereo LED meter ladder)
    const faderCompRow = document.createElement("div");
    faderCompRow.style.display = "flex";
    faderCompRow.style.gap = "8px";
    faderCompRow.style.alignItems = "center";
    faderCompRow.style.justifyContent = "center";
    faderCompRow.style.width = "100%";

    // 100mm Fader Slider
    const faderComp = document.createElement("div");
    faderComp.className = "fader-slider-component";
    faderComp.dataset.instId = inst.instanceId;
    faderComp.dataset.paramId = faderParam.id;

    // dB conversion to fader position % (0% = top +10dB, 100% = bottom -60dB)
    const posPct = this.dbToFaderNorm(faderParam.value, faderParam.min, faderParam.max) * 100;

    faderComp.innerHTML = `
      <div class="fader-slot-cut" id="slot_${inst.instanceId}">
        <div class="fader-knob-handle" id="faderHandle_${inst.instanceId}" style="top: ${posPct}%;">
          <div class="fader-handle-white-line"></div>
        </div>
      </div>
      <div class="fader-dB-scale">
        <span>+10</span>
        <span>+5</span>
        <span>0</span>
        <span>-5</span>
        <span>-10</span>
        <span>-20</span>
        <span>-30</span>
        <span>-inf</span>
      </div>
    `;

    // Inline stereo LED meter ladder (24 segments each)
    const meterPair = document.createElement("div");
    meterPair.style.display = "flex";
    meterPair.style.gap = "2px";

    const meterL = document.createElement("div");
    meterL.className = "strip-meter-inline";
    meterL.id = `stripMeterL_${inst.instanceId}`;
    this.buildMeterSegments(meterL, 24);

    const meterR = document.createElement("div");
    meterR.className = "strip-meter-inline";
    meterR.id = `stripMeterR_${inst.instanceId}`;
    this.buildMeterSegments(meterR, 24);

    meterPair.appendChild(meterL);
    meterPair.appendChild(meterR);

    faderCompRow.appendChild(faderComp);
    faderCompRow.appendChild(meterPair);
    faderWrap.appendChild(faderCompRow);

    // Value Badge
    const valBadge = document.createElement("div");
    valBadge.className = "fader-val-label";
    valBadge.id = `faderValBadge_${inst.instanceId}`;
    valBadge.textContent = faderParam.formatted;
    faderWrap.appendChild(valBadge);

    // Hook fader dragging
    const handleEl = faderComp.querySelector(".fader-knob-handle");
    const slotEl = faderComp.querySelector(".fader-slot-cut");

    const startDrag = (e) => this.startFaderDrag(e, inst.instanceId, faderParam, handleEl, valBadge, slotEl);
    handleEl.addEventListener("mousedown", startDrag);
    slotEl.addEventListener("mousedown", startDrag);

    return faderWrap;
  }

  createMasterConsoleSection() {
    const master = document.createElement("div");
    master.className = "console-master-section";

    master.innerHTML = `
      <div class="master-section-title">MASTER 4-141 BUS SUMMING</div>

      <!-- Summing Amp Characteristics -->
      <div class="strip-sub-card">
        <div class="strip-sub-header">CONSOLE SUMMING AMPLIFIER</div>
        <div style="font-size: 10px; font-family: var(--font-mono); color: var(--wbs-gold); text-align: center; margin: 4px 0;">
          WBS 4-141 Active Summing
        </div>
        <div style="display: flex; justify-content: space-between; font-size: 9.5px; color: #a0a6b5; width: 100%; padding: 2px 4px;">
          <span>30V Rail Sag:</span>
          <strong style="color: var(--led-green);">40% Authentic</strong>
        </div>
        <div style="display: flex; justify-content: space-between; font-size: 9.5px; color: #a0a6b5; width: 100%; padding: 2px 4px;">
          <span>Backplane Crosstalk:</span>
          <strong style="color: var(--wbs-copper);">-82 dB</strong>
        </div>
        <div style="display: flex; justify-content: space-between; font-size: 9.5px; color: #a0a6b5; width: 100%; padding: 2px 4px;">
          <span>Discrete Iron:</span>
          <strong style="color: var(--wbs-gold);">Active Transformers</strong>
        </div>
      </div>

      <!-- POD22 Master Stereo Loudness Meters -->
      <div class="strip-sub-card" style="padding: 8px 4px;">
        <div class="strip-sub-header">POD22 LOUDNESS MONITOR</div>
        <div style="display: flex; justify-content: space-around; width: 100%; margin: 8px 0;">
          <div style="display: flex; flex-direction: column; align-items: center; gap: 4px;">
            <span style="font-size: 9px; font-family: var(--font-mono); color: #888;">L</span>
            <div class="strip-meter-inline" id="masterMeterL" style="height: 150px;"></div>
            <span style="font-size: 9px; font-family: var(--font-mono); color: var(--wbs-gold);" id="masterValL">-inf</span>
          </div>
          <div style="display: flex; flex-direction: column; align-items: center; gap: 4px;">
            <span style="font-size: 9px; font-family: var(--font-mono); color: #888;">R</span>
            <div class="strip-meter-inline" id="masterMeterR" style="height: 150px;"></div>
            <span style="font-size: 9px; font-family: var(--font-mono); color: var(--wbs-gold);" id="masterValR">-inf</span>
          </div>
        </div>

        <!-- Master Phase Correlation -->
        <div style="width: 100%; padding: 2px 6px;">
          <div style="display: flex; justify-content: space-between; font-size: 8px; font-family: var(--font-mono); color: #777;">
            <span>-1</span><span>0</span><span>+1</span>
          </div>
          <div style="position: relative; height: 6px; background: #0c0e14; border: 1px solid #222; border-radius: 3px; margin: 2px 0;">
            <div id="masterCorrNeedle" style="position: absolute; top: 0; bottom: 0; left: 100%; width: 3px; background: var(--wbs-gold); box-shadow: 0 0 4px var(--wbs-gold); border-radius: 1px;"></div>
          </div>
        </div>
      </div>

      <!-- Master Utility & Fader -->
      <div class="strip-fader-area" style="background: #12161f;">
        <div class="fader-buttons-row">
          <button class="btn-mini-action" id="btnMasterMono">MONO</button>
          <button class="btn-mini-action" id="btnMasterDim">DIM</button>
          <button class="btn-mini-action mute" id="btnMasterMute">MUTE ALL</button>
        </div>

        <div style="display: flex; justify-content: center; width: 100%; margin: 6px 0;">
          <div class="fader-slider-component" style="width: 60px;">
            <div class="fader-slot-cut" style="width: 8px;">
              <div class="fader-knob-handle" id="masterFaderHandle" style="top: 25%; width: 48px; background: linear-gradient(180deg, #ffd782 0%, #b38528 100%);">
                <div class="fader-handle-white-line" style="background: #fff;"></div>
              </div>
            </div>
            <div class="fader-dB-scale" style="right: -24px;">
              <span>+10</span>
              <span>+5</span>
              <span>0</span>
              <span>-5</span>
              <span>-10</span>
              <span>-20</span>
              <span>-30</span>
              <span>-inf</span>
            </div>
          </div>
        </div>

        <div class="fader-val-label" id="masterFaderVal" style="color: var(--wbs-gold); font-size: 11px;">MASTER: 0.0 dB</div>
      </div>
    `;

    // Pre-build master meter segments
    setTimeout(() => {
      const elML = master.querySelector("#masterMeterL");
      const elMR = master.querySelector("#masterMeterR");
      this.buildMeterSegments(elML, 28);
      this.buildMeterSegments(elMR, 28);
    }, 0);

    return master;
  }

  updateConsoleLiveValues() {
    this.instances.forEach((inst) => {
      // 1. Update meters in channel strip
      const elML = document.getElementById(`stripMeterL_${inst.instanceId}`);
      const elMR = document.getElementById(`stripMeterR_${inst.instanceId}`);
      if (elML && elMR && inst.meters) {
        this.updateInlineMeter(elML, inst.meters.vuL);
        this.updateInlineMeter(elMR, inst.meters.vuR);
      }

      // 2. Update Gain Reduction meter if present
      const elGrMeter = document.getElementById(`grMeter_${inst.instanceId}`);
      const elGrText = document.getElementById(`grText_${inst.instanceId}`);
      if (elGrMeter && inst.meters) {
        const grDb = Math.abs(inst.meters.gainReductionDb || 0);
        if (elGrText) elGrText.textContent = `${grDb.toFixed(1)} dB`;
        const segs = elGrMeter.children;
        const litCount = Math.min(8, Math.round((grDb / 16) * 8));
        for (let i = 0; i < segs.length; i++) {
          segs[i].style.background = (i < litCount) ? "var(--led-red)" : "#1a1e26";
          segs[i].style.boxShadow = (i < litCount) ? "0 0 4px var(--led-red-glow)" : "none";
        }
      }

      // 3. Update compact knobs if not currently being dragged
      if (inst.parameters) {
        inst.parameters.forEach((p) => {
          if (this.activeKnob && this.activeKnob.instId === inst.instanceId && this.activeKnob.paramId === p.id) {
            return; // Skip knob currently under user's cursor
          }
          const badge = document.getElementById(`cVal_${inst.instanceId}_${p.id}`);
          if (badge) badge.textContent = p.formatted;

          const unit = document.querySelector(`.compact-knob-unit[data-inst-id="${inst.instanceId}"][data-param-id="${p.id}"]`);
          if (unit) {
            const canvas = unit.querySelector(".compact-knob-canvas");
            if (canvas) this.drawCompactKnob(canvas, p.value, p.min, p.max);
          }
        });
      }

      // 4. Update Fader position if not dragging
      if (this.activeFader && this.activeFader.instId === inst.instanceId) {
        return; // Skip fader being moved
      }
      const handleEl = document.getElementById(`faderHandle_${inst.instanceId}`);
      const faderBadge = document.getElementById(`faderValBadge_${inst.instanceId}`);
      const params = inst.parameters || [];
      const faderParam = params.find((p) => p.name.toLowerCase().includes("fader")) ||
                         params.find((p) => p.name.toLowerCase().includes("level") || p.name.toLowerCase().includes("volume")) ||
                         params.find((p) => p.name.toLowerCase().includes("drive") || p.name.toLowerCase().includes("gain")) ||
                         params[0];
      if (handleEl && faderParam) {
        const posPct = this.dbToFaderNorm(faderParam.value, faderParam.min, faderParam.max) * 100;
        handleEl.style.top = `${posPct}%`;
      }
      if (faderBadge && faderParam) {
        faderBadge.textContent = faderParam.formatted;
      }
    });

    // 5. Update Master Section meters
    const activeInst = this.getActiveInstance();
    if (activeInst && activeInst.meters) {
      const elMML = document.getElementById("masterMeterL");
      const elMMR = document.getElementById("masterMeterR");
      const elMValL = document.getElementById("masterValL");
      const elMValR = document.getElementById("masterValR");
      const elMCorr = document.getElementById("masterCorrNeedle");

      if (elMML && elMMR) {
        this.updateInlineMeter(elMML, activeInst.meters.vuL);
        this.updateInlineMeter(elMMR, activeInst.meters.vuR);
      }
      if (elMValL) elMValL.textContent = `${activeInst.meters.vuL > -55 ? activeInst.meters.vuL.toFixed(1) : "-inf"} dB`;
      if (elMValR) elMValR.textContent = `${activeInst.meters.vuR > -55 ? activeInst.meters.vuR.toFixed(1) : "-inf"} dB`;
      if (elMCorr) {
        const c = activeInst.meters.correlation !== undefined ? activeInst.meters.correlation : 1.0;
        const pct = Math.max(0, Math.min(100, ((c + 1.0) / 2.0) * 100));
        elMCorr.style.left = `${pct}%`;
      }
    }
  }

  updateInlineMeter(meterEl, db) {
    if (!meterEl) return;
    const segments = meterEl.children;
    const total = segments.length;
    // Map -50 dB .. +6 dB to 0 .. total
    let litCount = 0;
    if (db > -50) {
      litCount = Math.round(((db + 50) / 56) * total);
      litCount = Math.max(0, Math.min(total, litCount));
    }

    for (let i = 0; i < total; i++) {
      const seg = segments[i];
      seg.className = "meter-segment";
      if (i < litCount) {
        if (i < total * 0.7) {
          seg.classList.add("lit-green");
        } else if (i < total * 0.88) {
          seg.classList.add("lit-amber");
        } else {
          seg.classList.add("lit-red");
        }
      }
    }
  }

  // Audio taper fader mapping
  dbToFaderNorm(db, minDb = -60, maxDb = 10) {
    // 0 dB at 25% from top (norm = 0.25)
    // +10 dB at top (norm = 0.0)
    // -60 dB at bottom (norm = 1.0)
    if (db >= 0) {
      const t = (maxDb - db) / (maxDb || 1); // 0 .. 1
      return Math.max(0, Math.min(0.25, t * 0.25));
    } else {
      const t = (-db) / (-minDb || 60); // 0 .. 1
      return Math.max(0.25, Math.min(1.0, 0.25 + t * 0.75));
    }
  }

  faderNormToDb(norm, minDb = -60, maxDb = 10) {
    norm = Math.max(0, Math.min(1, norm));
    if (norm <= 0.25) {
      const t = norm / 0.25;
      return maxDb - t * maxDb;
    } else {
      const t = (norm - 0.25) / 0.75;
      return -t * (-minDb);
    }
  }

  toggleMute(instanceId) {
    if (this.muteInstances.has(instanceId)) {
      this.muteInstances.delete(instanceId);
    } else {
      this.muteInstances.add(instanceId);
    }
    const btn = document.getElementById(`btnMute_${instanceId}`);
    if (btn) btn.classList.toggle("active", this.muteInstances.has(instanceId));
  }

  toggleSolo(instanceId) {
    if (this.soloInstances.has(instanceId)) {
      this.soloInstances.delete(instanceId);
    } else {
      this.soloInstances.add(instanceId);
    }
    const btn = document.getElementById(`btnSolo_${instanceId}`);
    if (btn) btn.classList.toggle("active", this.soloInstances.has(instanceId));
  }

  // =========================================================================
  // 2. SINGLE MODULE ZOOM VIEW (CHASSIS RACK WITH FLUTED KNOBS & SCHEMATIC)
  // =========================================================================

  renderActiveInstance() {
    const inst = this.getActiveInstance();
    if (!inst) return;

    if (this.elModuleTitle) this.elModuleTitle.textContent = inst.title;
    if (this.elModuleSubtitle) this.elModuleSubtitle.textContent = `Model ${inst.modelCode} | Slot #${inst.slotIndex} | Instance: 0x${inst.instanceId.toString(16).toUpperCase()}`;
    if (this.elMetaHost) this.elMetaHost.textContent = inst.hostName;
    if (this.elMetaPid) this.elMetaPid.textContent = inst.pid;
    if (this.elMetaRate) this.elMetaRate.textContent = `${inst.sampleRate / 1000} kHz`;
    if (this.elMetaLatency) this.elMetaLatency.textContent = `${inst.latencySamples} smp`;

    // Authentic Vector Faceplate Banner (Unified Cairo Single-Source Geometry)
    const isPod = (inst.moduleIndex === 8 || inst.modelCode === "POD22A" || inst.modelCode === "POD22");
    const podToolbar = isPod ? `
      <div style="display: flex; gap: 8px; margin-bottom: 8px; justify-content: center; flex-wrap: wrap;">
        <button class="btn ${this.pod22Variant === 'stereo' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('stereo')">2-CH Stereo</button>
        <button class="btn ${this.pod22Variant === '51' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('51')">5.1 Surround</button>
        <button class="btn ${this.pod22Variant === '32' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('32')">32 Inputs</button>
        <button class="btn ${this.pod22Variant === '64' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('64')">64 Inputs</button>
        <button class="btn ${this.pod22Variant === 'config' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px; border-color: var(--wbs-gold);" onclick="window.wbsApp.setPod22Mode('config')">⚙ Config</button>
      </div>` : '';

    let faceplateEl = document.getElementById("activeModuleFaceplateSvg");
    if (!faceplateEl && this.elChassisRack) {
      const faceplateContainer = document.createElement("div");
      faceplateContainer.id = "activeModuleFaceplateContainer";
      faceplateContainer.style.cssText = "display: flex; flex-direction: column; justify-content: center; align-items: center; width: 100%; margin: 12px 0; background: #0b0c0f; padding: 12px; border-radius: 4px; border: 1px solid #1a1d24;";
      faceplateContainer.innerHTML = `
        ${podToolbar}
        <img id="activeModuleFaceplateSvg" src="/api/render_svg?module=${inst.moduleIndex || 0}&theme=${this.cadTheme ? "cad" : "real"}${isPod ? `&variant=${this.pod22Variant}` : ""}" style="max-height: 480px; max-width: 100%; object-fit: contain; filter: drop-shadow(0 8px 24px rgba(0,0,0,0.7));" alt="${inst.title} Hardware Vector Faceplate">
      `;
      const rackBody = this.elChassisRack.querySelector(".chassis-body") || this.elChassisRack;
      rackBody.insertBefore(faceplateContainer, rackBody.firstChild);
      faceplateEl = document.getElementById("activeModuleFaceplateSvg");
    } else if (faceplateEl) {
      const targetSrc = `/api/render_svg?module=${inst.moduleIndex || 0}&theme=${this.cadTheme ? "cad" : "real"}${this.showSignalPath ? "&signal=1" : ""}${isPod ? `&variant=${this.pod22Variant}` : ""}`;
      if (faceplateEl.getAttribute("src") !== targetSrc) {
        faceplateEl.src = targetSrc;
      }
    }

    this.renderKnobs(inst.parameters || [], inst.instanceId);
    this.renderSwitches(inst.parameters || [], inst.instanceId);
    this.renderMeters(inst.meters || {});
    this.renderSchematic(inst.moduleIndex);
  }

  renderOfflineCatalog() {
    const cat = this.catalog.find((c) => c.index === this.offlineModuleIndex) || this.catalog[0];
    if (!cat) return;

    if (this.elModuleTitle) this.elModuleTitle.textContent = cat.title;
    if (this.elModuleSubtitle) this.elModuleSubtitle.textContent = `${cat.description} (Offline Preview)`;
    if (this.elMetaHost) this.elMetaHost.textContent = "Offline";
    if (this.elMetaPid) this.elMetaPid.textContent = "-";
    if (this.elMetaRate) this.elMetaRate.textContent = "48 kHz";
    if (this.elMetaLatency) this.elMetaLatency.textContent = "0 smp";

    const isPod = (cat.index === 8);
    const podToolbar = isPod ? `
      <div style="display: flex; gap: 8px; margin-bottom: 8px; justify-content: center; flex-wrap: wrap;">
        <button class="btn ${this.pod22Variant === 'stereo' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('stereo')">2-CH Stereo</button>
        <button class="btn ${this.pod22Variant === '51' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('51')">5.1 Surround</button>
        <button class="btn ${this.pod22Variant === '32' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('32')">32 Inputs</button>
        <button class="btn ${this.pod22Variant === '64' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px;" onclick="window.wbsApp.setPod22Mode('64')">64 Inputs</button>
        <button class="btn ${this.pod22Variant === 'config' ? 'btn-active' : ''}" style="font-size: 11px; padding: 4px 10px; border-color: var(--wbs-gold);" onclick="window.wbsApp.setPod22Mode('config')">⚙ Config</button>
      </div>` : '';

    let faceplateEl = document.getElementById("activeModuleFaceplateSvg");
    if (!faceplateEl && this.elChassisRack) {
      const faceplateContainer = document.createElement("div");
      faceplateContainer.id = "activeModuleFaceplateContainer";
      faceplateContainer.style.cssText = "display: flex; flex-direction: column; justify-content: center; align-items: center; width: 100%; margin: 12px 0; background: #0b0c0f; padding: 12px; border-radius: 4px; border: 1px solid #1a1d24;";
      faceplateContainer.innerHTML = `
        ${podToolbar}
        <img id="activeModuleFaceplateSvg" src="/api/render_svg?module=${cat.index || 0}&theme=${this.cadTheme ? "cad" : "real"}${isPod ? `&variant=${this.pod22Variant}` : ""}" style="max-height: 480px; max-width: 100%; object-fit: contain; filter: drop-shadow(0 8px 24px rgba(0,0,0,0.7));" alt="${cat.title} Hardware Vector Faceplate">
      `;
      const rackBody = this.elChassisRack.querySelector(".chassis-body") || this.elChassisRack;
      rackBody.insertBefore(faceplateContainer, rackBody.firstChild);
    } else if (faceplateEl) {
      faceplateEl.src = `/api/render_svg?module=${cat.index || 0}&theme=${this.cadTheme ? "cad" : "real"}${isPod ? `&variant=${this.pod22Variant}` : ""}`;
    }

    this.renderSchematic(cat.index);
    if (this.elKnobsGrid) {
      this.elKnobsGrid.innerHTML = `
        <div style="grid-column: 1/-1; padding: 24px; text-align: center; color: var(--wbs-text-dim);">
          <p>No active audio plugin instance running in REAPER or Standalone.</p>
          <p style="margin-top: 8px; font-size: 12px;">Click <strong>"Launch Module"</strong> above to start live audio processing and real-time parameters.</p>
        </div>
      `;
    }
    if (this.elSwitchesGrid) this.elSwitchesGrid.innerHTML = "";
    if (this.elParamsTableBody) this.elParamsTableBody.innerHTML = "";
  }

  renderKnobs(parameters, instanceId) {
    if (!this.elKnobsGrid) return;

    const knobParams = parameters.filter((p) => {
      const isSwitch = (p.min === 0 && p.max === 1 && p.flags & 1);
      return !isSwitch;
    });

    const currentIds = Array.from(this.elKnobsGrid.children).map((c) => c.dataset.paramId);
    const newIds = knobParams.map((p) => String(p.id));
    const needsRebuild = JSON.stringify(currentIds) !== JSON.stringify(newIds);

    if (needsRebuild) {
      this.elKnobsGrid.innerHTML = "";
      knobParams.forEach((p) => {
        const card = document.createElement("div");
        card.className = "knob-card";
        card.dataset.paramId = p.id;

        card.innerHTML = `
          <div class="knob-canvas-wrap">
            <canvas class="knob-canvas" width="80" height="80"></canvas>
          </div>
          <div class="knob-label" title="${p.name}">${p.name}</div>
          <div class="knob-value-badge" id="valBadge_${instanceId}_${p.id}">${p.formatted}</div>
          <div class="knob-limits">
            <span>${p.min}</span>
            <span>${p.max}</span>
          </div>
        `;

        const canvas = card.querySelector(".knob-canvas");
        const wrap = card.querySelector(".knob-canvas-wrap");
        const badge = card.querySelector(".knob-value-badge");

        wrap.addEventListener("mousedown", (e) => this.startKnobDrag(e, instanceId, p, canvas, badge));
        wrap.addEventListener("wheel", (e) => this.handleKnobWheel(e, p, instanceId), { passive: false });
        wrap.addEventListener("dblclick", () => this.sendParameter(instanceId, p.id, p.default));

        this.elKnobsGrid.appendChild(card);
        this.drawKnob(canvas, p.value, p.min, p.max);
      });
    } else {
      knobParams.forEach((p) => {
        if (this.activeKnob && this.activeKnob.paramId === p.id) return;
        const card = this.elKnobsGrid.querySelector(`[data-param-id="${p.id}"]`);
        if (!card) return;
        const canvas = card.querySelector(".knob-canvas");
        const badge = card.querySelector(".knob-value-badge");
        if (badge) badge.textContent = p.formatted;
        this.drawKnob(canvas, p.value, p.min, p.max);
      });
    }
  }

  renderSwitches(parameters, instanceId) {
    if (!this.elSwitchesGrid) return;
    const switchParams = parameters.filter((p) => p.min === 0 && p.max === 1);

    const currentIds = Array.from(this.elSwitchesGrid.children).map((c) => c.dataset.paramId);
    const newIds = switchParams.map((p) => String(p.id));
    const needsRebuild = JSON.stringify(currentIds) !== JSON.stringify(newIds);

    if (needsRebuild) {
      this.elSwitchesGrid.innerHTML = "";
      switchParams.forEach((p) => {
        const btn = document.createElement("button");
        btn.dataset.paramId = p.id;
        const isEngaged = p.value >= 0.5;
        const isBypass = p.name.toLowerCase().includes("bypass") || p.name.toLowerCase().includes("mute");
        btn.className = `wbs-toggle-btn ${isEngaged ? "active" : ""} ${isBypass ? "red" : "green"}`;

        btn.innerHTML = `
          <div class="toggle-led-lamp"></div>
          <span class="toggle-btn-label">${p.name}</span>
        `;

        btn.addEventListener("click", () => {
          const isCurrentlyEngaged = btn.classList.contains("active");
          const target = isCurrentlyEngaged ? 0.0 : 1.0;
          this.sendParameter(instanceId, p.id, target);
        });

        this.elSwitchesGrid.appendChild(btn);
      });
    } else {
      switchParams.forEach((p) => {
        const btn = this.elSwitchesGrid.querySelector(`[data-param-id="${p.id}"]`);
        if (btn) {
          const isEngaged = p.value >= 0.5;
          btn.classList.toggle("active", isEngaged);
        }
      });
    }
  }

  renderMeters(meters) {
    const vuL = meters.vuL || -60;
    const vuR = meters.vuR || -60;
    this.updateInlineMeter(this.elMeterL, vuL);
    this.updateInlineMeter(this.elMeterR, vuR);

    if (this.elVuReadoutL) this.elVuReadoutL.textContent = `${vuL > -55 ? vuL.toFixed(1) : "-inf"} dB`;
    if (this.elVuReadoutR) this.elVuReadoutR.textContent = `${vuR > -55 ? vuR.toFixed(1) : "-inf"} dB`;

    const corr = meters.correlation !== undefined ? meters.correlation : 1.0;
    const corrPct = Math.max(0, Math.min(100, ((corr + 1.0) / 2.0) * 100));
    if (this.elCorrNeedle) this.elCorrNeedle.style.left = `${corrPct}%`;
    if (this.elCorrValue) this.elCorrValue.textContent = corr.toFixed(2);
  }

  renderSchematic(moduleIndex) {
    if (!this.elSchematicSvg) return;
    const cat = this.catalog.find((c) => c.index === moduleIndex) || this.catalog[0];
    if (!cat) return;

    if (this._lastRenderedSchematicModule === moduleIndex) {
      return; // Already rendered! Do not wipe SVG innerHTML 30 times a second!
    }
    this._lastRenderedSchematicModule = moduleIndex;

    if (this.elSchematicCaption) {
      this.elSchematicCaption.textContent = cat.circuitSummary || cat.description;
    }

    let svgHtml = `
      <defs>
        <filter id="glow" x="-20%" y="-20%" width="140%" height="140%">
          <feGaussianBlur stdDeviation="3" result="blur" />
          <feComposite in="SourceGraphic" in2="blur" operator="over" />
        </filter>
        <linearGradient id="wireGrad" x1="0%" y1="0%" x2="100%" y2="0%">
          <stop offset="0%" stop-color="#c87533" />
          <stop offset="100%" stop-color="#e6b85c" />
        </linearGradient>
      </defs>
    `;

    (cat.wires || []).forEach((w) => {
      const fromNode = cat.nodes.find((n) => n.id === w.from);
      const toNode = cat.nodes.find((n) => n.id === w.to);
      if (fromNode && toNode) {
        svgHtml += `
          <line x1="${fromNode.x}" y1="${fromNode.y}" x2="${toNode.x}" y2="${toNode.y}" 
                stroke="url(#wireGrad)" stroke-width="2.5" opacity="0.8" />
          <circle cx="${(fromNode.x + toNode.x) / 2}" cy="${(fromNode.y + toNode.y) / 2}" r="2" fill="#fff" opacity="0.6">
            <animate attributeName="opacity" values="0.2;1;0.2" dur="1.2s" repeatCount="indefinite" />
          </circle>
        `;
      }
    });

    (cat.nodes || []).forEach((n) => {
      const isIO = n.type === "input" || n.type === "output";
      const fillColor = isIO ? "#1d232c" : "#262d3a";
      const strokeColor = isIO ? "#e6b85c" : "#3b4556";

      svgHtml += `
        <g transform="translate(${n.x}, ${n.y})">
          <circle r="14" fill="${fillColor}" stroke="${strokeColor}" stroke-width="2" filter="url(#glow)" />
          <text y="28" font-size="10" font-family="var(--font-mono)" fill="#a0a8b6" text-anchor="middle" font-weight="600">${n.label}</text>
        </g>
      `;
    });

    this.elSchematicSvg.setAttribute("viewBox", "0 0 780 140");
    this.elSchematicSvg.innerHTML = svgHtml;
  }

  // =========================================================================
  // 3. COMPLETE PARAMETER MATRIX & TABLE VIEW
  // =========================================================================

  renderParamsTable() {
    if (!this.elParamsTableBody) return;

    let allParams = [];
    this.instances.forEach((inst) => {
      (inst.parameters || []).forEach((p) => {
        allParams.push({
          instId: inst.instanceId,
          instTitle: inst.title,
          instModel: inst.modelCode,
          ...p
        });
      });
    });

    const filtered = allParams.filter((p) => {
      if (!this.searchFilter) return true;
      return (
        p.name.toLowerCase().includes(this.searchFilter) ||
        (p.module || "").toLowerCase().includes(this.searchFilter) ||
        p.instModel.toLowerCase().includes(this.searchFilter) ||
        String(p.id).includes(this.searchFilter)
      );
    });

    const tableKeys = filtered.map((p) => `${p.instId}:${p.id}`).join(",");
    const needsTableRebuild = (this._lastTableKeys !== tableKeys);
    this._lastTableKeys = tableKeys;

    if (needsTableRebuild) {
      this.elParamsTableBody.innerHTML = "";
      filtered.forEach((p) => {
        const row = document.createElement("tr");
        row.innerHTML = `
          <td style="font-family:var(--font-mono); color:var(--wbs-text-muted);">#${p.id}</td>
          <td><strong>${p.instModel}</strong> <span style="font-size:11px; color:#888;">(${p.instTitle})</span></td>
          <td><strong>${p.name}</strong></td>
          <td><span class="meta-badge">${p.module || "General"}</span></td>
          <td class="param-val-code" id="tVal_${p.instId}_${p.id}">${p.formatted}</td>
          <td>
            <input type="range" class="param-slider-inline" 
                   min="${p.min}" max="${p.max}" step="${(p.max - p.min) / 100}" 
                   value="${p.value}" data-inst-id="${p.instId}" data-param-id="${p.id}">
          </td>
          <td style="font-family:var(--font-mono); font-size:11px; color:#777;">[${p.min} .. ${p.max}] ${p.unit}</td>
        `;

        const slider = row.querySelector(".param-slider-inline");
        slider.addEventListener("input", (e) => {
          const val = parseFloat(e.target.value);
          this.sendParameter(p.instId, p.id, val);
        });

        this.elParamsTableBody.appendChild(row);
      });
    } else {
      // In-place value updates without rebuilding DOM
      filtered.forEach((p) => {
        const valEl = document.getElementById(`tVal_${p.instId}_${p.id}`);
        if (valEl && valEl.textContent !== p.formatted) {
          valEl.textContent = p.formatted;
        }
        const slider = this.elParamsTableBody.querySelector(`.param-slider-inline[data-inst-id="${p.instId}"][data-param-id="${p.id}"]`);
        if (slider && document.activeElement !== slider) {
          if (Math.abs(parseFloat(slider.value) - p.value) > 0.001) {
            slider.value = p.value;
          }
        }
      });
    }
  }

  // =========================================================================
  // KNOB & FADER INTERACTION & CANVAS GRAPHICS
  // =========================================================================

  drawKnob(canvas, value, min, max) {
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    const w = canvas.width;
    const h = canvas.height;
    const cx = w / 2;
    const cy = h / 2;
    const r = 32;

    ctx.clearRect(0, 0, w, h);

    const norm = Math.max(0, Math.min(1, (value - min) / (max - min || 1)));
    const startAngle = -0.75 * Math.PI;
    const endAngle = 0.75 * Math.PI;
    const curAngle = startAngle + norm * (endAngle - startAngle);

    if (this.cadTheme) {
      // Clean CAD Technical Manual Drawing Mode: Strictly Without Colour
      ctx.lineWidth = 1.2;
      ctx.strokeStyle = "#1a1a1a";

      // Outer concentric calibration circle
      ctx.beginPath();
      ctx.arc(cx, cy, r + 4, 0, 2 * Math.PI);
      ctx.stroke();

      // Calibration Ticks
      for (let i = 0; i < 11; i++) {
        const a = startAngle + (i / 10) * (endAngle - startAngle);
        const tR1 = r + 4;
        const tR2 = (i === 0 || i === 10 || i === 5) ? (r + 8.5) : (r + 6.5);
        ctx.lineWidth = (i === 0 || i === 10 || i === 5) ? 1.5 : 1.0;
        ctx.beginPath();
        ctx.moveTo(cx + tR1 * Math.cos(a), cy + tR1 * Math.sin(a));
        ctx.lineTo(cx + tR2 * Math.cos(a), cy + tR2 * Math.sin(a));
        ctx.stroke();
      }

      // Inner knob body circle (clean white fill, dark stroke)
      ctx.beginPath();
      ctx.arc(cx, cy, r - 3, 0, 2 * Math.PI);
      ctx.fillStyle = "#ffffff";
      ctx.fill();
      ctx.lineWidth = 1.2;
      ctx.strokeStyle = "#1a1a1a";
      ctx.stroke();

      // Precision Indicator Line (monochrome black ink, no colour)
      ctx.lineWidth = 2.2;
      ctx.strokeStyle = "#1a1a1a";
      ctx.beginPath();
      ctx.moveTo(cx, cy);
      ctx.lineTo(cx + (r - 4) * Math.cos(curAngle), cy + (r - 4) * Math.sin(curAngle));
      ctx.stroke();

      // Center hub dot
      ctx.beginPath();
      ctx.arc(cx, cy, 3, 0, 2 * Math.PI);
      ctx.fillStyle = "#1a1a1a";
      ctx.fill();
      return;
    }

    // Track ring
    ctx.lineWidth = 4;
    ctx.strokeStyle = "#1b2028";
    ctx.beginPath();
    ctx.arc(cx, cy, r + 4, startAngle, endAngle);
    ctx.stroke();

    // Active gold arc
    if (norm > 0) {
      const grad = ctx.createLinearGradient(0, h, w, 0);
      grad.addColorStop(0, "#c87533");
      grad.addColorStop(1, "#e6b85c");
      ctx.strokeStyle = grad;
      ctx.beginPath();
      ctx.arc(cx, cy, r + 4, startAngle, curAngle);
      ctx.stroke();
    }

    // Knurled Daven Rim
    ctx.beginPath();
    ctx.arc(cx, cy, r, 0, 2 * Math.PI);
    ctx.fillStyle = "#1e222b";
    ctx.fill();
    ctx.strokeStyle = "#384152";
    ctx.lineWidth = 2;
    ctx.stroke();

    // Metallic Face
    const radGrad = ctx.createRadialGradient(cx - 6, cy - 6, 2, cx, cy, r - 4);
    radGrad.addColorStop(0, "#3a4253");
    radGrad.addColorStop(0.7, "#232833");
    radGrad.addColorStop(1, "#171a21");
    ctx.beginPath();
    ctx.arc(cx, cy, r - 5, 0, 2 * Math.PI);
    ctx.fillStyle = radGrad;
    ctx.fill();

    // Fluted Ridges (8 notches)
    ctx.strokeStyle = "rgba(255, 255, 255, 0.15)";
    ctx.lineWidth = 1.5;
    for (let i = 0; i < 8; i++) {
      const a = (i / 8) * 2 * Math.PI;
      const x1 = cx + (r - 7) * Math.cos(a);
      const y1 = cy + (r - 7) * Math.sin(a);
      const x2 = cx + (r - 2) * Math.cos(a);
      const y2 = cy + (r - 2) * Math.sin(a);
      ctx.beginPath();
      ctx.moveTo(x1, y1);
      ctx.lineTo(x2, y2);
      ctx.stroke();
    }

    // Indicator Needle / Dot
    const ptrR = r - 10;
    const px = cx + ptrR * Math.cos(curAngle);
    const py = cy + ptrR * Math.sin(curAngle);

    ctx.beginPath();
    ctx.arc(px, py, 3, 0, 2 * Math.PI);
    ctx.fillStyle = "#e6b85c";
    ctx.shadowColor = "rgba(230, 184, 92, 0.8)";
    ctx.shadowBlur = 6;
    ctx.fill();
    ctx.shadowBlur = 0;
  }

  drawCompactKnob(canvas, value, min, max) {
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    const w = canvas.width;
    const h = canvas.height;
    const cx = w / 2;
    const cy = h / 2;
    const r = 16;

    ctx.clearRect(0, 0, w, h);

    const norm = Math.max(0, Math.min(1, (value - min) / (max - min || 1)));
    const startAngle = -0.75 * Math.PI;
    const endAngle = 0.75 * Math.PI;
    const curAngle = startAngle + norm * (endAngle - startAngle);

    if (this.cadTheme) {
      // CAD mode: monochrome line drawing without colour
      ctx.lineWidth = 1.2;
      ctx.strokeStyle = "#1a1a1a";
      ctx.beginPath();
      ctx.arc(cx, cy, r + 2, 0, 2 * Math.PI);
      ctx.stroke();

      ctx.beginPath();
      ctx.arc(cx, cy, r - 2, 0, 2 * Math.PI);
      ctx.fillStyle = "#ffffff";
      ctx.fill();
      ctx.stroke();

      const x1 = cx;
      const y1 = cy;
      const x2 = cx + (r - 3) * Math.cos(curAngle);
      const y2 = cy + (r - 3) * Math.sin(curAngle);
      ctx.lineWidth = 1.8;
      ctx.beginPath();
      ctx.moveTo(x1, y1);
      ctx.lineTo(x2, y2);
      ctx.stroke();

      ctx.beginPath();
      ctx.arc(cx, cy, 2, 0, 2 * Math.PI);
      ctx.fillStyle = "#1a1a1a";
      ctx.fill();
      return;
    }

    // Background track ring
    ctx.lineWidth = 3;
    ctx.strokeStyle = "#171a22";
    ctx.beginPath();
    ctx.arc(cx, cy, r + 3, startAngle, endAngle);
    ctx.stroke();

    // Active arc
    if (norm > 0) {
      ctx.strokeStyle = "#e6b85c";
      ctx.beginPath();
      ctx.arc(cx, cy, r + 3, startAngle, curAngle);
      ctx.stroke();
    }

    // Outer Daven Rim
    ctx.beginPath();
    ctx.arc(cx, cy, r, 0, 2 * Math.PI);
    ctx.fillStyle = "#1e222a";
    ctx.fill();
    ctx.strokeStyle = "#384152";
    ctx.lineWidth = 1.5;
    ctx.stroke();

    // Center Cap
    ctx.beginPath();
    ctx.arc(cx, cy, r - 4, 0, 2 * Math.PI);
    ctx.fillStyle = "#2a313d";
    ctx.fill();

    // Indicator Line
    const x1 = cx + (r - 9) * Math.cos(curAngle);
    const y1 = cy + (r - 9) * Math.sin(curAngle);
    const x2 = cx + (r - 2) * Math.cos(curAngle);
    const y2 = cy + (r - 2) * Math.sin(curAngle);

    ctx.strokeStyle = "#e6b85c";
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(x1, y1);
    ctx.lineTo(x2, y2);
    ctx.stroke();
  }

  drawFocusKnob(canvas, value, min, max, capColor = "slate") {
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    const w = canvas.width;
    const h = canvas.height;
    const cx = w / 2;
    const cy = h / 2;
    const r = Math.min(cx, cy) - 6;

    ctx.clearRect(0, 0, w, h);

    const norm = Math.max(0, Math.min(1, (value - min) / (max - min || 1)));
    const startAngle = -0.75 * Math.PI;
    const endAngle = 0.75 * Math.PI;
    const curAngle = startAngle + norm * (endAngle - startAngle);

    // Track ring
    ctx.lineWidth = 3;
    ctx.strokeStyle = "#171c24";
    ctx.beginPath();
    ctx.arc(cx, cy, r + 3, startAngle, endAngle);
    ctx.stroke();

    // Active gold arc
    if (norm > 0) {
      ctx.strokeStyle = "#e6b85c";
      ctx.beginPath();
      ctx.arc(cx, cy, r + 3, startAngle, curAngle);
      ctx.stroke();
    }

    // Daven knurled outer rim
    ctx.beginPath();
    ctx.arc(cx, cy, r, 0, 2 * Math.PI);
    ctx.fillStyle = "#1e222b";
    ctx.fill();
    ctx.strokeStyle = "#384152";
    ctx.lineWidth = 1.5;
    ctx.stroke();

    // Fluted ridges (8 notches around rim)
    ctx.strokeStyle = "rgba(255, 255, 255, 0.18)";
    ctx.lineWidth = 1.2;
    for (let i = 0; i < 8; i++) {
      const a = (i / 8) * 2 * Math.PI;
      const x1 = cx + (r - 5) * Math.cos(a);
      const y1 = cy + (r - 5) * Math.sin(a);
      const x2 = cx + (r - 1) * Math.cos(a);
      const y2 = cy + (r - 1) * Math.sin(a);
      ctx.beginPath();
      ctx.moveTo(x1, y1);
      ctx.lineTo(x2, y2);
      ctx.stroke();
    }

    // Center Cap with authentic console colors (Red, Blue, Green, Amber, Yellow, Slate)
    let grad0 = "#3a4253", grad1 = "#1a1d24";
    if (capColor === "red") {
      grad0 = "#e53935"; grad1 = "#8e0000";
    } else if (capColor === "blue") {
      grad0 = "#1e88e5"; grad1 = "#0d47a1";
    } else if (capColor === "green") {
      grad0 = "#43a047"; grad1 = "#1b5e20";
    } else if (capColor === "amber") {
      grad0 = "#fb8c00"; grad1 = "#e65100";
    } else if (capColor === "yellow") {
      grad0 = "#fdd835"; grad1 = "#f57f17";
    }

    const radGrad = ctx.createRadialGradient(cx - 3, cy - 3, 2, cx, cy, r - 5);
    radGrad.addColorStop(0, grad0);
    radGrad.addColorStop(1, grad1);
    ctx.beginPath();
    ctx.arc(cx, cy, r - 5, 0, 2 * Math.PI);
    ctx.fillStyle = radGrad;
    ctx.fill();
    ctx.strokeStyle = "rgba(0,0,0,0.6)";
    ctx.lineWidth = 1;
    ctx.stroke();

    // Pointer indicator line (Black on yellow knobs, white on other colors)
    const x1 = cx + (r - 11) * Math.cos(curAngle);
    const y1 = cy + (r - 11) * Math.sin(curAngle);
    const x2 = cx + (r - 2) * Math.cos(curAngle);
    const y2 = cy + (r - 2) * Math.sin(curAngle);

    const isYellow = (capColor === "yellow" || capColor === "amber");
    ctx.strokeStyle = isYellow ? "#111111" : "#ffffff";
    ctx.lineWidth = 2.5;
    ctx.lineCap = "round";
    ctx.beginPath();
    ctx.moveTo(x1, y1);
    ctx.lineTo(x2, y2);
    ctx.stroke();
  }

  startKnobDrag(e, instanceId, param, canvas, badge) {
    e.preventDefault();
    this.activeKnob = {
      instId: instanceId,
      paramId: param.id,
      startY: e.clientY,
      startVal: param.value,
      min: param.min,
      max: param.max,
      step: (param.max - param.min) / 150,
      canvas: canvas,
      badge: badge,
      isCompact: false
    };
  }

  startCompactKnobDrag(e, instanceId, param, canvas, badge) {
    e.preventDefault();
    this.activeKnob = {
      instId: instanceId,
      paramId: param.id,
      startY: e.clientY,
      startVal: param.value,
      min: param.min,
      max: param.max,
      step: (param.max - param.min) / 120,
      canvas: canvas,
      badge: badge,
      isCompact: true,
      unit: param.unit || ""
    };
  }

  startFocusKnobDrag(e, instanceId, param, canvas, badge, capColor = "slate") {
    e.preventDefault();
    this.activeKnob = {
      instId: instanceId,
      paramId: param.id,
      startY: e.clientY,
      startVal: param.value,
      min: param.min,
      max: param.max,
      step: (param.max - param.min) / 120,
      canvas: canvas,
      badge: badge,
      isFocus: true,
      capColor: capColor,
      unit: param.unit || ""
    };
  }

  startFocusFaderDrag(e, instanceId, param, handleEl, badgeEl, slotEl) {
    e.preventDefault();
    const rect = slotEl.getBoundingClientRect();
    const trackHeight = rect.height || 250;

    this.activeFader = {
      instId: instanceId,
      paramId: param.id,
      startY: e.clientY,
      startVal: param.value,
      min: param.min,
      max: param.max,
      rectTop: rect.top,
      trackHeight: trackHeight,
      handleEl: handleEl,
      badgeEl: badgeEl
    };

    const clickNorm = Math.max(0, Math.min(1, (e.clientY - rect.top) / trackHeight));
    const newVal = this.faderNormToDb(clickNorm, param.min, param.max);
    this.sendParameter(instanceId, param.id, newVal);

    if (handleEl) handleEl.style.top = `${clickNorm * 100}%`;
    if (badgeEl) badgeEl.textContent = `${newVal >= 0 ? "+" : ""}${newVal.toFixed(1)} dB`;
  }

  startFaderDrag(e, instanceId, param, handleEl, badgeEl, slotEl) {
    e.preventDefault();
    const rect = slotEl.getBoundingClientRect();
    const trackHeight = rect.height; // ~140px

    this.activeFader = {
      instId: instanceId,
      paramId: param.id,
      startY: e.clientY,
      startVal: param.value,
      min: param.min,
      max: param.max,
      rectTop: rect.top,
      trackHeight: trackHeight,
      handleEl: handleEl,
      badgeEl: badgeEl
    };

    // Immediate jump to click position if clicked on slot
    const clickNorm = Math.max(0, Math.min(1, (e.clientY - rect.top) / trackHeight));
    const newVal = this.faderNormToDb(clickNorm, param.min, param.max);
    this.sendParameter(instanceId, param.id, newVal);

    if (handleEl) handleEl.style.top = `${clickNorm * 100}%`;
    if (badgeEl) badgeEl.textContent = `${newVal >= 0 ? "+" : ""}${newVal.toFixed(1)} dB`;
  }

  handleGlobalMouseMove(e) {
    // 1. Knob dragging
    if (this.activeKnob) {
      const dy = this.activeKnob.startY - e.clientY;
      const delta = dy * this.activeKnob.step;
      let newVal = this.activeKnob.startVal + delta;
      newVal = Math.max(this.activeKnob.min, Math.min(this.activeKnob.max, newVal));

      this.sendParameter(this.activeKnob.instId, this.activeKnob.paramId, newVal);

      if (this.activeKnob.canvas) {
        if (this.activeKnob.isFocus) {
          this.drawFocusKnob(this.activeKnob.canvas, newVal, this.activeKnob.min, this.activeKnob.max, this.activeKnob.capColor);
        } else if (this.activeKnob.isCompact) {
          this.drawCompactKnob(this.activeKnob.canvas, newVal, this.activeKnob.min, this.activeKnob.max);
        } else {
          this.drawKnob(this.activeKnob.canvas, newVal, this.activeKnob.min, this.activeKnob.max);
        }
      }
      if (this.activeKnob.badge) {
        let txt = `${newVal.toFixed(1)}`;
        if (this.activeKnob.unit) txt += ` ${this.activeKnob.unit}`;
        this.activeKnob.badge.textContent = txt;
      }
    }

    // 2. Fader dragging
    if (this.activeFader) {
      const f = this.activeFader;
      const norm = Math.max(0, Math.min(1, (e.clientY - f.rectTop) / f.trackHeight));
      const newVal = this.faderNormToDb(norm, f.min, f.max);

      this.sendParameter(f.instId, f.paramId, newVal);

      if (f.handleEl) f.handleEl.style.top = `${norm * 100}%`;
      if (f.badgeEl) f.badgeEl.textContent = `${newVal >= 0 ? "+" : ""}${newVal.toFixed(1)} dB`;
    }
  }

  handleGlobalMouseUp() {
    this.activeKnob = null;
    this.activeFader = null;
  }

  handleKnobWheel(e, param, instanceId) {
    e.preventDefault();
    const instId = instanceId || (this.getActiveInstance() ? this.getActiveInstance().instanceId : 0);
    const range = param.max - param.min;
    const step = range * 0.02 * (e.deltaY < 0 ? 1 : -1);
    let newVal = param.value + step;
    newVal = Math.max(param.min, Math.min(param.max, newVal));
    this.sendParameter(instId, param.id, newVal);
  }

  sendParameter(instanceId, paramId, value) {
    // 1. Update local cache immediately for ultra-responsive feel
    const inst = this.instances.find((i) => i.instanceId === instanceId);
    if (inst && inst.parameters) {
      const p = inst.parameters.find((param) => param.id === paramId);
      if (p) p.value = value;
    }

    // 2. Send via WebSocket if open
    if (this.ws && this.ws.readyState === WebSocket.OPEN) {
      this.ws.send(JSON.stringify({
        type: "set_parameter",
        instanceId: instanceId,
        paramId: paramId,
        value: value
      }));
    } else {
      // Fallback HTTP POST
      fetch(`/api/instances/${instanceId}/parameters/${paramId}`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ value: value })
      }).catch(console.error);
    }
  }

  async launchStandalone(moduleIndex) {
    try {
      const res = await fetch(`/api/launch_standalone`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ moduleIndex: moduleIndex })
      });
      const data = await res.json();
      if (data.status === "ok") {
        console.log(`Launched module #${moduleIndex}`);
      }
    } catch (err) {
      console.error("Failed to launch standalone:", err);
    }
  }

  async rescanReaper() {
    try {
      const res = await fetch(`/api/rescan_reaper`, { method: "POST" });
      const data = await res.json();
      alert(data.message || "REAPER rescan triggered!");
    } catch (err) {
      alert("Failed to trigger REAPER rescan.");
    }
  }

  // =========================================================================
  // R6400 Broadcast Matrix Router & Field Panels Aggregator
  // =========================================================================
  initRouterEvents() {
    if (!this.matrixState) {
      this.matrixState = {
        active: true,
        density: "16x16",
        dim: 16,
        crossfadeMs: 5.0,
        masterTrimDb: 0.0,
        selectedDest: 0,
        selectedSource: 0,
        routes: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
        armed: [-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1],
        locked: [false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, false],
        sourceLabels: ["MIC 1   ", "MIC 2   ", "LINE 1  ", "LINE 2  ", "ST-A L  ", "ST-A R  ", "DAW 1   ", "DAW 2   ", "SAT 1   ", "SAT 2   ", "OB TRK 1", "OB TRK 2", "VTR 1   ", "VTR 2   ", "TONE 1K ", "SILENCE "],
        destLabels: ["TX PGM 1", "TX PGM 2", "MON CR L", "MON CR R", "STUDIO L", "STUDIO R", "REC 1   ", "REC 2   ", "IFB PGM ", "IFB DIR ", "TRANS 1 ", "TRANS 2 ", "WEB STR1", "WEB STR2", "AUX 1   ", "AUX 2   "],
        virtualPanels: [
          { panelId: "FIELD-OB-01", ip: "192.168.1.105", active: true, lastPingMs: Date.now() },
          { panelId: "STUDIO-A-XY", ip: "192.168.1.106", active: true, lastPingMs: Date.now() }
        ]
      };
    }
    this.salvoStoreMode = false;

    // Density Selection Buttons
    const densityButtons = [
      document.getElementById("btnDensity8"),
      document.getElementById("btnDensity16"),
      document.getElementById("btnDensity32"),
      document.getElementById("btnDensity64")
    ];
    densityButtons.forEach(btn => {
      if (btn) {
        btn.addEventListener("click", () => {
          const density = btn.dataset.density;
          this.sendMatrixCommand({ action: "density", density: density });
          densityButtons.forEach(b => {
            if (b) {
              const isActive = b.dataset.density === density;
              b.classList.toggle("active", isActive);
              b.style.background = isActive ? "#00ff73" : "#1a202c";
              b.style.color = isActive ? "#000" : "#fff";
              b.style.borderColor = isActive ? "#00ff73" : "#4a5568";
            }
          });
        });
      }
    });

    // Salvo Store Mode Toggle
    if (this.elBtnSalvoStoreMode) {
      this.elBtnSalvoStoreMode.addEventListener("click", () => {
        this.salvoStoreMode = !this.salvoStoreMode;
        this.elBtnSalvoStoreMode.textContent = this.salvoStoreMode ? "MODE: STORE (ARMED)" : "MODE: RECALL";
        this.elBtnSalvoStoreMode.style.background = this.salvoStoreMode ? "#9b2c2c" : "#2d3748";
        this.elBtnSalvoStoreMode.style.borderColor = this.salvoStoreMode ? "#fc8181" : "#4a5568";
      });
    }

    // Destination and Source Steppers
    if (this.elBtnDestPrev) {
      this.elBtnDestPrev.addEventListener("click", () => this.stepRouterDest(-1));
    }
    if (this.elBtnDestNext) {
      this.elBtnDestNext.addEventListener("click", () => this.stepRouterDest(1));
    }
    if (this.elBtnSrcPrev) {
      this.elBtnSrcPrev.addEventListener("click", () => this.stepRouterSrc(-1));
    }
    if (this.elBtnSrcNext) {
      this.elBtnSrcNext.addEventListener("click", () => this.stepRouterSrc(1));
    }

    // Master Take Button
    if (this.elBtnRouterTake) {
      this.elBtnRouterTake.addEventListener("click", () => {
        const dst = this.matrixState.selectedDest || 0;
        const src = (this.matrixState.selectedSource !== undefined) ? this.matrixState.selectedSource : 0;
        this.sendMatrixCommand({ action: "take", dst: dst, src: src });
      });
    }

    // Destination Lock Button
    if (this.elBtnRouterLock) {
      this.elBtnRouterLock.addEventListener("click", () => {
        const dst = this.matrixState.selectedDest || 0;
        const currentLock = (this.matrixState.locked && this.matrixState.locked[dst]) ? true : false;
        this.sendMatrixCommand({ action: "lock", dst: dst, locked: !currentLock });
      });
    }

    // Destination Clear / Disconnect
    if (this.elBtnRouterDisconnect) {
      this.elBtnRouterDisconnect.addEventListener("click", () => {
        const dst = this.matrixState.selectedDest || 0;
        this.sendMatrixCommand({ action: "disconnect", dst: dst });
      });
    }

    // Field Operator Handset Simulator Take
    if (this.elBtnFieldSimTake) {
      this.elBtnFieldSimTake.addEventListener("click", () => {
        const dst = parseInt(this.elFieldSimDestSelect.value, 10);
        const src = parseInt(this.elFieldSimSrcSelect.value, 10);
        this.sendMatrixCommand({ action: "take", dst: dst, src: src });
        if (this.elFieldSimStatusLog) {
          const time = new Date().toLocaleTimeString();
          const dName = this.matrixState.destLabels ? this.matrixState.destLabels[dst] : `DST ${dst + 1}`;
          const sName = this.matrixState.sourceLabels ? this.matrixState.sourceLabels[src] : `SRC ${src + 1}`;
          this.elFieldSimStatusLog.innerHTML = `[${time}] ⚡ PUBLISHED: Field panel routed <strong>${sName.trim()}</strong> ➔ <strong>${dName.trim()}</strong><br>` + this.elFieldSimStatusLog.innerHTML;
        }
      });
    }

    // Register simulated field panel
    if (this.elBtnSimulateFieldPanel) {
      this.elBtnSimulateFieldPanel.addEventListener("click", () => {
        const num = (this.matrixState.virtualPanels ? this.matrixState.virtualPanels.length : 0) + 1;
        const pid = `FIELD-OB-${num < 10 ? "0" + num : num}`;
        const ip = `192.168.1.${100 + num}`;
        this.sendMatrixCommand({ action: "panel_register", panelId: pid, ip: ip });
      });
    }
  }

  stepRouterDest(delta) {
    const dim = this.matrixState.dim || 16;
    let dst = (this.matrixState.selectedDest || 0) + delta;
    if (dst < 0) dst = dim - 1;
    if (dst >= dim) dst = 0;
    this.matrixState.selectedDest = dst;
    this.updateRouterLiveState();
  }

  stepRouterSrc(delta) {
    const dim = this.matrixState.dim || 16;
    let src = ((this.matrixState.selectedSource !== undefined) ? this.matrixState.selectedSource : 0) + delta;
    if (src < 0) src = dim - 1;
    if (src >= dim) src = 0;
    this.matrixState.selectedSource = src;
    this.updateRouterLiveState();
  }

  sendMatrixCommand(cmdObj) {
    // 1. Send via WebSocket if open (Publish to Host Event Broker)
    if (this.ws && this.ws.readyState === WebSocket.OPEN) {
      this.ws.send(JSON.stringify({ matrix_cmd: true, ...cmdObj }));
    }

    // 2. Also send HTTP POST for rock-solid reliability
    fetch("/api/matrix/command", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(cmdObj)
    }).then(res => res.json()).then(data => {
      this.fetchMatrixState();
    }).catch(err => {
      console.warn("Matrix HTTP command error:", err);
    });

    // Optimistic local update
    if (cmdObj.action === "take") {
      if (!this.matrixState.routes) this.matrixState.routes = [];
      this.matrixState.routes[cmdObj.dst] = cmdObj.src;
      if (this.matrixState.armed) this.matrixState.armed[cmdObj.dst] = -1;
      this.updateRouterLiveState();
    } else if (cmdObj.action === "arm") {
      if (!this.matrixState.armed) this.matrixState.armed = [];
      this.matrixState.armed[cmdObj.dst] = cmdObj.src;
      this.updateRouterLiveState();
    } else if (cmdObj.action === "lock") {
      if (!this.matrixState.locked) this.matrixState.locked = [];
      this.matrixState.locked[cmdObj.dst] = cmdObj.locked;
      this.updateRouterLiveState();
    } else if (cmdObj.action === "disconnect") {
      if (this.matrixState.routes) this.matrixState.routes[cmdObj.dst] = -1;
      this.updateRouterLiveState();
    } else if (cmdObj.action === "density") {
      const d = cmdObj.density;
      this.matrixState.density = d;
      this.matrixState.dim = d === "8x8" ? 8 : (d === "32x32" ? 32 : (d === "64x64" ? 64 : 16));
      this.renderMatrixRouterView();
    } else if (cmdObj.action === "panel_register") {
      if (!this.matrixState.virtualPanels) this.matrixState.virtualPanels = [];
      this.matrixState.virtualPanels.push({ panelId: cmdObj.panelId, ip: cmdObj.ip, active: true, lastPingMs: Date.now() });
      this.renderFieldPanelsRegistry();
    }
  }

  async fetchMatrixState() {
    try {
      const res = await fetch("/api/matrix/state");
      if (res.ok) {
        const data = await res.json();
        if (data.active) {
          this.matrixState = Object.assign(this.matrixState || {}, data);
          this.updateRouterLiveState();
        }
      }
    } catch (e) {
      // ignore
    }
  }

  renderMatrixRouterView() {
    if (!this.matrixState) return;

    const dim = this.matrixState.dim || 16;
    const density = this.matrixState.density || "16x16";

    // 1. Render Salvo Buttons
    if (this.elSalvoButtonsContainer) {
      this.elSalvoButtonsContainer.innerHTML = "";
      for (let s = 0; s < 8; s++) {
        const btn = document.createElement("button");
        btn.textContent = `S${s + 1}`;
        btn.title = `Salvo Preset ${s + 1}`;
        btn.style.cssText = "background: #1a202c; border: 1px solid #4a5568; color: #fff; font-family: var(--font-mono); font-size: 11px; font-weight: 700; padding: 4px 8px; border-radius: 4px; cursor: pointer;";
        btn.addEventListener("click", () => {
          if (this.salvoStoreMode) {
            this.sendMatrixCommand({ action: "salvo_store", salvo: s });
            alert(`Stored current routing snapshot to Salvo ${s + 1}`);
            this.salvoStoreMode = false;
            if (this.elBtnSalvoStoreMode) {
              this.elBtnSalvoStoreMode.textContent = "MODE: RECALL";
              this.elBtnSalvoStoreMode.style.background = "#2d3748";
              this.elBtnSalvoStoreMode.style.borderColor = "#4a5568";
            }
          } else {
            this.sendMatrixCommand({ action: "salvo_recall", salvo: s });
          }
        });
        this.elSalvoButtonsContainer.appendChild(btn);
      }
    }

    // 2. Render 2D Crossbar Grid
    if (this.elCrosspointGridWrap) {
      const routes = this.matrixState.routes || [];
      const armed = this.matrixState.armed || [];
      const locked = this.matrixState.locked || [];
      const srcLabels = this.matrixState.sourceLabels || [];
      const dstLabels = this.matrixState.destLabels || [];

      let html = `<table style="border-collapse: collapse; font-family: var(--font-mono); font-size: 11px; width: 100%; min-width: ${dim * 36 + 180}px;">`;

      // Header row: Sources
      html += `<thead><tr style="background: #121721; position: sticky; top: 0; z-index: 2;">`;
      html += `<th style="padding: 8px 12px; text-align: left; border: 1px solid #293548; color: var(--wbs-gold); min-width: 150px; background: #121721; position: sticky; left: 0; z-index: 3;">DEST \\ SRC</th>`;
      for (let s = 0; s < dim; s++) {
        const sName = srcLabels[s] ? srcLabels[s].trim() : `SRC ${s + 1}`;
        html += `<th style="padding: 6px 2px; text-align: center; border: 1px solid #293548; color: #a0aec0; width: 34px; max-width: 38px; writing-mode: vertical-lr; transform: rotate(180deg); height: 75px; font-size: 10px;" title="Source ${s + 1}: ${sName}">${sName}</th>`;
      }
      html += `</tr></thead><tbody>`;

      // Destination rows
      for (let d = 0; d < dim; d++) {
        const dName = dstLabels[d] ? dstLabels[d].trim() : `DST ${d + 1}`;
        const isLocked = locked[d] || false;
        const currentSrc = routes[d] !== undefined ? routes[d] : -1;
        const armedSrc = armed[d] !== undefined ? armed[d] : -1;

        html += `<tr style="border-bottom: 1px solid #1a2230;">`;
        html += `<td style="padding: 6px 10px; border: 1px solid #253042; font-weight: 700; color: #e2e8f0; background: #10141d; position: sticky; left: 0; z-index: 1; display: flex; align-items: center; justify-content: space-between;">
                   <span>${dName}</span>
                   <button class="row-lock-btn" data-dst="${d}" style="background: none; border: none; cursor: pointer; font-size: 12px; padding: 0 4px;" title="Toggle Lock">${isLocked ? "🔒" : "🔓"}</button>
                 </td>`;

        for (let s = 0; s < dim; s++) {
          const isActive = (currentSrc === s);
          const isArmed = (armedSrc === s);

          let cellBg = "#0a0e14";
          let dotColor = "#1a2332";
          let dotBoxShadow = "none";

          if (isActive) {
            cellBg = "#092414";
            dotColor = "#00ff73";
            dotBoxShadow = "0 0 8px #00ff73";
          } else if (isArmed) {
            cellBg = "#261d06";
            dotColor = "#ffb700";
            dotBoxShadow = "0 0 8px #ffb700";
          }

          html += `<td class="cp-cell" data-dst="${d}" data-src="${s}" style="background: ${cellBg}; border: 1px solid #1c2533; text-align: center; vertical-align: middle; cursor: pointer; padding: 2px;" title="${dName} ➔ ${srcLabels[s] || 'SRC ' + (s+1)}">
                     <div style="width: 14px; height: 14px; border-radius: 50%; background: ${dotColor}; box-shadow: ${dotBoxShadow}; margin: auto; transition: all 0.15s ease;"></div>
                   </td>`;
        }
        html += `</tr>`;
      }
      html += `</tbody></table>`;
      this.elCrosspointGridWrap.innerHTML = html;

      // Add click listeners to crosspoint cells
      const cells = this.elCrosspointGridWrap.querySelectorAll(".cp-cell");
      cells.forEach(cell => {
        cell.addEventListener("click", () => {
          const dst = parseInt(cell.dataset.dst, 10);
          const src = parseInt(cell.dataset.src, 10);
          this.matrixState.selectedDest = dst;
          this.matrixState.selectedSource = src;
          // Route immediately or arm based on current mode
          this.sendMatrixCommand({ action: "take", dst: dst, src: src });
        });
      });

      // Add click listeners to lock buttons
      const lockBtns = this.elCrosspointGridWrap.querySelectorAll(".row-lock-btn");
      lockBtns.forEach(btn => {
        btn.addEventListener("click", (e) => {
          e.stopPropagation();
          const dst = parseInt(btn.dataset.dst, 10);
          const cur = locked[dst] || false;
          this.sendMatrixCommand({ action: "lock", dst: dst, locked: !cur });
        });
      });
    }

    // 3. Render Field Panels Registry Table
    this.renderFieldPanelsRegistry();

    // 4. Populate Field Sim Dropdowns
    if (this.elFieldSimDestSelect && this.elFieldSimSrcSelect) {
      this.elFieldSimDestSelect.innerHTML = "";
      this.elFieldSimSrcSelect.innerHTML = "";
      const dstLabels = this.matrixState.destLabels || [];
      const srcLabels = this.matrixState.sourceLabels || [];

      for (let d = 0; d < dim; d++) {
        const opt = document.createElement("option");
        opt.value = d;
        opt.textContent = `DST ${d + 1}: ${dstLabels[d] ? dstLabels[d].trim() : ''}`;
        this.elFieldSimDestSelect.appendChild(opt);
      }
      for (let s = 0; s < dim; s++) {
        const opt = document.createElement("option");
        opt.value = s;
        opt.textContent = `SRC ${s + 1}: ${srcLabels[s] ? srcLabels[s].trim() : ''}`;
        this.elFieldSimSrcSelect.appendChild(opt);
      }
    }

    this.updateRouterLiveState();
  }

  renderFieldPanelsRegistry() {
    if (!this.elFieldPanelsTableBody) return;
    const panels = this.matrixState.virtualPanels || [];
    let html = "";
    if (panels.length === 0) {
      html = `<tr><td colspan="4" style="padding: 12px; text-align: center; color: #718096;">No field virtual panels registered.</td></tr>`;
    } else {
      panels.forEach(p => {
        html += `<tr style="border-bottom: 1px solid #1a2332;">
          <td style="padding: 6px; font-weight: 700; color: #00ffc4;">${p.panelId}</td>
          <td style="padding: 6px; color: #cbd5e0;">${p.ip || '127.0.0.1'}</td>
          <td style="padding: 6px; color: #a0aec0;">${p.lastPingMs ? Math.max(1, Math.round((Date.now() - p.lastPingMs) / 1000)) + 's ago' : 'Live'}</td>
          <td style="padding: 6px;"><span style="color: #00ff73; background: #002b11; border: 1px solid #00ff73; padding: 1px 6px; border-radius: 3px; font-size: 10px;">CONNECTED</span></td>
        </tr>`;
      });
    }
    this.elFieldPanelsTableBody.innerHTML = html;
  }

  updateRouterLiveState() {
    if (!this.matrixState) return;

    const dst = this.matrixState.selectedDest || 0;
    const src = (this.matrixState.selectedSource !== undefined) ? this.matrixState.selectedSource : 0;
    const dstLabels = this.matrixState.destLabels || [];
    const srcLabels = this.matrixState.sourceLabels || [];
    const locked = this.matrixState.locked || [];
    const routes = this.matrixState.routes || [];

    // VFD Readouts
    if (this.elRouterDestIndexDisplay) {
      this.elRouterDestIndexDisplay.textContent = `DST ${dst < 9 ? '0' + (dst + 1) : dst + 1}`;
    }
    if (this.elRouterDestLabelDisplay) {
      this.elRouterDestLabelDisplay.textContent = dstLabels[dst] ? dstLabels[dst].trim() : `DEST ${dst + 1}`;
    }
    if (this.elRouterDestLockedBadge) {
      const isLocked = locked[dst] || false;
      this.elRouterDestLockedBadge.textContent = isLocked ? "🔒 LOCKED" : "UNLOCKED";
      this.elRouterDestLockedBadge.style.color = isLocked ? "#ff4d4d" : "#ffb700";
      this.elRouterDestLockedBadge.style.background = isLocked ? "#380d0d" : "#261f0d";
      this.elRouterDestLockedBadge.style.borderColor = isLocked ? "#801b1b" : "#4d3800";
    }

    if (this.elRouterSrcIndexDisplay) {
      this.elRouterSrcIndexDisplay.textContent = `SRC ${src < 9 ? '0' + (src + 1) : src + 1}`;
    }
    if (this.elRouterSrcLabelDisplay) {
      this.elRouterSrcLabelDisplay.textContent = srcLabels[src] ? srcLabels[src].trim() : `SRC ${src + 1}`;
    }

    if (this.elRouterTakeModeBadge && this.elLblArmState) {
      const isCurrentlyRouted = routes[dst] === src;
      if (isCurrentlyRouted) {
        this.elRouterTakeModeBadge.textContent = "TAKEN / ON AIR";
        this.elRouterTakeModeBadge.style.color = "#00ff73";
        this.elRouterTakeModeBadge.style.background = "#092414";
        this.elRouterTakeModeBadge.style.borderColor = "#004d20";
        this.elLblArmState.textContent = "Taken";
        this.elLblArmState.style.color = "#00ff73";
      } else {
        this.elRouterTakeModeBadge.textContent = "ARMED / STAGED";
        this.elRouterTakeModeBadge.style.color = "#ffb700";
        this.elRouterTakeModeBadge.style.background = "#261d06";
        this.elRouterTakeModeBadge.style.borderColor = "#664900";
        this.elLblArmState.textContent = "Ready";
        this.elLblArmState.style.color = "#ffb700";
      }
    }
  }
}

// Boot on DOM ready
document.addEventListener("DOMContentLoaded", () => {
  window.wbsApp = new WbsTelemetryClient();
});
