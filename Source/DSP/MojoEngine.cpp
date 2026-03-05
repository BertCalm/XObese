#include "MojoEngine.h"
#include <cmath>

namespace xobese {

void MojoEngine::prepare(double sampleRate, int numOscillators)
{
    activeOscCount = numOscillators;
    for (int i = 0; i < numOscillators; ++i) {
        // Different seed per oscillator to prevent correlated drift
        driftLFOs[i].setSeed(static_cast<uint32_t>(i * 7919 + 42));
        // 0.1Hz drift rate per spec
        driftLFOs[i].setRate(0.1f, sampleRate);
    }
}

void MojoEngine::reset()
{
    // Re-seed with same seeds for deterministic behavior
    for (int i = 0; i < activeOscCount; ++i)
        driftLFOs[i].setSeed(static_cast<uint32_t>(i * 7919 + 42));
}

float MojoEngine::getPitchDriftCents(int oscIndex, float analogAmount)
{
    if (analogAmount <= 0.0f || oscIndex >= activeOscCount)
        return 0.0f;

    // ±3 cents max drift, scaled by analog amount
    float noise = driftLFOs[oscIndex].getNextSample();
    return noise * 3.0f * analogAmount;
}

float MojoEngine::applySoftClip(float sample, float analogAmount)
{
    if (analogAmount <= 0.0f)
        return sample;

    // Blend between clean and tanh-clipped signal
    float clipped = std::tanh(sample);
    return sample + analogAmount * (clipped - sample);
}

} // namespace xobese
