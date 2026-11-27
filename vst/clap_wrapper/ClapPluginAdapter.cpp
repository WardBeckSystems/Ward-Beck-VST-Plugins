#include "ClapPluginAdapter.hpp"
#include "ClapGuiAdapter.hpp"
#include "../core/EmbeddedWebServer.hpp"

namespace wbs::clap {

namespace {

// C-linkage trampoline callbacks for clap_plugin_t
bool clap_init_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->init() : false;
}

void clap_destroy_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    if (inst) {
        inst->destroy();
        delete inst;
    }
}

bool clap_activate_cb(const clap_plugin_t* plugin, double sample_rate, uint32_t min_frames, uint32_t max_frames) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->activate(sample_rate, min_frames, max_frames) : false;
}

void clap_deactivate_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    if (inst) inst->deactivate();
}

bool clap_start_processing_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->start_processing() : true;
}

void clap_stop_processing_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    if (inst) inst->stop_processing();
}

void clap_reset_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    if (inst) inst->reset();
}

clap_process_status clap_process_cb(const clap_plugin_t* plugin, const clap_process_t* proc) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->process(proc) : CLAP_PROCESS_ERROR;
}

const void* clap_get_extension_cb(const clap_plugin_t* plugin, const char* id) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->get_extension(id) : nullptr;
}

void clap_on_main_thread_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    if (inst) inst->on_main_thread();
}

// Trampoline for audio-ports
uint32_t clap_ports_count_cb(const clap_plugin_t* plugin, bool is_input) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->audioPortsCount(is_input) : 0;
}

bool clap_ports_get_cb(const clap_plugin_t* plugin, uint32_t index, bool is_input, clap_audio_port_info_t* info) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->audioPortsGet(index, is_input, info) : false;
}

// Trampoline for params
uint32_t clap_params_count_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->paramsCount() : 0;
}

bool clap_params_get_info_cb(const clap_plugin_t* plugin, uint32_t index, clap_param_info_t* info) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->paramsGetInfo(index, info) : false;
}

bool clap_params_get_value_cb(const clap_plugin_t* plugin, clap_id id, double* out_val) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->paramsGetValue(id, out_val) : false;
}

bool clap_params_val_to_text_cb(const clap_plugin_t* plugin, clap_id id, double val, char* out_buf, uint32_t cap) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->paramsValueToText(id, val, out_buf, cap) : false;
}

bool clap_params_text_to_val_cb(const clap_plugin_t* plugin, clap_id id, const char* text, double* out_val) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->paramsTextToValue(id, text, out_val) : false;
}

void clap_params_flush_cb(const clap_plugin_t* plugin, const clap_input_events_t* in, const clap_output_events_t* out) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    if (inst) inst->paramsFlush(in, out);
}

// Trampoline for latency
uint32_t clap_latency_get_cb(const clap_plugin_t* plugin) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->latencyGet() : 0;
}

// Trampoline for state
bool clap_state_save_cb(const clap_plugin_t* plugin, const clap_ostream_t* stream) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->stateSave(stream) : false;
}

bool clap_state_load_cb(const clap_plugin_t* plugin, const clap_istream_t* stream) {
    auto* inst = static_cast<ClapPluginInstance*>(plugin->plugin_data);
    return inst ? inst->stateLoad(stream) : false;
}

} // anonymous namespace

