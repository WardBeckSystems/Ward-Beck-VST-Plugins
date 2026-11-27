#pragma once

#include "ClapPluginAdapter.hpp"
#include <string>

namespace wbs::clap {

uint32_t getModuleCount();
const clap_plugin_descriptor_t* getDescriptor(uint32_t index);
const clap_plugin_descriptor_t* getDescriptorById(const char* id);
int findModuleIndexById(const char* id);

ClapPluginInstance* createPluginInstance(uint32_t index, const clap_host_t* host);
ClapPluginInstance* createPluginInstanceById(const char* id, const clap_host_t* host);

} // namespace wbs::clap
