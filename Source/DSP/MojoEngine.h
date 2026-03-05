#pragma once

#include "Util/PerlinNoise.h"
#include <array>

namespace xobese {

static constexpr int kMaxMojoOscillators = 13;

// MojoEngine provides per-oscillator analog drift and soft-clip.
// At Mojo=0 (full analog): ±3 cents pitch drift via Perlin noise + tanh soft-clip.
// At Mojo=1 (full digital): no drift, no soft-clip, pure wavetable output.
// In between: linear blend of both behaviors.
class MojoEngine {
public:
    void prepare(double sampleRate, int numOscillators);
    void reset();

    // Returns pitch offset in cents for oscillator index (scaled by mojoAmount)
    float getPitchDriftCents(int oscIndex, float analogAmount);

    // Applies soft-clip scaled by analog amount. At analog=1, full tanh. At 0, passthrough.
    float applySoftClip(float sample, float analogAmount);

private:
    std::array<PerlinNoise1D, kMaxMojoOscillators> driftLFOs;
    int activeOscCount = 0;
};

} // namespace xobese
