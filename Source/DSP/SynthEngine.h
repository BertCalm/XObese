#pragma once

#include "VoiceAllocator.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace xobese {

class SynthEngine {
public:
    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    // Called by PluginProcessor before processBlock to push APVTS values
    void updateParameters(float ampA, float ampD, float ampS, float ampR,
                          float masterVolDb);

private:
    VoiceAllocator voiceAllocator;
    double sampleRate = 44100.0;
    float masterGain = 0.5f;
};

} // namespace xobese
