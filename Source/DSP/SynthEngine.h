#pragma once

#include "VoiceAllocator.h"
#include "WavetableBank.h"
#include "FX/FXChain.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace xobese {

struct SynthParams {
    // Amp envelope
    float ampA = 5.0f, ampD = 200.0f, ampS = 0.8f, ampR = 150.0f;
    // Oscillator
    float mojo = 0.5f, subLevelDb = 0.0f, grpMix = 1.0f;
    int subOct = -1;
    // Filter
    float filtCut = 2000.0f, filtRes = 0.2f, filtKtrk = 0.5f;
    float filtEnvAmt = 0.5f, filtEnvA = 1.0f, filtEnvD = 300.0f;
    // Drive & output
    float drive = 0.3f, masterVolDb = -6.0f;
    // FX
    FXParams fx;
};

class SynthEngine {
public:
    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    void updateParameters(const SynthParams& params);

private:
    WavetableBank wavetableBank;
    VoiceAllocator voiceAllocator;
    FXChain fxChain;
    double sampleRate = 44100.0;
    float masterGain = 0.5f;

    // Aftertouch state (smoothed)
    float currentAftertouch = 0.0f;
    float aftertouchTarget = 0.0f;
    float aftertouchSlewRate = 0.0f;
};

} // namespace xobese
