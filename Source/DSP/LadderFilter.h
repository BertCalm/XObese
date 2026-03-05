#pragma once

namespace xobese {

// Zero-Delay Feedback (ZDF) 4-pole ladder lowpass filter.
// Features: internal drive/saturation, self-oscillation at high resonance.
class LadderFilter {
public:
    void prepare(double sampleRate);
    void reset();

    void setCutoff(float hz);       // 20-20000 Hz
    void setResonance(float r);     // 0.0-1.0 (self-oscillation > 0.95)
    void setDrive(float drive);     // 0.0-1.0

    float processSample(float input);

private:
    double sr = 44100.0;
    float cutoffHz = 2000.0f;
    float resonance = 0.2f;
    float driveGain = 1.0f;

    // Filter state: 4 cascaded 1-pole sections
    float s[4] = {};   // state variables
    float g = 0.0f;    // coefficient derived from cutoff

    void updateCoefficients();
};

} // namespace xobese
