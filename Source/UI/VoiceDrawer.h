#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "LookAndFeel_XObese.h"

namespace xobese {

// Collapsible bottom drawer with per-group voice controls.
// 4 columns: G1, G2, G3, G4.
// Each column has: Cutoff, Resonance, Volume sliders.
// Drawer handle at top (5% of plugin height), expands to 40%.
class VoiceDrawer : public juce::Component {
public:
    VoiceDrawer(juce::AudioProcessorValueTreeState& apvts);

    void paint(juce::Graphics&) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent&) override;

    bool isExpanded() const { return expanded; }
    void setExpanded(bool e);

    std::function<void(bool)> onExpandedChanged;

private:
    juce::AudioProcessorValueTreeState& apvts;
    bool expanded = false;

    // Per-group controls (simplified: use main filter params for now,
    // individual group controls are a v1.1 feature)
    juce::Slider cutoffSlider, resonanceSlider, driveSlider;
    juce::Label cutoffLabel, resonanceLabel, driveLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttach, resAttach, driveAttach;

    // Amp envelope sliders (always useful to have in drawer)
    juce::Slider ampASlider, ampDSlider, ampSSlider, ampRSlider;
    juce::Label ampALabel, ampDLabel, ampSLabel, ampRLabel;
    std::unique_ptr<SliderAttachment> ampAAttach, ampDAttach, ampSAttach, ampRAttach;

    void setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& text);
};

} // namespace xobese
