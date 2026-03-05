#include "SynthEngine.h"
#include "Util/MathUtils.h"

namespace xobese {

void SynthEngine::prepare(double sr, int maxBlockSize)
{
    sampleRate = sr;
    // WavetableBank generates tables in its constructor — no re-init needed
    voiceAllocator.prepare(sr, maxBlockSize, &wavetableBank);
}

void SynthEngine::reset()
{
    voiceAllocator.reset();
}

void SynthEngine::updateParameters(float ampA, float ampD, float ampS, float ampR,
                                    float masterVolDb, float mojo, float subLevelDb,
                                    int subOct, float grpMix)
{
    masterGain = dbToGain(masterVolDb);
    float subGain = dbToGain(subLevelDb);

    for (auto& voice : voiceAllocator.getVoices()) {
        voice.ampAttackMs = ampA;
        voice.ampDecayMs = ampD;
        voice.ampSustain = ampS;
        voice.ampReleaseMs = ampR;
        voice.mojoBlend = mojo;
        voice.subLevel = subGain;
        voice.subOctOffset = subOct;
        voice.groupMix = grpMix;
    }
}

void SynthEngine::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Handle MIDI
    for (const auto metadata : midi) {
        const auto msg = metadata.getMessage();

        if (msg.isNoteOn())
            voiceAllocator.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            voiceAllocator.noteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            voiceAllocator.reset();
    }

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

    // Master volume
    buffer.applyGain(masterGain);
}

} // namespace xobese
