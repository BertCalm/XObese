#include "Voice.h"
#include "Util/MathUtils.h"

namespace xobese {

void Voice::prepare(double sampleRate, int /*maxBlockSize*/)
{
    osc.prepare(sampleRate);
    ampEnvelope.prepare(sampleRate);
}

void Voice::reset()
{
    osc.reset();
    ampEnvelope.reset();
    currentNote = -1;
    age = 0;
}

void Voice::noteOn(int midiNote, float vel)
{
    currentNote = midiNote;
    velocity = vel;
    age = 0;

    osc.setFrequency(midiNoteToFreq((float)midiNote));
    ampEnvelope.setADSR(ampAttackMs, ampDecayMs, ampSustain, ampReleaseMs);
    ampEnvelope.noteOn(vel);
}

void Voice::noteOff()
{
    ampEnvelope.noteOff();
}

void Voice::renderBlock(float* leftOut, float* rightOut, int numSamples)
{
    ampEnvelope.setADSR(ampAttackMs, ampDecayMs, ampSustain, ampReleaseMs);

    for (int i = 0; i < numSamples; ++i) {
        float env = ampEnvelope.getNextSample();
        float sample = osc.getNextSample() * env * 0.2f; // -14dB headroom for stacking
        leftOut[i] += sample;
        rightOut[i] += sample;
    }
}

} // namespace xobese