ClapPluginInstance::ClapPluginInstance(
    const clap_plugin_descriptor_t* desc,
    const clap_host_t* host,
    std::function<std::unique_ptr<wbs::engine::SharedPluginFrame>()> factory,
    std::vector<ParameterInfo> params,
    uint32_t moduleIndex)
    : desc_(desc),
      host_(host),
      factory_(std::move(factory)),
      paramDefs_(std::move(params)),
      moduleIndex_(moduleIndex)
{
    clapPlugin_.desc = desc_;
    clapPlugin_.plugin_data = this;
    clapPlugin_.init = clap_init_cb;
    clapPlugin_.destroy = clap_destroy_cb;
    clapPlugin_.activate = clap_activate_cb;
    clapPlugin_.deactivate = clap_deactivate_cb;
    clapPlugin_.start_processing = clap_start_processing_cb;
    clapPlugin_.stop_processing = clap_stop_processing_cb;
    clapPlugin_.reset = clap_reset_cb;
    clapPlugin_.process = clap_process_cb;
    clapPlugin_.get_extension = clap_get_extension_cb;
    clapPlugin_.on_main_thread = clap_on_main_thread_cb;

    // Audio ports extension
    audioPortsExt_.count = clap_ports_count_cb;
    audioPortsExt_.get = clap_ports_get_cb;

    // Params extension
    paramsExt_.count = clap_params_count_cb;
    paramsExt_.get_info = clap_params_get_info_cb;
    paramsExt_.get_value = clap_params_get_value_cb;
    paramsExt_.value_to_text = clap_params_val_to_text_cb;
    paramsExt_.text_to_value = clap_params_text_to_val_cb;
    paramsExt_.flush = clap_params_flush_cb;

    // Latency extension
    latencyExt_.get = clap_latency_get_cb;

    // State extension
    stateExt_.save = clap_state_save_cb;
    stateExt_.load = clap_state_load_cb;

    // Initialize current param values from defaults
    currentParamValues_.resize(paramDefs_.size());
    for (size_t i = 0; i < paramDefs_.size(); ++i) {
        currentParamValues_[i] = paramDefs_[i].def_val;
    }
}

ClapPluginInstance::~ClapPluginInstance() {
    deactivate();
}

void ClapPluginInstance::initTelemetry() {
    if (telemetrySlot_) return;

    static std::atomic<uint32_t> s_instanceCounter{ 1 };
    instanceId_ = (static_cast<uint32_t>(getpid()) << 16) | (s_instanceCounter.fetch_add(1) & 0xFFFF);

    const char* hostName = (host_ && host_->name) ? host_->name : "REAPER";
    const char* model = processor_ ? processor_->getModuleCode().c_str() : "";

    telemetrySlot_ = wbs::telemetry::PluginTelemetryBroker::getInstance().registerPlugin(
        instanceId_,
        moduleIndex_,
        desc_ ? desc_->name : "WBS Plugin",
        model,
        hostName,
        sampleRate_,
        maxFrames_,
        latencyGet()
    );

    if (telemetrySlot_) {
        telemetrySlot_->paramCount = static_cast<uint32_t>(std::min(paramDefs_.size(), static_cast<size_t>(wbs::telemetry::kMaxParams)));
        for (uint32_t i = 0; i < telemetrySlot_->paramCount; ++i) {
            auto& p = telemetrySlot_->params[i];
            const auto& def = paramDefs_[i];
            p.id = def.id;
            std::strncpy(p.name, def.name.c_str(), sizeof(p.name) - 1);
            p.name[sizeof(p.name) - 1] = '\0';
            std::strncpy(p.module, def.module.c_str(), sizeof(p.module) - 1);
            p.module[sizeof(p.module) - 1] = '\0';
            p.unit[0] = '\0';
            p.minVal = static_cast<float>(def.min_val);
            p.maxVal = static_cast<float>(def.max_val);
            p.defVal = static_cast<float>(def.def_val);
            p.flags = def.flags;
            p.currentValue = static_cast<float>(currentParamValues_[i]);
            p.formattedValue[0] = '\0';

            if (def.valueToString) {
                std::string s = def.valueToString(currentParamValues_[i]);
                std::strncpy(p.formattedValue, s.c_str(), sizeof(p.formattedValue) - 1);
                p.formattedValue[sizeof(p.formattedValue) - 1] = '\0';
            }
        }
    }

    // Automatically host the web console and remote control socket if this instance is session master
    wbs::web::EmbeddedWebServer::getInstance().startIfMaster(8030, 8032);
}

