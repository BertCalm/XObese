#pragma once

namespace xobese {

// Dattorro plate reverb (simplified).
// Uses 4 allpass diffusers + 2 cross-coupled delay lines with damping.
class DattorroReverb {
public:
    void prepare(double sampleRate);
    void reset();

    void setSize(float s);         // 0-1 (controls delay line lengths)
    void setDecay(float d);        // 0-0.99
    void setDamping(float d);      // 0-1 (high-frequency absorption)
    void setMix(float m);          // 0-1

    void processStereo(float* left, float* right, int numSamples);

private:
    double sr = 44100.0;
    float sizeFactor = 0.5f;
    float decay = 0.7f;
    float damping = 0.5f;
    float mix = 0.0f;

    // Allpass diffusers (4 in series for input)
    struct AllPass {
        float* buffer = nullptr;
        int size = 0;
        int pos = 0;
        float feedback = 0.5f;

        void init(int maxSize);
        void free();
        void clear();
        float process(float input);
    };

    AllPass inputDiffusers[4];

    // Tank: 2 delay lines with damping
    struct DelayLine {
        float* buffer = nullptr;
        int size = 0;
        int pos = 0;

        void init(int maxSize);
        void free();
        void clear();
        void write(float value);
        float read(int offset) const;
    };

    DelayLine tankDelays[2];
    AllPass tankAllpasses[2];

    // Damping filter state
    float dampState[2] = {};

    // Pre-delay
    DelayLine preDelay;

    void initBuffers();
    void freeBuffers();
};

} // namespace xobese
