#include "PluginEditor.h"

XObeseEditor::XObeseEditor(XObeseProcessor& p)
    : AudioProcessorEditor(p), processor(p)
{
    setSize(900, 600);
}

void XObeseEditor::paint(juce::Graphics& g)
{
    // Pop-Art background: flat dark grey
    g.fillAll(juce::Colour(0xFF1C1C1E));

    // Title
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(32.0f));
    g.drawText("XOBESE", getLocalBounds().removeFromTop(60),
               juce::Justification::centred, false);

    // Phase 1 placeholder
    g.setFont(juce::FontOptions(14.0f));
    g.setColour(juce::Colours::grey);
    g.drawText("PHASE 1 - SINE OSCILLATOR + ADSR",
               getLocalBounds(), juce::Justification::centred, false);
}

void XObeseEditor::resized()
{
    // Layout will be implemented in Phase 5
}
