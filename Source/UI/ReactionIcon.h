#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "LookAndFeel_XObese.h"

namespace xobese {

// Animated reaction icon placed between the two pads.
// State 0 (Idle): Smiling face, yellow.
// State 1 (Drive > 0.5): Eyes become X's, color shifts to pink, 10% scale-up.
class ReactionIcon : public juce::Component,
                     public juce::Timer {
public:
    ReactionIcon();

    void paint(juce::Graphics&) override;
    void timerCallback() override;

    void setDriveLevel(float d); // 0-1, triggers state change at 0.5

private:
    float driveLevel = 0.0f;
    float displayScale = 1.0f;  // animated scale
    float targetScale = 1.0f;
    bool driveActive = false;
};

} // namespace xobese
