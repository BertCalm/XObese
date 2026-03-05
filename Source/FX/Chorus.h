#pragma once

namespace xobese {

// Stereo chorus with dual LFO-modulated delay lines.
// Left and right LFOs are 90° out of phase for width.
class Chorus {
public:
    void prepare(double sampleRate);
    void reset();

    void setRate(float hz);     // 0.1-5 Hz
    void setDepth(float d);     // 0-1 (maps to 0-5ms modulation)
    void setMix(float m);       // 0-1

    void processStereo(float* left, float* right, int numSamples);

private:
    double sr = 44100.0;
    float rate = 0.8f;
    float depth = 0.0f;
    float mix = 0.0f;

    // LFO
    float lfoPhase = 0.0f;
    float lfoIncrement = 0.0f;

    // Delay buffer (circular)
    static constexpr int kMaxDelaySamples = 4096;
    float bufferL[kMaxDelaySamples] = {};
    float bufferR[kMaxDelaySamples] = {};
    int writePos = 0;

    float readInterpolated(const float* buf, float delaySamples) const;
};

} // namespace xobese
