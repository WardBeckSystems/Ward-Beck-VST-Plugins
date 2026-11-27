#pragma once
#include "PluginProcessor.hpp"

namespace wbs::xtm32 {

class XTM32PluginEditor {
public:
    explicit XTM32PluginEditor(XTM32PluginProcessor& processor);
    ~XTM32PluginEditor() = default;

private:
    XTM32PluginProcessor& processor_;
};

} // namespace wbs::xtm32
