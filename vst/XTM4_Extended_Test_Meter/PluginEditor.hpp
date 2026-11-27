#pragma once
#include "PluginProcessor.hpp"

namespace wbs::xtm4 {

class XTM4PluginEditor {
public:
    explicit XTM4PluginEditor(XTM4PluginProcessor& processor);
    ~XTM4PluginEditor() = default;

private:
    XTM4PluginProcessor& processor_;
};

} // namespace wbs::xtm4
