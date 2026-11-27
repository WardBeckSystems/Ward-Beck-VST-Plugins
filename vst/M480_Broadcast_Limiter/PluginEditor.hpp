#pragma once
#include "PluginProcessor.hpp"

namespace wbs::m480 {

class M480PluginEditor {
public:
    explicit M480PluginEditor(M480PluginProcessor& processor)
        : processor_(processor) {}

    void paint() const noexcept;
    void resized() noexcept;

    int getWidth() const noexcept { return 460; }
    int getHeight() const noexcept { return 300; }

private:
    M480PluginProcessor& processor_;
};

} // namespace wbs::m480
