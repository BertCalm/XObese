#include "DattorroReverb.h"
#include <cmath>
#include <cstring>
#include <algorithm>

namespace xobese {

// --- AllPass ---

void DattorroReverb::AllPass::init(int maxSize)
{
    free();
    size = maxSize;
    buffer = new float[size]();
    pos = 0;
}

void DattorroReverb::AllPass::free()
{
    delete[] buffer;
    buffer = nullptr;
}

void DattorroReverb::AllPass::clear()
{
    if (buffer) std::memset(buffer, 0, sizeof(float) * size);
    pos = 0;
}

float DattorroReverb::AllPass::process(float input)
{
    float delayed = buffer[pos];
    float node = input + delayed * feedback;
    buffer[pos] = node;
    pos = (pos + 1) % size;
    return delayed - node * feedback;
}

// --- DelayLine ---

void DattorroReverb::DelayLine::init(int maxSize)
{
    free();
    size = maxSize;
    buffer = new float[size]();
    pos = 0;
}

void DattorroReverb::DelayLine::free()
{
    delete[] buffer;
    buffer = nullptr;
}

void DattorroReverb::DelayLine::clear()
{
    if (buffer) std::memset(buffer, 0, sizeof(float) * size);
    pos = 0;
}

void DattorroReverb::DelayLine::write(float value)
{
    buffer[pos] = value;
    pos = (pos + 1) % size;
}

float DattorroReverb::DelayLine::read(int offset) const
{
    int idx = pos - offset;
    if (idx < 0) idx += size;
    return buffer[idx];
}

// --- DattorroReverb ---

void DattorroReverb::prepare(double sampleRate)
{
    sr = sampleRate;
    initBuffers();
    reset();
}

void DattorroReverb::initBuffers()
{
    freeBuffers();

    float scale = (float)(sr / 29761.0); // Dattorro reference rate

    // Input diffusers (Dattorro prime sizes, scaled to sample rate)
    int diffSizes[4] = {
        (int)(142 * scale), (int)(107 * scale),
        (int)(379 * scale), (int)(277 * scale)
    };
    for (int i = 0; i < 4; ++i) {
        inputDiffusers[i].init(diffSizes[i]);
        inputDiffusers[i].feedback = (i < 2) ? 0.75f : 0.625f;
    }

    // Tank delay lines
    tankDelays[0].init((int)(4453 * scale));
    tankDelays[1].init((int)(3720 * scale));

    // Tank allpasses
    tankAllpasses[0].init((int)(1800 * scale));
    tankAllpasses[0].feedback = 0.5f;
    tankAllpasses[1].init((int)(2656 * scale));
    tankAllpasses[1].feedback = 0.5f;

    // Pre-delay (10ms max)
    preDelay.init((int)(sr * 0.01));
}

void DattorroReverb::freeBuffers()
{
    for (auto& d : inputDiffusers) d.free();
    for (auto& d : tankDelays) d.free();
    for (auto& a : tankAllpasses) a.free();
    preDelay.free();
}

void DattorroReverb::reset()
{
    for (auto& d : inputDiffusers) d.clear();
    for (auto& d : tankDelays) d.clear();
    for (auto& a : tankAllpasses) a.clear();
    preDelay.clear();
    dampState[0] = dampState[1] = 0.0f;
}

void DattorroReverb::setSize(float s)
{
    sizeFactor = std::clamp(s, 0.0f, 1.0f);
    decay = 0.3f + sizeFactor * 0.69f; // 0.3 to 0.99
}

void DattorroReverb::setDecay(float d)
{
    decay = std::clamp(d, 0.0f, 0.99f);
}

void DattorroReverb::setDamping(float d)
{
    damping = std::clamp(d, 0.0f, 1.0f);
}

void DattorroReverb::setMix(float m)
{
    mix = std::clamp(m, 0.0f, 1.0f);
}

void DattorroReverb::processStereo(float* left, float* right, int numSamples)
{
    if (mix <= 0.001f)
        return;

    float dampCoeff = damping * 0.7f;

    for (int i = 0; i < numSamples; ++i) {
        float dryL = left[i];
        float dryR = right[i];

        // Mono input sum
        float input = (dryL + dryR) * 0.5f;

        // Input diffusion (4-stage allpass chain)
        float diffused = input;
        for (auto& ap : inputDiffusers)
            diffused = ap.process(diffused);

        // Read from tank delay lines
        int readLen0 = std::max(1, (int)(tankDelays[0].size * (0.3f + sizeFactor * 0.7f)));
        int readLen1 = std::max(1, (int)(tankDelays[1].size * (0.3f + sizeFactor * 0.7f)));
        float tank0 = tankDelays[0].read(readLen0);
        float tank1 = tankDelays[1].read(readLen1);

        // Damping (one-pole lowpass)
        dampState[0] += dampCoeff * (tank0 - dampState[0]);
        dampState[1] += dampCoeff * (tank1 - dampState[1]);
        float damp0 = tank0 - dampCoeff * (tank0 - dampState[0]);
        float damp1 = tank1 - dampCoeff * (tank1 - dampState[1]);

        // Cross-coupled feedback: tank 0 feeds tank 1 and vice versa
        float fb0 = tankAllpasses[0].process(damp1 * decay + diffused);
        float fb1 = tankAllpasses[1].process(damp0 * decay + diffused);

        tankDelays[0].write(fb0);
        tankDelays[1].write(fb1);

        // Output: decorrelated taps from both tanks
        float wetL = tank0 * 0.6f + tank1 * 0.4f;
        float wetR = tank1 * 0.6f + tank0 * 0.4f;

        left[i]  = dryL + mix * (wetL - dryL);
        right[i] = dryR + mix * (wetR - dryR);
    }
}

} // namespace xobese
