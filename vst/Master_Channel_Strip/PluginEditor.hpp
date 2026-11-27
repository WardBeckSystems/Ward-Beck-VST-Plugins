#pragma once
#include "PluginProcessor.hpp"

namespace wbs::master_strip {

class MasterChannelStripEditor {
public:
    explicit MasterChannelStripEditor(MasterChannelStripProcessor& processor)
        : processor_(processor) {}

    void paint() const noexcept;
    void resized() noexcept;

    int getWidth() const noexcept { return 420; }
    int getHeight() const noexcept { return 820; }

private:
    MasterChannelStripProcessor& processor_;
};

} // namespace wbs::master_strip
