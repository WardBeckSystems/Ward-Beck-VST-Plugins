#pragma once

#include <clap/clap.h>
#include "../core/SharedPluginFrame.hpp"
#include "../core/PluginTelemetryShm.hpp"

#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <algorithm>

namespace wbs::clap {

class ClapGuiAdapter;

struct ParameterInfo {
    clap_id id;
    std::string name;
    std::string module;
    double min_val;
    double max_val;
    double def_val;
    uint32_t flags; // CLAP_PARAM_IS_AUTOMATABLE, CLAP_PARAM_IS_STEPPED, CLAP_PARAM_IS_BYPASS, etc.
    std::function<void(wbs::engine::SharedPluginFrame*, double)> setter;
    std::function<double(wbs::engine::SharedPluginFrame*)> getter;
    std::function<std::string(double)> valueToString;
    std::function<double(const std::string&)> stringToValue;
};

class ClapPluginInstance {
public:
    ClapPluginInstance(const clap_plugin_descriptor_t* desc,
                       const clap_host_t* host,
                       std::function<std::unique_ptr<wbs::engine::SharedPluginFrame>()> factory,
                       std::vector<ParameterInfo> params,
                       uint32_t moduleIndex = 0);
    ~ClapPluginInstance();

    const clap_plugin_t* getClapPlugin() const { return &clapPlugin_; }
    uint32_t getModuleIndex() const { return moduleIndex_; }
    uint32_t getInstanceId() const { return instanceId_; }
    wbs::telemetry::ShmPluginSlot* getTelemetrySlot() const { return telemetrySlot_; }

    // CLAP callbacks
    bool init();
    void destroy();
    bool activate(double sample_rate, uint32_t min_frames, uint32_t max_frames);
    void deactivate();
    bool start_processing();
    void stop_processing();
    void reset();
    clap_process_status process(const clap_process_t* proc);
    const void* get_extension(const char* id);
    void on_main_thread();

    // Extensions
    uint32_t audioPortsCount(bool is_input) const;
    bool audioPortsGet(uint32_t index, bool is_input, clap_audio_port_info_t* info) const;

    uint32_t paramsCount() const;
    bool paramsGetInfo(uint32_t index, clap_param_info_t* info) const;
    bool paramsGetValue(clap_id param_id, double* out_value) const;
    bool paramsValueToText(clap_id param_id, double value, char* out_buf, uint32_t cap) const;
    bool paramsTextToValue(clap_id param_id, const char* text, double* out_value) const;
    void paramsFlush(const clap_input_events_t* in, const clap_output_events_t* out);

    uint32_t latencyGet() const;

    bool stateSave(const clap_ostream_t* stream);
    bool stateLoad(const clap_istream_t* stream);

    void setGuiAdapter(std::unique_ptr<ClapGuiAdapter> gui);
    ClapGuiAdapter* getGuiAdapter() const;
    void applyParameterPublic(clap_id id, double value) { applyParameter(id, value); }
    [[nodiscard]] wbs::engine::SharedPluginFrame* getProcessor() const noexcept { return processor_.get(); }

private:
    void handleParamEvent(const clap_event_param_value_t* param_event);
    void applyParameter(clap_id id, double value);

    const clap_plugin_descriptor_t* desc_;
    const clap_host_t* host_;
    std::function<std::unique_ptr<wbs::engine::SharedPluginFrame>()> factory_;
    std::unique_ptr<wbs::engine::SharedPluginFrame> processor_;
    std::vector<ParameterInfo> paramDefs_;
    std::vector<double> currentParamValues_;

    clap_plugin_t clapPlugin_{};
    clap_plugin_audio_ports_t audioPortsExt_{};
    clap_plugin_params_t paramsExt_{};
    clap_plugin_latency_t latencyExt_{};
    clap_plugin_state_t stateExt_{};

    std::unique_ptr<ClapGuiAdapter> guiAdapter_;
    double sampleRate_{ 48000.0 };
    uint32_t maxFrames_{ 512 };
    bool isActive_{ false };

    // Shared Memory Telemetry & Web Remote Control
    uint32_t moduleIndex_{ 0 };
    uint32_t instanceId_{ 0 };
    wbs::telemetry::ShmPluginSlot* telemetrySlot_{ nullptr };
    void initTelemetry();
};

} // namespace wbs::clap
