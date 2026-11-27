#pragma once
#include "PluginProcessor.hpp"

namespace wbs::pod22 {

class POD22PluginEditor {
public:
    explicit POD22PluginEditor(POD22PluginProcessor& processor)
        : processor_(processor) {}

    void paint() const noexcept;
    void resized() noexcept;

    // Half-rack 1U aspect ratio
    [[nodiscard]] int getWidth() const noexcept { return 620; }
    [[nodiscard]] int getHeight() const noexcept { return 210; }

private:
    POD22PluginProcessor& processor_;
};

} // namespace wbs::pod22