bool ClapPluginInstance::init() {
    if (factory_) {
        processor_ = factory_();
    }
    if (!processor_) {
        return false;
    }

    // Apply default parameter values to processor
    for (size_t i = 0; i < paramDefs_.size(); ++i) {
        if (paramDefs_[i].setter) {
            paramDefs_[i].setter(processor_.get(), currentParamValues_[i]);
        }
    }

    return true;
}

void ClapPluginInstance::destroy() {
    deactivate();
    if (telemetrySlot_) {
        wbs::telemetry::PluginTelemetryBroker::getInstance().unregisterPlugin(telemetrySlot_);
        telemetrySlot_ = nullptr;
    }
    processor_.reset();
}

bool ClapPluginInstance::activate(double sample_rate, uint32_t /*min_frames*/, uint32_t max_frames) {
    sampleRate_ = sample_rate;
    maxFrames_ = max_frames;

    if (!processor_) {
        if (!init()) return false;
    }

    constexpr size_t kChannels = 2;
    processor_->prepareToPlay(sampleRate_, maxFrames_, kChannels);
    isActive_ = true;

    initTelemetry();
    if (telemetrySlot_) {
        telemetrySlot_->sampleRate = sampleRate_;
        telemetrySlot_->blockSize = maxFrames_;
        telemetrySlot_->latencySamples = latencyGet();
    }

    return true;
}

void ClapPluginInstance::deactivate() {
    if (isActive_ && processor_) {
        processor_->releaseResources();
    }
    if (telemetrySlot_) {
        wbs::telemetry::PluginTelemetryBroker::getInstance().unregisterPlugin(telemetrySlot_);
        telemetrySlot_ = nullptr;
    }
    isActive_ = false;
}

bool ClapPluginInstance::start_processing() {
    return true;
}

void ClapPluginInstance::stop_processing() {
}

void ClapPluginInstance::reset() {
    if (isActive_ && processor_) {
        processor_->releaseResources();
        processor_->prepareToPlay(sampleRate_, maxFrames_, 2);
    }
}

void ClapPluginInstance::applyParameter(clap_id id, double value) {
    for (size_t i = 0; i < paramDefs_.size(); ++i) {
        if (paramDefs_[i].id == id) {
            const double clamped = std::clamp(value, paramDefs_[i].min_val, paramDefs_[i].max_val);
            currentParamValues_[i] = clamped;
            if (processor_ && paramDefs_[i].setter) {
                paramDefs_[i].setter(processor_.get(), clamped);
            }
            if (telemetrySlot_ && i < telemetrySlot_->paramCount) {
                telemetrySlot_->params[i].currentValue = static_cast<float>(clamped);
                if (paramDefs_[i].valueToString) {
                    std::string s = paramDefs_[i].valueToString(clamped);
                    std::strncpy(telemetrySlot_->params[i].formattedValue, s.c_str(), sizeof(telemetrySlot_->params[i].formattedValue) - 1);
                    telemetrySlot_->params[i].formattedValue[sizeof(telemetrySlot_->params[i].formattedValue) - 1] = '\0';
                }
                telemetrySlot_->updateSeq++;
            }
            break;
        }
    }
}

void ClapPluginInstance::handleParamEvent(const clap_event_param_value_t* param_event) {
    if (!param_event) return;
    applyParameter(param_event->param_id, param_event->value);
}

