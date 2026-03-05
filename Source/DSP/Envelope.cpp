#include "Envelope.h"
#include <algorithm>
#include <cmath>

namespace xobese {

void Envelope::prepare(double sampleRate)
{
    sr = sampleRate;
    reset();
}

void Envelope::reset()
{
    state = State::Idle;
    currentLevel = 0.0f;
}

void Envelope::setADSR(float attackMs, float decayMs, float sustain, float releaseMs)
{
    float attackSamples = std::max(1.0f, attackMs * 0.001f * (float)sr);
    attackRate = 1.0f / attackSamples;

    float decaySamples = std::max(1.0f, decayMs * 0.001f * (float)sr);
    decayRate = 1.0f / decaySamples;

    sustainLevel = std::clamp(sustain, 0.0f, 1.0f);

    float releaseSamples = std::max(1.0f, releaseMs * 0.001f * (float)sr);
    releaseRate = 1.0f / releaseSamples;
}

void Envelope::noteOn(float velocity)
{
    peakLevel = std::clamp(velocity, 0.0f, 1.0f);
    state = State::Attack;
}

void Envelope::noteOff()
{
    if (state != State::Idle)
        state = State::Release;
}

float Envelope::getNextSample()
{
    switch (state) {
        case State::Idle:
            return 0.0f;

        case State::Attack:
            currentLevel += attackRate * peakLevel;
            if (currentLevel >= peakLevel) {
                currentLevel = peakLevel;
                state = State::Decay;
            }
            break;

        case State::Decay: {
            // Exponential decay toward sustain level
            float target = sustainLevel * peakLevel;
            currentLevel += (target - currentLevel) * decayRate;
            if (std::abs(currentLevel - target) < 0.0001f) {
                currentLevel = target;
                state = State::Sustain;
            }
            break;
        }

        case State::Sustain:
            currentLevel = sustainLevel * peakLevel;
            break;

        case State::Release:
            // Exponential release toward 0
            currentLevel *= (1.0f - releaseRate);
            if (currentLevel < 0.0001f) {
                currentLevel = 0.0f;
                state = State::Idle;
            }
            break;
    }

    return currentLevel;
}

} // namespace xobese
