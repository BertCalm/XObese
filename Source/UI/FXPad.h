#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "LookAndFeel_XObese.h"

namespace xobese {

// Surface 2: FX Pad
// Both axes are assignable modulation targets via dropdowns.
// Visual: neon crosshair with ripple effect on touch.
class FXPad : public juce::Component {
public:
    FXPad(juce::AudioProcessorValueTreeState& apvts);

    void paint(juce::Graphics&) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

    float getCurrentX() const { return currentX; }
    float getCurrentY() const { return currentY; }

private:
    juce::AudioProcessorValueTreeState& apvts;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ParameterAttachment> xAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ParameterAttachment> yAttach;

    float currentX = 0.5f;
    float currentY = 0.5f;
    bool isPressed = false;

    void updateFromMouse(const juce::MouseEvent& e);
};

} // namespace xobese