clap_process_status ClapPluginInstance::process(const clap_process_t* proc) {
    if (!proc || proc->frames_count == 0) {
        return CLAP_PROCESS_CONTINUE;
    }

    // 0. Process remote parameter commands from Web Server
    if (telemetrySlot_) {
        while (telemetrySlot_->commands.readSeq != telemetrySlot_->commands.writeSeq) {
            uint32_t idx = telemetrySlot_->commands.readSeq % wbs::telemetry::kMaxCmdQueue;
            const auto& cmd = telemetrySlot_->commands.entries[idx];
            applyParameter(cmd.paramId, static_cast<double>(cmd.targetValue));
            telemetrySlot_->commands.readSeq++;
        }
    }

    // 1. Process parameter automation events
    if (proc->in_events) {
        const uint32_t eventCount = proc->in_events->size(proc->in_events);
        for (uint32_t i = 0; i < eventCount; ++i) {
            const clap_event_header_t* hdr = proc->in_events->get(proc->in_events, i);
            if (hdr && hdr->space_id == CLAP_CORE_EVENT_SPACE_ID && hdr->type == CLAP_EVENT_PARAM_VALUE) {
                auto* pval = reinterpret_cast<const clap_event_param_value_t*>(hdr);
                handleParamEvent(pval);
            }
        }
    }

    // 2. Validate audio outputs
    if (proc->audio_outputs_count == 0 || !proc->audio_outputs || !proc->audio_outputs[0].data32) {
        return CLAP_PROCESS_CONTINUE;
    }

    clap_audio_buffer_t& outBuf = proc->audio_outputs[0];
    const uint32_t numChannels = std::min(outBuf.channel_count, static_cast<uint32_t>(wbs::engine::kMaxChannels));
    const uint32_t numFrames = proc->frames_count;

    // 3. Audio routing: copy inputs to outputs if buffer pointers differ
    if (proc->audio_inputs_count > 0 && proc->audio_inputs && proc->audio_inputs[0].data32) {
        const clap_audio_buffer_t& inBuf = proc->audio_inputs[0];
        for (uint32_t ch = 0; ch < numChannels; ++ch) {
            uint32_t inCh = (ch < inBuf.channel_count) ? ch : (inBuf.channel_count > 0 ? inBuf.channel_count - 1 : 0);
            if (inBuf.data32[inCh] && outBuf.data32[ch] && inBuf.data32[inCh] != outBuf.data32[ch]) {
                std::memcpy(outBuf.data32[ch], inBuf.data32[inCh], numFrames * sizeof(float));
            }
        }
    }

    // 4. Execute real-time DSP render through Ward-Beck core engine
    if (processor_) {
        wbs::engine::AudioBlock audioBlock{ outBuf.data32, numChannels, numFrames };
        processor_->processBlock(audioBlock);

        if (telemetrySlot_) {
            float pOutL = 0.0f, pOutR = 0.0f;
            if (numChannels > 0 && outBuf.data32[0]) {
                for (uint32_t i = 0; i < numFrames; ++i) {
                    float a = std::abs(outBuf.data32[0][i]);
                    if (a > pOutL) pOutL = a;
                }
            }
            if (numChannels > 1 && outBuf.data32[1]) {
                for (uint32_t i = 0; i < numFrames; ++i) {
                    float a = std::abs(outBuf.data32[1][i]);
                    if (a > pOutR) pOutR = a;
                }
            }

            float pInL = 0.0f, pInR = 0.0f;
            if (proc->audio_inputs_count > 0 && proc->audio_inputs && proc->audio_inputs[0].data32) {
                const auto& inB = proc->audio_inputs[0];
                if (inB.channel_count > 0 && inB.data32[0]) {
                    for (uint32_t i = 0; i < numFrames; ++i) {
                        float a = std::abs(inB.data32[0][i]);
                        if (a > pInL) pInL = a;
                    }
                }
                if (inB.channel_count > 1 && inB.data32[1]) {
                    for (uint32_t i = 0; i < numFrames; ++i) {
                        float a = std::abs(inB.data32[1][i]);
                        if (a > pInR) pInR = a;
                    }
                }
            }

            float corr = 1.0f;
            if (numChannels >= 2 && outBuf.data32[0] && outBuf.data32[1]) {
                float sumCross = 0.0f, sumL2 = 0.0f, sumR2 = 0.0f;
                for (uint32_t i = 0; i < numFrames; ++i) {
                    float l = outBuf.data32[0][i];
                    float r = outBuf.data32[1][i];
                    sumCross += l * r;
                    sumL2 += l * l;
                    sumR2 += r * r;
                }
                float denom = std::sqrt(sumL2 * sumR2);
                if (denom > 1e-6f) corr = std::clamp(sumCross / denom, -1.0f, 1.0f);
            }

            auto toDb = [](float lin) {
                return (lin > 1e-5f) ? (20.0f * std::log10(lin)) : -60.0f;
            };

            telemetrySlot_->peakInL = pInL;
            telemetrySlot_->peakInR = pInR;
            telemetrySlot_->peakOutL = pOutL;
            telemetrySlot_->peakOutR = pOutR;
            telemetrySlot_->correlation = corr;
            telemetrySlot_->isLocked = (pInL > 1e-5f || pOutL > 1e-5f) ? 1 : 0;
            telemetrySlot_->vuL = std::max(-60.0f, toDb(pOutL));
            telemetrySlot_->vuR = std::max(-60.0f, toDb(pOutR));
            telemetrySlot_->ppmL = telemetrySlot_->vuL + 3.0f;
            telemetrySlot_->ppmR = telemetrySlot_->vuR + 3.0f;
            telemetrySlot_->lastTimestampNs = wbs::telemetry::PluginTelemetryBroker::getCurrentTimeNs();
            telemetrySlot_->updateSeq++;
        }
    }

    return CLAP_PROCESS_CONTINUE;
}

