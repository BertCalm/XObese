#pragma once

#include "Saturation.h"
#include "Bitcrusher.h"
#include "Chorus.h"
#include "PingPongDelay.h"
#include "DattorroReverb.h"
#include "Limiter.h"

namespace xobese {

// Signal flow: Saturation → Bitcrusher → Chorus → Delay → Reverb → Limiter
// All parameters are set from SynthEngine before each block.
struct FXParams {
    // Saturation (driven by p_drive, already in filter too — this is post-filter stage)
    float drive = 0.3f;

    // Bitcrusher
    float crushBits = 16.0f;
    float crushRate = 44100.0f;

    // Chorus
    float chorusRate = 0.8f;
    float chorusDepth = 0.0f;

    // Delay
    float delayTime = 250.0f;
    float delayFeedback = 0.3f;
    float delayMix = 0.0f;

    // Reverb
    float reverbSize = 0.5f;
    float reverbMix = 0.0f;
};

class FXChain {
public:
    void prepare(double sampleRate);
    void reset();

    void updateParameters(const FXParams& params);
    void processStereo(float* left, float* right, int numSamples);

private:
    Saturation saturation;
    Bitcrusher bitcrusher;
    Chorus chorus;
    PingPongDelay delay;
    DattorroReverb reverb;
    Limiter limiter;
};

} // namespace xobese
