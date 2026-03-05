#include "Bitcrusher.h"
#include <cmath>
#include <algorithm>

namespace xobese {

void Bitcrusher::prepare(double sampleRate)
{
    hostRate = sampleRate;
    reset();
}

void Bitcrusher::reset()
{
    holdL = holdR = 0.0f;
    phaseAccum = 0.0f;
}

void Bitcrusher::setBitDepth(float bits)
{
    bitDepth = std::clamp(bits, 2.0f, 16.0f);
}

void Bitcrusher::setSampleRateReduction(float targetRate)
{
    crushRate = std::clamp(targetRate, 500.0f, (float)hostRate);
    phaseIncrement = crushRate / (float)hostRate;
}

void Bitcrusher::processStereo(float* left, float* right, int numSamples)
{
    // Skip if no effect (full depth + full rate)
    if (bitDepth >= 15.9f && phaseIncrement >= 0.999f)
        return;

    float levels = std::pow(2.0f, bitDepth) - 1.0f;
    float invLevels = 1.0f / levels;

    for (int i = 0; i < numSamples; ++i) {
        phaseAccum += phaseIncrement;

        if (phaseAccum >= 1.0f) {
            phaseAccum -= 1.0f;

            // Quantize to bit depth
            holdL = std::round(left[i] * levels) * invLevels;
            holdR = std::round(right[i] * levels) * invLevels;
        }

        left[i] = holdL;
        right[i] = holdR;
    }
}

} // namespace xobese