const void* ClapPluginInstance::get_extension(const char* id) {
    if (!id) return nullptr;
    if (std::strcmp(id, CLAP_EXT_AUDIO_PORTS) == 0) return &audioPortsExt_;
    if (std::strcmp(id, CLAP_EXT_PARAMS) == 0) return &paramsExt_;
    if (std::strcmp(id, CLAP_EXT_LATENCY) == 0) return &latencyExt_;
    if (std::strcmp(id, CLAP_EXT_STATE) == 0) return &stateExt_;
    if (std::strcmp(id, CLAP_EXT_GUI) == 0) return guiAdapter_ ? guiAdapter_->getGuiExtension() : nullptr;
    return nullptr;
}

void ClapPluginInstance::setGuiAdapter(std::unique_ptr<ClapGuiAdapter> gui) {
    guiAdapter_ = std::move(gui);
}

ClapGuiAdapter* ClapPluginInstance::getGuiAdapter() const {
    return guiAdapter_.get();
}

void ClapPluginInstance::on_main_thread() {
}

uint32_t ClapPluginInstance::audioPortsCount(bool /*is_input*/) const {
    return 1; // 1 stereo pair for input, 1 stereo pair for output
}

bool ClapPluginInstance::audioPortsGet(uint32_t index, bool is_input, clap_audio_port_info_t* info) const {
    if (index != 0 || !info) return false;
    info->id = 0;
    info->channel_count = 2;
    info->flags = CLAP_AUDIO_PORT_IS_MAIN;
    info->port_type = CLAP_PORT_STEREO;
    info->in_place_pair = 0;
    std::snprintf(info->name, sizeof(info->name), "%s", is_input ? "Stereo In" : "Stereo Out");
    return true;
}

uint32_t ClapPluginInstance::paramsCount() const {
    return static_cast<uint32_t>(paramDefs_.size());
}

bool ClapPluginInstance::paramsGetInfo(uint32_t index, clap_param_info_t* info) const {
    if (index >= paramDefs_.size() || !info) return false;
    const auto& def = paramDefs_[index];
    info->id = def.id;
    info->flags = def.flags;
    info->cookie = nullptr;
    info->min_value = def.min_val;
    info->max_value = def.max_val;
    info->default_value = def.def_val;
    std::snprintf(info->name, sizeof(info->name), "%s", def.name.c_str());
    std::snprintf(info->module, sizeof(info->module), "%s", def.module.c_str());
    return true;
}

bool ClapPluginInstance::paramsGetValue(clap_id param_id, double* out_value) const {
    if (!out_value) return false;
    for (size_t i = 0; i < paramDefs_.size(); ++i) {
        if (paramDefs_[i].id == param_id) {
            if (processor_ && paramDefs_[i].getter) {
                *out_value = paramDefs_[i].getter(processor_.get());
            } else {
                *out_value = currentParamValues_[i];
            }
            return true;
        }
    }
    return false;
}

