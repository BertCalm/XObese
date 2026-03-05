#include "LadderFilter.h"
#include <cmath>
#include <algorithm>

namespace xobese {

static constexpr float kPi = (float)M_PI;

// Fast tanh approximation (Pade 3/2)
static inline float fastTanh(float x)
{
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

void LadderFilter::prepare(double sampleRate)
{
    sr = sampleRate;
    reset();
}

void LadderFilter::reset()
{
    s[0] = s[1] = s[2] = s[3] = 0.0f;
}

void LadderFilter::setCutoff(float hz)
{
    cutoffHz = std::clamp(hz, 20.0f, 20000.0f);
    updateCoefficients();
}

void LadderFilter::setResonance(float r)
{
    resonance = std::clamp(r, 0.0f, 1.0f);
}

void LadderFilter::setDrive(float drive)
{
    // Map 0-1 to 1-4x gain
    driveGain = 1.0f + drive * 3.0f;
}

void LadderFilter::updateCoefficients()
{
    // Bilinear pre-warp for ZDF
    float wc = 2.0f * kPi * cutoffHz / (float)sr;
    g = std::tan(wc * 0.5f);
}

float LadderFilter::processSample(float input)
{
    // Internal saturation (pre-filter drive)
    float driven = fastTanh(input * driveGain);

    // Feedback coefficient: 4 * resonance for 4-pole self-oscillation
    float k = 4.0f * resonance;

    // Estimate feedback from previous state (4th stage output)
    float fb = s[3];

    // Input with resonance feedback
    float u = driven - k * fb;

    // 4 cascaded 1-pole ZDF lowpass stages
    // Each stage: y = (g * x + s) / (1 + g)
    float G = g / (1.0f + g);

    float v0 = u;
    float lp0 = G * (v0 - s[0]) + s[0];
    s[0] = lp0 + G * (v0 - s[0]);

    float lp1 = G * (lp0 - s[1]) + s[1];
    s[1] = lp1 + G * (lp0 - s[1]);

    float lp2 = G * (lp1 - s[2]) + s[2];
    s[2] = lp2 + G * (lp1 - s[2]);

    float lp3 = G * (lp2 - s[3]) + s[3];
    s[3] = lp3 + G * (lp2 - s[3]);

    // Soft-clip output to tame self-oscillation peaks
    return fastTanh(lp3);
}

} // namespace xobese
