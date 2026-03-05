#include "SynthEngine.h"
#include "Util/MathUtils.h"
#include <cmath>

namespace xobese {

void SynthEngine::prepare(double sr, int maxBlockSize)
{
    sampleRate = sr;
    voiceAllocator.prepare(sr, maxBlockSize, &wavetableBank);
    fxChain.prepare(sr);

    aftertouchSlewRate = 1.0f / (float)(sr * 0.01);
    currentAftertouch = 0.0f;
    aftertouchTarget = 0.0f;
}

void SynthEngine::reset()
{
    voiceAllocator.reset();
    fxChain.reset();
    currentAftertouch = 0.0f;
    aftertouchTarget = 0.0f;
}

void SynthEngine::updateParameters(const SynthParams& p)
{
    masterGain = dbToGain(p.masterVolDb);
    float subGain = dbToGain(p.subLevelDb);

    for (auto& voice : voiceAllocator.getVoices()) {
        voice.ampAttackMs = p.ampA;
        voice.ampDecayMs = p.ampD;
        voice.ampSustain = p.ampS;
        voice.ampReleaseMs = p.ampR;
        voice.mojoBlend = p.mojo;
        voice.subLevel = subGain;
        voice.subOctOffset = p.subOct;
        voice.groupMix = p.grpMix;
        voice.filterCutoffHz = p.filtCut;
        voice.filterResonance = p.filtRes;
        voice.filterKeyTrack = p.filtKtrk;
        voice.filterEnvDepth = p.filtEnvAmt;
        voice.filterEnvAttackMs = p.filtEnvA;
        voice.filterEnvDecayMs = p.filtEnvD;
        voice.filterDrive = p.drive;
    }

    fxChain.updateParameters(p.fx);
}

void SynthEngine::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Handle MIDI events
    for (const auto metadata : midi) {
        const auto msg = metadata.getMessage();

        if (msg.isNoteOn())
            voiceAllocator.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            voiceAllocator.noteOff(msg.getNoteNumber());
        else if (msg.isChannelPressure())
            aftertouchTarget = msg.getChannelPressureValue() / 127.0f;
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            voiceAllocator.reset();
    }

    // Smooth aftertouch and push to voices (per-block, not per-sample, is close enough)
    float atDelta = aftertouchTarget - currentAftertouch;
    float maxStep = aftertouchSlewRate * (float)buffer.getNumSamples();
    if (std::abs(atDelta) > maxStep)
        currentAftertouch += (atDelta > 0.0f ? maxStep : -maxStep);
    else
        currentAftertouch = aftertouchTarget;

    for (auto& voice : voiceAllocator.getVoices())
        voice.channelAftertouch = currentAftertouch;

    // Clear buffer and render voices
    buffer.clear();
    auto* leftChannel = buffer.getWritePointer(0);
    auto* rightChannel = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : leftChannel;

    for (auto& voice : voiceAllocator.getVoices()) {
        if (voice.isActive()) {
            voice.renderBlock(leftChannel, rightChannel, buffer.getNumSamples());
            voice.incrementAge();
        }
    }

    // FX chain (post-voice, pre-master)
    fxChain.processStereo(leftChannel, rightChannel, buffer.getNumSamples());

    // Master volume
    buffer.applyGain(masterGain);
}

} // namespace xobese
