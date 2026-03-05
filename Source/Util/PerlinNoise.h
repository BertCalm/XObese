#pragma once

#include <cstdint>
#include <cmath>

namespace xobese {

// Minimal 1D Perlin noise for analog drift simulation.
// Produces smooth, band-limited random values at a given rate.
class PerlinNoise1D {
public:
    void setSeed(uint32_t seed)
    {
        state = seed;
        // Generate initial gradient values
        for (int i = 0; i < 256; ++i)
            gradients[i] = randomFloat();
    }

    void setRate(float hz, double sampleRate)
    {
        phaseIncrement = hz / (float)sampleRate;
    }

    // Returns value in [-1, 1], call once per sample
    float getNextSample()
    {
        int idx0 = (int)phase & 0xFF;
        int idx1 = (idx0 + 1) & 0xFF;
        float frac = phase - (float)(int)phase;

        // Smoothstep interpolation
        float t = frac * frac * (3.0f - 2.0f * frac);
        float value = gradients[idx0] * (1.0f - t) + gradients[idx1] * t;

        phase += phaseIncrement;
        if (phase >= 256.0f)
            phase -= 256.0f;

        return value;
    }

private:
    float phase = 0.0f;
    float phaseIncrement = 0.0f;
    uint32_t state = 12345;
    float gradients[256] = {};

    float randomFloat()
    {
        // xorshift32
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (float)(int32_t)state / (float)0x7FFFFFFF;
    }
};

} // namespace xobese
