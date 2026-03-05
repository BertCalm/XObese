#include "Oscillator.h"
#include "Util/MathUtils.h"
#include <cmath>

namespace xobese {

void Oscillator::prepare(double sampleRate)
{
    sr = sampleRate;
    reset();
}

void Oscillator::reset()
{
    phase = 0.0f;
    phaseIncrement = 0.0f;
}

void Oscillator::setFrequency(float hz)
{
    phaseIncrement = hz / (float)sr;
}

float Oscillator::getNextSample()
{
    float sample = std::sin(phase * 2.0f * (float)M_PI);
    phase += phaseIncrement;
    if (phase >= 1.0f)
        phase -= 1.0f;
    return sample;
}

} // namespace xobese
