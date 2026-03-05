#pragma once

namespace xobese {

// Post-filter saturation with tanh soft-clip and asymmetric warmth mode.
// Processes stereo in-place.
class Saturation {
public:
    void setDrive(float d) { drive = d; }    // 0-1
    void setMix(float m) { mix = m; }        // 0-1 dry/wet

    void processStereo(float* left, float* right, int numSamples);

private:
    float drive = 0.3f;
    float mix = 1.0f;
};

} // namespace xobese
