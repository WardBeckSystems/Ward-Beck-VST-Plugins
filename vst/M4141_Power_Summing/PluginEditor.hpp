#pragma once
#include "PluginProcessor.hpp"

namespace wbs::m4141 {

class M4141PluginEditor {
public:
    explicit M4141PluginEditor(M4141PluginProcessor& processor)
        : processor_(processor) {}

    void paint() const noexcept;
    void resized() noexcept;

    int getWidth() const noexcept { return 540; }
    int getHeight() const noexcept { return 380; }

private:
    M4141PluginProcessor& processor_;
};

} // namespace wbs::m4141
