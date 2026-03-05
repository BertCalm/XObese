#pragma once

#include "VoiceAllocator.h"
#include "WavetableBank.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace xobese {

class SynthEngine {
public:
    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    // Push all parameter values from APVTS (called once per block)
    void updateParameters(float ampA, float ampD, float ampS, float ampR,
                          float masterVolDb, float mojo, float subLevelDb,
                          int subOct, float grpMix);

private:
    WavetableBank wavetableBank; // Owned — generated once at prepare()
    VoiceAllocator voiceAllocator;
    double sampleRate = 44100.0;
    float masterGain = 0.5f;
};

} // namespace xobese
