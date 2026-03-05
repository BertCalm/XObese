#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "LookAndFeel_XObese.h"

namespace xobese {

// Scale arrays for magnetic snap
struct ScaleInfo {
    const char* name;
    std::vector<int> intervals; // semitones from root within octave
};

// Surface 1: Note Pad
// Y-axis = MIDI pitch (24-96), X-axis = assignable modulation target.
// Draws fret lines for current scale with magnetic snap.
class NotePad : public juce::Component {
public:
    NotePad(juce::AudioProcessorValueTreeState& apvts);

    void paint(juce::Graphics&) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

    void setScale(int scaleIndex);
    void setSnapEnabled(bool enabled) { snapEnabled = enabled; }
    void setOctaveRange(int low, int high) { loNote = low; hiNote = high; }

    // Current output values
    float getCurrentNote() const { return currentNote; }
    float getCurrentX() const { return currentX; }

private:
    juce::AudioProcessorValueTreeState& apvts;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ParameterAttachment> xAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ParameterAttachment> yAttach;

    // State
    float currentNote = 60.0f;
    float displayNote = 60.0f; // smoothed for visual
    float currentX = 0.5f;
    bool isPressed = false;

    // Scale
    int currentScaleIndex = 0;
    bool snapEnabled = true;
    int loNote = 24;
    int hiNote = 96;

    float snapToScale(float rawNote) const;
    void drawFretLines(juce::Graphics& g) const;
    void updateFromMouse(const juce::MouseEvent& e);

    static const std::vector<ScaleInfo>& getScales();
};

} // namespace xobese
