#pragma once

#include "Oscillator.h"
#include "Envelope.h"

namespace xobese {

// Phase 1: Single sine oscillator + amp envelope.
// Phase 2 will expand to 13 oscillators + filters.
class Voice {
public:
    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void noteOn(int midiNote, float velocity);
    void noteOff();
    bool isActive() const { return !ampEnvelope.isIdle(); }
    int getNote() const { return currentNote; }
    int getAge() const { return age; }
    void incrementAge() { ++age; }

    void renderBlock(float* leftOut, float* rightOut, int numSamples);

private:
    Oscillator osc;
    Envelope ampEnvelope;

    int currentNote = -1;
    int age = 0;
    float velocity = 0.0f;

    // Parameters (set from APVTS before each block)
public:
    float ampAttackMs = 5.0f;
    float ampDecayMs = 200.0f;
    float ampSustain = 0.8f;
    float ampReleaseMs = 150.0f;
};

} // namespace xobese
