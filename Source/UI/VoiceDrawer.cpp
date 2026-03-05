#include "VoiceDrawer.h"

namespace xobese {

VoiceDrawer::VoiceDrawer(juce::AudioProcessorValueTreeState& state)
    : apvts(state)
{
    setupSlider(cutoffSlider, cutoffLabel, "CUTOFF");
    setupSlider(resonanceSlider, resonanceLabel, "RESONANCE");
    setupSlider(driveSlider, driveLabel, "DRIVE");
    setupSlider(ampASlider, ampALabel, "ATTACK");
    setupSlider(ampDSlider, ampDLabel, "DECAY");
    setupSlider(ampSSlider, ampSLabel, "SUSTAIN");
    setupSlider(ampRSlider, ampRLabel, "RELEASE");

    cutoffAttach = std::make_unique<SliderAttachment>(apvts, "p_filt_cut", cutoffSlider);
    resAttach = std::make_unique<SliderAttachment>(apvts, "p_filt_res", resonanceSlider);
    driveAttach = std::make_unique<SliderAttachment>(apvts, "p_drive", driveSlider);
    ampAAttach = std::make_unique<SliderAttachment>(apvts, "p_amp_a", ampASlider);
    ampDAttach = std::make_unique<SliderAttachment>(apvts, "p_amp_d", ampDSlider);
    ampSAttach = std::make_unique<SliderAttachment>(apvts, "p_amp_s", ampSSlider);
    ampRAttach = std::make_unique<SliderAttachment>(apvts, "p_amp_r", ampRSlider);
}

void VoiceDrawer::setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    addAndMakeVisible(slider);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16);

    addAndMakeVisible(label);
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
}

void VoiceDrawer::setExpanded(bool e)
{
    expanded = e;
    if (onExpandedChanged) onExpandedChanged(expanded);
}

void VoiceDrawer::mouseDown(const juce::MouseEvent& e)
{
    // Click on the handle area toggles drawer
    if (e.position.y < 30.0f)
        setExpanded(!expanded);
}

void VoiceDrawer::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Drawer background
    g.setColour(Colours::drawerBg);
    g.fillRoundedRectangle(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(),
                           Design::cornerRadius);

    // Handle bar
    auto handleArea = bounds.removeFromTop(28.0f);
    g.setColour(Colours::inkBlack);
    g.drawLine(handleArea.getX(), handleArea.getBottom(),
               handleArea.getRight(), handleArea.getBottom(), 2.0f);

    // Handle grip (small rounded rect in center)
    auto grip = juce::Rectangle<float>(0.0f, 0.0f, 40.0f, 4.0f)
                    .withCentre(handleArea.getCentre());
    g.setColour(Colours::textSecondary);
    g.fillRoundedRectangle(grip, 2.0f);

    // Label
    g.setColour(Colours::textDim);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText(expanded ? "VOICE CONTROLS" : "VOICE",
               handleArea.reduced(8.0f, 0.0f), juce::Justification::centredLeft, false);

    // Outer border
    g.setColour(Colours::inkBlack);
    g.drawRoundedRectangle(getLocalBounds().toFloat(), Design::cornerRadius, Design::inkBorderWidth);
}

void VoiceDrawer::resized()
{
    if (!expanded) {
        // Hide all controls when collapsed
        cutoffSlider.setVisible(false);
        resonanceSlider.setVisible(false);
        driveSlider.setVisible(false);
        ampASlider.setVisible(false);
        ampDSlider.setVisible(false);
        ampSSlider.setVisible(false);
        ampRSlider.setVisible(false);
        return;
    }

    auto area = getLocalBounds().reduced(8);
    area.removeFromTop(32); // skip handle

    // Two rows: Filter controls, then Amp envelope
    auto filterRow = area.removeFromTop(area.getHeight() / 2);
    auto ampRow = area;

    int knobW = filterRow.getWidth() / 3;
    int knobH = filterRow.getHeight();

    auto layoutKnob = [&](juce::Slider& s, juce::Label& l, juce::Rectangle<int> r) {
        s.setVisible(true);
        auto labelArea = r.removeFromTop(16);
        l.setBounds(labelArea);
        s.setBounds(r.reduced(4));
    };

    layoutKnob(cutoffSlider, cutoffLabel, filterRow.removeFromLeft(knobW));
    layoutKnob(resonanceSlider, resonanceLabel, filterRow.removeFromLeft(knobW));
    layoutKnob(driveSlider, driveLabel, filterRow);

    int ampKnobW = ampRow.getWidth() / 4;
    layoutKnob(ampASlider, ampALabel, ampRow.removeFromLeft(ampKnobW));
    layoutKnob(ampDSlider, ampDLabel, ampRow.removeFromLeft(ampKnobW));
    layoutKnob(ampSSlider, ampSLabel, ampRow.removeFromLeft(ampKnobW));
    layoutKnob(ampRSlider, ampRLabel, ampRow);
}

} // namespace xobese
