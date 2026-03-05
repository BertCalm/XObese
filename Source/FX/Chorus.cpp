#include "Chorus.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace xobese {

static constexpr float kPi = (float)M_PI;
static constexpr float kTwoPi = 2.0f * kPi;

void Chorus::prepare(double sampleRate)
{
    sr = sampleRate;
    reset();
}

void Chorus::reset()
{
    std::memset(bufferL, 0, sizeof(bufferL));
    std::memset(bufferR, 0, sizeof(bufferR));
    writePos = 0;
    lfoPhase = 0.0f;
}

void Chorus::setRate(float hz)
{
    rate = std::clamp(hz, 0.1f, 5.0f);
    lfoIncrement = rate / (float)sr;
}

void Chorus::setDepth(float d)
{
    depth = std::clamp(d, 0.0f, 1.0f);
}

void Chorus::setMix(float m)
{
    mix = std::clamp(m, 0.0f, 1.0f);
}

float Chorus::readInterpolated(const float* buf, float delaySamples) const
{
    float readPosF = (float)writePos - delaySamples;
    if (readPosF < 0.0f)
        readPosF += (float)kMaxDelaySamples;

    int idx0 = (int)readPosF;
    int idx1 = (idx0 + 1) % kMaxDelaySamples;
    float frac = readPosF - (float)idx0;

    return buf[idx0] + frac * (buf[idx1] - buf[idx0]);
}

void Chorus::processStereo(float* left, float* right, int numSamples)
{
    if (depth <= 0.001f || mix <= 0.001f)
        return;

    // Base delay: 7ms center, ±5ms modulation at full depth
    float baseSamples = 0.007f * (float)sr;
    float modRange = depth * 0.005f * (float)sr; // 5ms max

    for (int i = 0; i < numSamples; ++i) {
        // Write to delay buffer
        bufferL[writePos] = left[i];
        bufferR[writePos] = right[i];

        // LFO: left = sin, right = cos (90° offset)
        float lfoL = std::sin(lfoPhase * kTwoPi);
        float lfoR = std::cos(lfoPhase * kTwoPi);

        float delayL = baseSamples + lfoL * modRange;
        float delayR = baseSamples + lfoR * modRange;

        // Clamp to valid range
        delayL = std::clamp(delayL, 1.0f, (float)(kMaxDelaySamples - 1));
        delayR = std::clamp(delayR, 1.0f, (float)(kMaxDelaySamples - 1));

        float wetL = readInterpolated(bufferL, delayL);
        float wetR = readInterpolated(bufferR, delayR);

        left[i]  += mix * (wetL - left[i]);
        right[i] += mix * (wetR - right[i]);

        writePos = (writePos + 1) % kMaxDelaySamples;
        lfoPhase += lfoIncrement;
        if (lfoPhase >= 1.0f)
            lfoPhase -= 1.0f;
    }
}

} // namespace xobese
