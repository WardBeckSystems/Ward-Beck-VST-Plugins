#pragma once
#include "PluginProcessor.hpp"

namespace wbs::r6400 {

class R6400PluginEditor {
public:
    explicit R6400PluginEditor(R6400PluginProcessor& processor)
        : processor_(processor) {}

    void paint() const noexcept;
    void resized() noexcept;

    [[nodiscard]] int getWidth() const noexcept { return 960; }
    [[nodiscard]] int getHeight() const noexcept { return 420; }

private:
    R6400PluginProcessor& processor_;
};

} // namespace wbs::r6400