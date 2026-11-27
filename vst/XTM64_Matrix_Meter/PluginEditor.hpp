#pragma once
#include "PluginProcessor.hpp"

namespace wbs::xtm64 {

class XTM64PluginEditor {
public:
    explicit XTM64PluginEditor(XTM64PluginProcessor& processor);
    ~XTM64PluginEditor() = default;

private:
    XTM64PluginProcessor& processor_;
};

} // namespace wbs::xtm64
