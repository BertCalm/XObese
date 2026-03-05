#include "Saturation.h"
#include <cmath>

namespace xobese {

void Saturation::processStereo(float* left, float* right, int numSamples)
{
    if (drive <= 0.001f)
        return;

    // Drive maps 0-1 to gain 1-8x
    float gain = 1.0f + drive * 7.0f;
    // Compensate output level
    float outputGain = 1.0f / std::sqrt(gain);

    for (int i = 0; i < numSamples; ++i) {
        float dryL = left[i];
        float dryR = right[i];

        // Asymmetric saturation: positive side clips harder for even-harmonic warmth
        auto saturate = [&](float x) -> float {
            float driven = x * gain;
            // Asymmetric: positive half gets extra 2nd harmonic via shifted tanh
            float wet = std::tanh(driven) * 0.7f + std::tanh(driven * 0.5f + 0.3f) * 0.3f;
            return wet * outputGain;
        };

        float wetL = saturate(dryL);
        float wetR = saturate(dryR);

        left[i]  = dryL + mix * (wetL - dryL);
        right[i] = dryR + mix * (wetR - dryR);
    }
}

} // namespace xobese
