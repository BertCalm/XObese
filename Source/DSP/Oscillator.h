#pragma once

namespace xobese {

// Phase 1: Basic sine oscillator. Phase 2 will add wavetable morph.
class Oscillator {
public:
    void prepare(double sampleRate);
    void reset();
    void setFrequency(float hz);
    float getNextSample();

private:
    double sr = 44100.0;
    float phase = 0.0f;
    float phaseIncrement = 0.0f;
};

} // namespace xobese