bool ClapPluginInstance::paramsValueToText(clap_id param_id, double value, char* out_buf, uint32_t cap) const {
    if (!out_buf || cap == 0) return false;
    for (const auto& def : paramDefs_) {
        if (def.id == param_id) {
            if (def.valueToString) {
                std::string s = def.valueToString(value);
                std::snprintf(out_buf, cap, "%s", s.c_str());
            } else {
                std::snprintf(out_buf, cap, "%.2f", value);
            }
            return true;
        }
    }
    return false;
}

bool ClapPluginInstance::paramsTextToValue(clap_id param_id, const char* text, double* out_value) const {
    if (!text || !out_value) return false;
    for (const auto& def : paramDefs_) {
        if (def.id == param_id) {
            if (def.stringToValue) {
                *out_value = def.stringToValue(text);
            } else {
                *out_value = std::strtod(text, nullptr);
            }
            return true;
        }
    }
    return false;
}

void ClapPluginInstance::paramsFlush(const clap_input_events_t* in, const clap_output_events_t* /*out*/) {
    if (!in) return;
    const uint32_t count = in->size(in);
    for (uint32_t i = 0; i < count; ++i) {
        const clap_event_header_t* hdr = in->get(in, i);
        if (hdr && hdr->space_id == CLAP_CORE_EVENT_SPACE_ID && hdr->type == CLAP_EVENT_PARAM_VALUE) {
            auto* pval = reinterpret_cast<const clap_event_param_value_t*>(hdr);
            handleParamEvent(pval);
        }
    }
}

uint32_t ClapPluginInstance::latencyGet() const {
    return processor_ ? static_cast<uint32_t>(processor_->getLatencySamples()) : 0;
}

bool ClapPluginInstance::stateSave(const clap_ostream_t* stream) {
    if (!stream || !stream->write) return false;

    // Header: Magic "WBS1", version 1, param count
    const uint32_t magic = 0x57425331;
    const uint32_t version = 1;
    const uint32_t count = static_cast<uint32_t>(paramDefs_.size());

    int64_t w1 = stream->write(stream, &magic, sizeof(magic));
    int64_t w2 = stream->write(stream, &version, sizeof(version));
    int64_t w3 = stream->write(stream, &count, sizeof(count));
    if (w1 <= 0 || w2 <= 0 || w3 <= 0) return false;

    for (size_t i = 0; i < paramDefs_.size(); ++i) {
        clap_id id = paramDefs_[i].id;
        double val = currentParamValues_[i];
        if (processor_ && paramDefs_[i].getter) {
            val = paramDefs_[i].getter(processor_.get());
        }
        int64_t wid = stream->write(stream, &id, sizeof(id));
        int64_t wval = stream->write(stream, &val, sizeof(val));
        if (wid <= 0 || wval <= 0) return false;
    }

    return true;
}

bool ClapPluginInstance::stateLoad(const clap_istream_t* stream) {
    if (!stream || !stream->read) return false;

    uint32_t magic = 0;
    uint32_t version = 0;
    uint32_t count = 0;

    int64_t r1 = stream->read(stream, &magic, sizeof(magic));
    int64_t r2 = stream->read(stream, &version, sizeof(version));
    int64_t r3 = stream->read(stream, &count, sizeof(count));
    if (r1 <= 0 || r2 <= 0 || r3 <= 0 || magic != 0x57425331) return false;

    for (uint32_t i = 0; i < count; ++i) {
        clap_id id = 0;
        double val = 0.0;
        int64_t rid = stream->read(stream, &id, sizeof(id));
        int64_t rval = stream->read(stream, &val, sizeof(val));
        if (rid <= 0 || rval <= 0) return false;
        applyParameter(id, val);
    }

    return true;
}

} // namespace wbs::clap
