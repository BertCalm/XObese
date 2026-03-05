#pragma once

namespace xobese {

// Stereo ping-pong delay with feedback and filtering.
// Signal bounces L→R→L with each tap.
class PingPongDelay {
public:
    void prepare(double sampleRate);
    void reset();

    void setDelayTime(float ms);        // 1-1000ms (per tap)
    void setFeedback(float fb);         // 0-0.95
    void setMix(float m);               // 0-1
    void setDamping(float d);           // 0-1 (lowpass on feedback)

    void processStereo(float* left, float* right, int numSamples);

private:
    double sr = 44100.0;
    float delayMs = 250.0f;
    float feedback = 0.3f;
    float mix = 0.0f;
    float damping = 0.3f;

    // Circular buffer — 2 seconds max at 96kHz
    static constexpr int kMaxDelaySamples = 192000;
    float* bufferL = nullptr;
    float* bufferR = nullptr;
    int bufferSize = 0;
    int writePos = 0;
    int delaySamples = 0;

    // Feedback damping filter state
    float dampL = 0.0f, dampR = 0.0f;

    void allocateBuffers();
    void freeBuffers();
};

} // namespace xobese
