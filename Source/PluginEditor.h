#pragma once

#include "PluginProcessor.h"

class XObeseEditor : public juce::AudioProcessorEditor {
public:
    explicit XObeseEditor(XObeseProcessor&);
    ~XObeseEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    XObeseProcessor& processor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XObeseEditor)
};
