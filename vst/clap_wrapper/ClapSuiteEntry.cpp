#include "ClapModuleRegistry.hpp"

namespace {

uint32_t clap_suite_get_plugin_count(const clap_plugin_factory* /*factory*/) {
    return wbs::clap::getModuleCount();
}

const clap_plugin_descriptor_t* clap_suite_get_plugin_descriptor(
    const clap_plugin_factory* /*factory*/,
    uint32_t index)
{
    return wbs::clap::getDescriptor(index);
}

const clap_plugin_t* clap_suite_create_plugin(
    const clap_plugin_factory* /*factory*/,
    const clap_host_t* host,
    const char* plugin_id)
{
    auto* instance = wbs::clap::createPluginInstanceById(plugin_id, host);
    return instance ? instance->getClapPlugin() : nullptr;
}

static const clap_plugin_factory_t s_suite_factory = {
    clap_suite_get_plugin_count,
    clap_suite_get_plugin_descriptor,
    clap_suite_create_plugin
};

bool clap_suite_entry_init(const char* /*plugin_path*/) {
    return true;
}

void clap_suite_entry_deinit() {
}

const void* clap_suite_entry_get_factory(const char* factory_id) {
    if (factory_id && std::strcmp(factory_id, CLAP_PLUGIN_FACTORY_ID) == 0) {
        return &s_suite_factory;
    }
    return nullptr;
}

} // anonymous namespace

CLAP_EXPORT const clap_plugin_entry_t clap_entry = {
    CLAP_VERSION,
    clap_suite_entry_init,
    clap_suite_entry_deinit,
    clap_suite_entry_get_factory
};
