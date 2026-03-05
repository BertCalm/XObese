#pragma once

#include "PluginProcessor.h"
#include "UI/LookAndFeel_XObese.h"
#include "UI/TopBar.h"
#include "UI/NotePad.h"
#include "UI/FXPad.h"
#include "UI/VoiceDrawer.h"
#include "UI/ReactionIcon.h"

class XObeseEditor : public juce::AudioProcessorEditor,
                     public juce::Timer {
public:
    explicit XObeseEditor(XObeseProcessor&);
    ~XObeseEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    XObeseProcessor& processor;

    xobese::LookAndFeel_XObese lnf;
    xobese::TopBar topBar;
    xobese::NotePad notePad;
    xobese::FXPad fxPad;
    xobese::VoiceDrawer voiceDrawer;
    xobese::ReactionIcon reactionIcon;

    // Mojo slider (prominent, between pads area)
    juce::Slider mojoSlider;
    juce::Label mojoLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mojoAttach;

    void layoutComponents();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XObeseEditor)
};
