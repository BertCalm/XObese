#include "Voice.h"
#include "Util/MathUtils.h"
#include <cmath>

namespace xobese {

void Voice::prepare(double sr, int /*maxBlockSize*/, const WavetableBank* bank)
{
    sampleRate = sr;
    wavetableBank = bank;

    subOsc.prepare(sr, bank);
    for (auto& osc : tripletOscs)
        osc.prepare(sr, bank);

    ampEnvelope.prepare(sr);

    // 5ms fade = sampleRate * 0.005 samples
    stealFadeRate = 1.0f / (float)(sr * 0.005);

    setupTuningTables();
}

void Voice::reset()
{
    subOsc.reset();
    for (auto& osc : tripletOscs)
        osc.reset();
    ampEnvelope.reset();
    currentNote = -1;
    age = 0;
    stealing = false;
    stealFadeGain = 1.0f;
}

void Voice::setupTuningTables()
{
    // Detune in cents per group
    // G1: center (0), G2: -5c, G3: +5c, G4: ±10c (per-osc below)
    float groupDetune[kNumGroups] = { 0.0f, -5.0f, +5.0f, 0.0f };
    for (int g = 0; g < kNumGroups; ++g) {
        for (int o = 0; o < kOscsPerGroup; ++o) {
            if (g == 3) {
                // G4 special: Root=0, +12st=-10c L, -12st=+10c R
                if (o == 0) detuneTable[g][o] = 0.0f;
                else if (o == 1) detuneTable[g][o] = -10.0f;
                else detuneTable[g][o] = +10.0f;
            } else {
                detuneTable[g][o] = groupDetune[g];
            }
        }
    }

    // Pan gains (constant-power panning)
    auto makePan = [](float pos) -> PanGains {
        // pos: -1 = full left, 0 = center, +1 = full right
        float angle = (pos + 1.0f) * 0.25f * (float)M_PI; // 0 to pi/2
        return { std::cos(angle), std::sin(angle) };
    };

    // G1: center (0.0)
    for (int o = 0; o < kOscsPerGroup; ++o)
        panTable[0][o] = makePan(0.0f);

    // G2: left (-0.3)
    for (int o = 0; o < kOscsPerGroup; ++o)
        panTable[1][o] = makePan(-0.3f);

    // G3: right (+0.3)
    for (int o = 0; o < kOscsPerGroup; ++o)
        panTable[2][o] = makePan(+0.3f);

    // G4: Root=center, +12st=hard-left, -12st=hard-right
    panTable[3][0] = makePan(0.0f);
    panTable[3][1] = makePan(-1.0f);
    panTable[3][2] = makePan(+1.0f);
}

void Voice::applyNoteFrequencies(int midiNote)
{
    // Sub oscillator
    float subNote = (float)(midiNote + subOctOffset * 12);
    subOsc.setFrequency(midiNoteToFreq(subNote));
    subOsc.setMidiNote(midiNote + subOctOffset * 12);
    // Sub always reads sine (triangle approximation via wavetable in v1.0)
    subOsc.setMorphPosition(0.0f);

    // Triplet groups
    for (int g = 0; g < kNumGroups; ++g) {
        for (int o = 0; o < kOscsPerGroup; ++o) {
            float note = (float)(midiNote + kGroupSemitones[o]);
            auto& osc = tripletOscs[g * kOscsPerGroup + o];
            osc.setFrequency(midiNoteToFreq(note));
            osc.setMidiNote(midiNote + kGroupSemitones[o]);
            osc.setDetuneOffset(detuneTable[g][o]);
        }
    }
}

void Voice::noteOn(int midiNote, float vel)
{
    // If currently active, initiate voice-steal fade
    if (isActive() && currentNote != midiNote) {
        stealing = true;
        stealFadeGain = 1.0f;
        pendingNote = midiNote;
        pendingVelocity = vel;
        return;
    }

    currentNote = midiNote;
    velocityGain = vel;
    age = 0;
    stealing = false;
    stealFadeGain = 1.0f;

    applyNoteFrequencies(midiNote);
    ampEnvelope.setADSR(ampAttackMs, ampDecayMs, ampSustain, ampReleaseMs);
    ampEnvelope.noteOn(vel);
}

void Voice::noteOff()
{
    ampEnvelope.noteOff();
}

bool Voice::isActive() const
{
    return !ampEnvelope.isIdle() || stealing;
}

void Voice::renderBlock(float* leftOut, float* rightOut, int numSamples)
{
    ampEnvelope.setADSR(ampAttackMs, ampDecayMs, ampSustain, ampReleaseMs);

    // Set morph position on all triplet oscillators
    for (auto& osc : tripletOscs)
        osc.setMorphPosition(mojoBlend);

    // Headroom: 13 oscillators, 5 voices max. Scale each voice down.
    constexpr float kVoiceGain = 0.05f; // ~-26dB per voice

    for (int i = 0; i < numSamples; ++i) {
        // Handle voice-steal fade
        if (stealing) {
            stealFadeGain -= stealFadeRate;
            if (stealFadeGain <= 0.0f) {
                // Fade complete — trigger the pending note
                stealing = false;
                stealFadeGain = 1.0f;
                currentNote = pendingNote;
                velocityGain = pendingVelocity;
                age = 0;
                applyNoteFrequencies(pendingNote);
                ampEnvelope.setADSR(ampAttackMs, ampDecayMs, ampSustain, ampReleaseMs);
                ampEnvelope.noteOn(pendingVelocity);
            }
        }

        float env = ampEnvelope.getNextSample() * stealFadeGain;

        // Sub oscillator (bypasses filters, mono → both channels)
        float sub = subOsc.getNextSample() * subLevel * env;

        // Triplet groups with panning
        float left = sub;
        float right = sub;

        for (int g = 0; g < kNumGroups; ++g) {
            // G2, G3, G4 are scaled by groupMix
            float gMix = (g == 0) ? 1.0f : groupMix;

            for (int o = 0; o < kOscsPerGroup; ++o) {
                float sample = tripletOscs[g * kOscsPerGroup + o].getNextSample();
                sample *= env * gMix;
                left  += sample * panTable[g][o].left;
                right += sample * panTable[g][o].right;
            }
        }

        leftOut[i]  += left * kVoiceGain;
        rightOut[i] += right * kVoiceGain;
    }
}

} // namespace xobese
