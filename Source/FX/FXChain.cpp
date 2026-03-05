#include "FXChain.h"

namespace xobese {

void FXChain::prepare(double sampleRate)
{
    bitcrusher.prepare(sampleRate);
    chorus.prepare(sampleRate);
    delay.prepare(sampleRate);
    reverb.prepare(sampleRate);
    limiter.prepare(sampleRate);
    limiter.setCeiling(-0.3f);
}

void FXChain::reset()
{
    bitcrusher.reset();
    chorus.reset();
    delay.reset();
    reverb.reset();
    limiter.reset();
}

void FXChain::updateParameters(const FXParams& p)
{
    saturation.setDrive(p.drive);
    saturation.setMix(1.0f);  // always full wet when drive > 0

    bitcrusher.setBitDepth(p.crushBits);
    bitcrusher.setSampleRateReduction(p.crushRate);

    chorus.setRate(p.chorusRate);
    chorus.setDepth(p.chorusDepth);
    chorus.setMix(p.chorusDepth > 0.01f ? 0.5f : 0.0f); // auto-mix from depth

    delay.setDelayTime(p.delayTime);
    delay.setFeedback(p.delayFeedback);
    delay.setMix(p.delayMix);

    reverb.setSize(p.reverbSize);
    reverb.setDamping(0.5f);
    reverb.setMix(p.reverbMix);
}

void FXChain::processStereo(float* left, float* right, int numSamples)
{
    saturation.processStereo(left, right, numSamples);
    bitcrusher.processStereo(left, right, numSamples);
    chorus.processStereo(left, right, numSamples);
    delay.processStereo(left, right, numSamples);
    reverb.processStereo(left, right, numSamples);
    limiter.processStereo(left, right, numSamples);
}

} // namespace xobese
