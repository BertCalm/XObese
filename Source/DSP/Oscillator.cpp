#include "Oscillator.h"
#include "Util/MathUtils.h"
#include <cmath>
#include <algorithm>

namespace xobese {

void Oscillator::prepare(double sampleRate, const WavetableBank* bank)
{
    sr = sampleRate;
    wavetableBank = bank;
    reset();
}

void Oscillator::reset()
{
    phase = 0.0f;
    phaseIncrement = 0.0f;
    noiseState = 12345;
}

void Oscillator::setFrequency(float hz)
{
    baseFrequency = hz;
    recalcPhaseIncrement();
}

void Oscillator::setMorphPosition(float morph)
{
    morphPosition = std::clamp(morph, 0.0f, 1.0f);
}

void Oscillator::setDetuneOffset(float cents)
{
    detuneCents = cents;
    recalcPhaseIncrement();
}

void Oscillator::recalcPhaseIncrement()
{
    float freq = baseFrequency * std::pow(2.0f, detuneCents / 1200.0f);
    phaseIncrement = freq / (float)sr;
}

float Oscillator::nextNoise()
{
    // xorshift32 — fast, deterministic, no allocation
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return (float)(int32_t)noiseState / (float)INT32_MAX;
}

float Oscillator::getNextSample()
{
    float sample;

    if (wavetableBank == nullptr) {
        // Fallback sine (should not happen after prepare())
        sample = std::sin(phase * 2.0f * (float)M_PI);
    } else {
        // Morph mapping: 0.0=Sine, 0.33=Saw, 0.66=Square, 1.0=Noise
        if (morphPosition <= 0.33f) {
            // Sine → Saw
            float t = morphPosition / 0.33f;
            sample = wavetableBank->readMorphed(
                WavetableBank::Waveform::Sine, WavetableBank::Waveform::Saw,
                t, midiNote, phase);
        } else if (morphPosition <= 0.66f) {
            // Saw → Square
            float t = (morphPosition - 0.33f) / 0.33f;
            sample = wavetableBank->readMorphed(
                WavetableBank::Waveform::Saw, WavetableBank::Waveform::Square,
                t, midiNote, phase);
        } else {
            // Square → Noise (equal-power crossfade)
            float t = (morphPosition - 0.66f) / 0.34f;
            float sqSample = WavetableBank::readSample(
                wavetableBank->getTable(WavetableBank::Waveform::Square, midiNote),
                phase);
            float noiseSample = nextNoise();

            // Equal-power crossfade: cos/sin curve
            float gainA = std::cos(t * (float)M_PI * 0.5f);
            float gainB = std::sin(t * (float)M_PI * 0.5f);
            sample = sqSample * gainA + noiseSample * gainB;
        }
    }

    // Advance phase
    phase += phaseIncrement;
    if (phase >= 1.0f)
        phase -= 1.0f;

    return sample;
}

} // namespace xobese
