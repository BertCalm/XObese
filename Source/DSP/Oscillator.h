#pragma once

#include "WavetableBank.h"

namespace xobese {

// Wavetable oscillator with Mojo morph (Sine->Saw->Square->Noise).
// At Mojo=0 (Analog mode), Perlin drift + soft-clip are applied externally by Voice.
class Oscillator {
public:
    void prepare(double sampleRate, const WavetableBank* bank);
    void reset();

    void setFrequency(float hz);
    void setMidiNote(int note) { midiNote = note; }
    void setMorphPosition(float morph); // 0.0=Sine, 0.33=Saw, 0.66=Square, 1.0=Noise
    void setDetuneOffset(float cents);

    float getNextSample();

private:
    const WavetableBank* wavetableBank = nullptr;
    double sr = 44100.0;
    float phase = 0.0f;
    float phaseIncrement = 0.0f;
    float baseFrequency = 440.0f;
    float detuneCents = 0.0f;
    int midiNote = 60;
    float morphPosition = 0.5f;

    // Noise (xorshift32 for morph > 0.66)
    uint32_t noiseState = 12345;
    float nextNoise();

    void recalcPhaseIncrement();
};

} // namespace xobese
