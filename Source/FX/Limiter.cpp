#include "Limiter.h"
#include <cmath>
#include <algorithm>

namespace xobese {

void Limiter::prepare(double sampleRate)
{
    sr = sampleRate;

    // 1ms lookahead
    lookaheadSamples = std::min((int)(sr * 0.001), kMaxLookahead - 1);

    // Attack: 0.1ms, Release: 50ms
    attackCoeff = 1.0f - std::exp(-1.0f / (float)(sr * 0.0001));
    releaseCoeff = 1.0f - std::exp(-1.0f / (float)(sr * 0.05));

    reset();
}

void Limiter::reset()
{
    std::fill(std::begin(delayL), std::end(delayL), 0.0f);
    std::fill(std::begin(delayR), std::end(delayR), 0.0f);
    delayPos = 0;
    envelope = 0.0f;
    gain = 1.0f;
}

void Limiter::setCeiling(float dB)
{
    ceiling = std::pow(10.0f, dB / 20.0f);
}

void Limiter::processStereo(float* left, float* right, int numSamples)
{
    for (int i = 0; i < numSamples; ++i) {
        // Peak detect on input
        float peak = std::max(std::abs(left[i]), std::abs(right[i]));

        // Envelope follower (fast attack, slow release)
        if (peak > envelope)
            envelope += attackCoeff * (peak - envelope);
        else
            envelope += releaseCoeff * (peak - envelope);

        // Compute gain reduction
        float targetGain = (envelope > ceiling)
            ? ceiling / envelope
            : 1.0f;

        // Smooth gain changes
        if (targetGain < gain)
            gain += attackCoeff * (targetGain - gain);
        else
            gain += releaseCoeff * (targetGain - gain);

        // Write current input to lookahead buffer
        delayL[delayPos] = left[i];
        delayR[delayPos] = right[i];

        // Read from lookahead position
        int readPos = delayPos - lookaheadSamples;
        if (readPos < 0) readPos += kMaxLookahead;

        left[i]  = delayL[readPos] * gain;
        right[i] = delayR[readPos] * gain;

        delayPos = (delayPos + 1) % kMaxLookahead;
    }
}

} // namespace xobese
