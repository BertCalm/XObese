#pragma once

namespace xobese {

class Envelope {
public:
    void prepare(double sampleRate);
    void reset();

    void setADSR(float attackMs, float decayMs, float sustain, float releaseMs);
    void noteOn(float velocity = 1.0f);
    void noteOff();
    float getNextSample();
    bool isIdle() const { return state == State::Idle; }

private:
    enum class State { Idle, Attack, Decay, Sustain, Release };
    State state = State::Idle;

    double sr = 44100.0;
    float attackRate = 0.0f;
    float decayRate = 0.0f;
    float sustainLevel = 0.8f;
    float releaseRate = 0.0f;
    float currentLevel = 0.0f;
    float peakLevel = 1.0f;
};

} // namespace xobese
