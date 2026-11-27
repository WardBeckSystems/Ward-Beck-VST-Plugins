#pragma once
#include "PluginProcessor.hpp"

namespace wbs::xtm51 {

class XTM51PluginEditor {
public:
    explicit XTM51PluginEditor(XTM51PluginProcessor& processor);
    ~XTM51PluginEditor() = default;

private:
    XTM51PluginProcessor& processor_;
};

} // namespace wbs::xtm51
