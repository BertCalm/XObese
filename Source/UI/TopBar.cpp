#include "TopBar.h"

namespace xobese {

TopBar::TopBar()
{
    // Preset navigation
    addAndMakeVisible(presetLeft);
    addAndMakeVisible(presetRight);
    addAndMakeVisible(presetName);
    presetName.setText("INIT", juce::dontSendNotification);
    presetName.setJustificationType(juce::Justification::centred);
    presetName.setColour(juce::Label::textColourId, Colours::textPrimary);

    presetLeft.onClick = [this] {
        if (onPresetChanged) onPresetChanged(--currentPresetIndex);
    };
    presetRight.onClick = [this] {
        if (onPresetChanged) onPresetChanged(++currentPresetIndex);
    };

    // Scale selector
    addAndMakeVisible(scaleSelector);
    scaleSelector.addItem("CHROMATIC", 1);
    scaleSelector.addItem("MAJOR", 2);
    scaleSelector.addItem("MINOR", 3);
    scaleSelector.addItem("DORIAN", 4);
    scaleSelector.addItem("MIXOLYDIAN", 5);
    scaleSelector.addItem("PENTATONIC", 6);
    scaleSelector.addItem("BLUES", 7);
    scaleSelector.addItem("HARMONIC MIN", 8);
    scaleSelector.addItem("WHOLE TONE", 9);
    scaleSelector.setSelectedId(1, juce::dontSendNotification);
    scaleSelector.onChange = [this] {
        if (onScaleChanged) onScaleChanged(scaleSelector.getSelectedId() - 1);
    };

    // Snap toggle
    addAndMakeVisible(snapButton);
    snapButton.setClickingTogglesState(true);
    snapButton.setToggleState(true, juce::dontSendNotification);
    snapButton.onClick = [this] {
        if (onSnapToggled) onSnapToggled(snapButton.getToggleState());
    };

    // Cursor lock (macOS only, but always present in UI)
    addAndMakeVisible(lockButton);
    lockButton.setClickingTogglesState(true);
}

void TopBar::setPresetName(const juce::String& name)
{
    presetName.setText(name.toUpperCase(), juce::dontSendNotification);
}

void TopBar::setScaleIndex(int index)
{
    scaleSelector.setSelectedId(index + 1, juce::dontSendNotification);
}

void TopBar::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(Colours::background);
    g.fillRect(bounds);

    // Bottom ink line separator
    g.setColour(Colours::inkBlack);
    g.drawLine(bounds.getX(), bounds.getBottom(), bounds.getRight(), bounds.getBottom(),
               Design::inkBorderWidth);
}

void TopBar::resized()
{
    auto area = getLocalBounds().reduced(8, 4);

    // Preset browser (left third)
    auto presetArea = area.removeFromLeft(area.getWidth() / 3);
    presetLeft.setBounds(presetArea.removeFromLeft(36));
    presetRight.setBounds(presetArea.removeFromRight(36));
    presetName.setBounds(presetArea);

    area.removeFromLeft(12); // gap

    // Scale selector
    scaleSelector.setBounds(area.removeFromLeft(140));
    area.removeFromLeft(8);

    // Snap
    snapButton.setBounds(area.removeFromLeft(60));
    area.removeFromLeft(8);

    // Lock
    lockButton.setBounds(area.removeFromLeft(60));
}

} // namespace xobese
