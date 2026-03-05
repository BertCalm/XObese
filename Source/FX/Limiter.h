#pragma once

namespace xobese {

// Brickwall lookahead limiter.
// 1ms lookahead, fast attack, adaptive release.
// Always the last stage in the FX chain.
class Limiter {
public:
    void prepare(double sampleRate);
    void reset();

    void setCeiling(float dB);  // output ceiling in dB (typically -0.3)

    void processStereo(float* left, float* right, int numSamples);

private:
    double sr = 44100.0;
    float ceiling = 0.933f; // ~-0.6 dB
    float gain = 1.0f;

    // Lookahead delay buffer
    static constexpr int kMaxLookahead = 256;
    float delayL[kMaxLookahead] = {};
    float delayR[kMaxLookahead] = {};
    int delayPos = 0;
    int lookaheadSamples = 0;

    // Envelope follower
    float envelope = 0.0f;
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;
};

} // namespace xobese
