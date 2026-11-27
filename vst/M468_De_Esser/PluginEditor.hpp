#pragma once
#include "PluginProcessor.hpp"

namespace wbs::m468 {

class M468PluginEditor {
public:
    explicit M468PluginEditor(M468PluginProcessor& processor);
    ~M468PluginEditor() = default;

private:
    M468PluginProcessor& processor_;
};

} // namespace wbs::m468
