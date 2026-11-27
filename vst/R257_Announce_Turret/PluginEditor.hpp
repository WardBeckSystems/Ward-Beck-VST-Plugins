#pragma once
#include "PluginProcessor.hpp"

namespace wbs::r257 {

class R257PluginEditor {
public:
    explicit R257PluginEditor(R257PluginProcessor& processor);
    ~R257PluginEditor() = default;

private:
    R257PluginProcessor& processor_;
};

} // namespace wbs::r257
