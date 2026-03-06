#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "LookAndFeel_XObese.h"

namespace xobese {

// Top bar: Preset browser, Scale selector, Snap toggle, Cursor Lock toggle.
// 10% of total height.
class TopBar : public juce::Component {
public:
    TopBar();

    void paint(juce::Graphics&) override;
    void resized() override;

    // Callbacks
    std::function<void(int)> onScaleChanged;
    std::function<void(bool)> onSnapToggled;
    std::function<void()> onPresetNext;
    std::function<void()> onPresetPrev;

    void setPresetName(const juce::String& name);
    void setScaleIndex(int index);

private:
    juce::TextButton presetLeft {"<"};
    juce::TextButton presetRight {">"};
    juce::Label presetName;

    juce::ComboBox scaleSelector;
    juce::TextButton snapButton {"SNAP"};
    juce::TextButton lockButton {"LOCK"};

    int currentPresetIndex = 0;
};

} // namespace xobese
