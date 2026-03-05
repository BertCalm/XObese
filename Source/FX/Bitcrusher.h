#pragma once

namespace xobese {

// Bitcrusher: sample rate reduction + bit depth reduction.
// Processes stereo in-place.
class Bitcrusher {
public:
    void prepare(double sampleRate);
    void reset();

    void setBitDepth(float bits);      // 2-16
    void setSampleRateReduction(float targetRate); // Hz

    void processStereo(float* left, float* right, int numSamples);

private:
    double hostRate = 44100.0;
    float bitDepth = 16.0f;
    float crushRate = 44100.0f;

    // Sample-and-hold state
    float holdL = 0.0f, holdR = 0.0f;
    float phaseAccum = 0.0f;
    float phaseIncrement = 1.0f;
};

} // namespace xobese
