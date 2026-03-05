#include "Voice.h"
#include "Util/MathUtils.h"
#include <cmath>
#include <algorithm>

namespace xobese {

void Voice::prepare(double sampleRate, int /*maxBlockSize*/, const WavetableBank* bank)
{
    sr = sampleRate;
    wavetableBank = bank;

    subOsc.prepare(sampleRate, bank);
    for (auto& osc : tripletOscs)
        osc.prepare(sampleRate, bank);

    for (auto& f : filters)
        f.prepare(sampleRate);

    mojoEngine.prepare(sampleRate, kNumOscillators);

    ampEnvelope.prepare(sampleRate);
    filterEnvelope.prepare(sampleRate);

    // 5ms fade = sampleRate * 0.005 samples
    stealFadeRate = 1.0f / (float)(sampleRate * 0.005);

    setupTuningTables();
}

void Voice::reset()
{
    subOsc.reset();
    for (auto& osc : tripletOscs)
        osc.reset();
    for (auto& f : filters)
        f.reset();
    mojoEngine.reset();
    ampEnvelope.reset();
    filterEnvelope.reset();
    currentNote = -1;
    age = 0;
    stealing = false;
    stealFadeGain = 1.0f;
}

void Voice::setupTuningTables()
{
    // Detune in cents per group
    float groupDetune[kNumGroups] = { 0.0f, -5.0f, +5.0f, 0.0f };
    for (int g = 0; g < kNumGroups; ++g) {
        for (int o = 0; o < kOscsPerGroup; ++o) {
            if (g == 3) {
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
        float angle = (pos + 1.0f) * 0.25f * (float)M_PI;
        return { std::cos(angle), std::sin(angle) };
    };

    for (int o = 0; o < kOscsPerGroup; ++o)
        panTable[0][o] = makePan(0.0f);
    for (int o = 0; o < kOscsPerGroup; ++o)
        panTable[1][o] = makePan(-0.3f);
    for (int o = 0; o < kOscsPerGroup; ++o)
        panTable[2][o] = makePan(+0.3f);
    panTable[3][0] = makePan(0.0f);
    panTable[3][1] = makePan(-1.0f);
    panTable[3][2] = makePan(+1.0f);
}

void Voice::computeKeyTrackOffset(int midiNote)
{
    // Key tracking: at 1.0, cutoff tracks pitch 1:1.
    // Reference point: middle C (MIDI 60). Offset in semitones from C3.
    float semitoneOffset = (float)(midiNote - 60) * filterKeyTrack;
    // Convert semitone offset to frequency ratio applied to cutoff
    keyTrackOffset = semitoneOffset; // stored as semitones, applied in render
}

void Voice::applyNoteFrequencies(int midiNote)
{
    float subNote = (float)(midiNote + subOctOffset * 12);
    subOsc.setFrequency(midiNoteToFreq(subNote));
    subOsc.setMidiNote(midiNote + subOctOffset * 12);
    subOsc.setMorphPosition(0.0f); // Sub always sine

    for (int g = 0; g < kNumGroups; ++g) {
        for (int o = 0; o < kOscsPerGroup; ++o) {
            float note = (float)(midiNote + kGroupSemitones[o]);
            auto& osc = tripletOscs[g * kOscsPerGroup + o];
            osc.setFrequency(midiNoteToFreq(note));
            osc.setMidiNote(midiNote + kGroupSemitones[o]);
            osc.setDetuneOffset(detuneTable[g][o]);
        }
    }

    computeKeyTrackOffset(midiNote);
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

    // Filter envelope: velocity scales depth by 50% (spec 1.8)
    filterEnvelope.setADSR(filterEnvAttackMs, filterEnvDecayMs, 0.0f, 1.0f);
    filterEnvelope.noteOn(1.0f); // full peak, velocity scaling applied at modulation

    // Reset filters for clean note start
    for (auto& f : filters)
        f.reset();
}

void Voice::noteOff()
{
    ampEnvelope.noteOff();
    filterEnvelope.noteOff();
}

bool Voice::isActive() const
{
    return !ampEnvelope.isIdle() || stealing;
}

void Voice::renderBlock(float* leftOut, float* rightOut, int numSamples)
{
    ampEnvelope.setADSR(ampAttackMs, ampDecayMs, ampSustain, ampReleaseMs);
    filterEnvelope.setADSR(filterEnvAttackMs, filterEnvDecayMs, 0.0f, 1.0f);

    // Analog amount: 1.0 - mojoBlend (mojo=0 is full analog)
    float analogAmount = 1.0f - mojoBlend;

    // Set morph position on all triplet oscillators
    for (auto& osc : tripletOscs)
        osc.setMorphPosition(mojoBlend);

    // Set filter drive
    for (auto& f : filters) {
        f.setResonance(filterResonance);
        f.setDrive(filterDrive);
    }

    constexpr float kVoiceGain = 0.05f;

    for (int i = 0; i < numSamples; ++i) {
        // Handle voice-steal fade
        if (stealing) {
            stealFadeGain -= stealFadeRate;
            if (stealFadeGain <= 0.0f) {
                stealing = false;
                stealFadeGain = 1.0f;
                currentNote = pendingNote;
                velocityGain = pendingVelocity;
                age = 0;
                applyNoteFrequencies(pendingNote);
                ampEnvelope.setADSR(ampAttackMs, ampDecayMs, ampSustain, ampReleaseMs);
                ampEnvelope.noteOn(pendingVelocity);
                filterEnvelope.setADSR(filterEnvAttackMs, filterEnvDecayMs, 0.0f, 1.0f);
                filterEnvelope.noteOn(1.0f);
                for (auto& f : filters) f.reset();
            }
        }

        float ampEnv = ampEnvelope.getNextSample() * stealFadeGain;

        // Filter envelope modulation
        float filtEnvVal = filterEnvelope.getNextSample();
        // Velocity modulates filter env depth by 50% (spec 1.8)
        float velFiltScale = 0.5f + 0.5f * velocityGain;
        float filtEnvOffset = filtEnvVal * filterEnvDepth * velFiltScale;

        // Compute filter cutoff: base + key tracking + envelope + aftertouch
        // Key tracking: semitone offset → frequency ratio
        float cutoffSemitones = freqToMidiNote(filterCutoffHz)
                              + keyTrackOffset
                              + filtEnvOffset * 48.0f  // ±48 semitones = ±4 octaves range
                              + channelAftertouch * 24.0f; // +2 octaves at max aftertouch
        float modulatedCutoff = midiNoteToFreq(std::clamp(cutoffSemitones, 8.0f, 136.0f));

        // Apply Mojo drift to oscillators
        // Sub: index 0
        float subDrift = mojoEngine.getPitchDriftCents(0, analogAmount);
        if (subDrift != 0.0f)
            subOsc.setDetuneOffset(subDrift);

        float subSample = subOsc.getNextSample();
        subSample = mojoEngine.applySoftClip(subSample, analogAmount);
        float sub = subSample * subLevel * ampEnv;

        // Triplet groups: oscillators → sum → filter → per-osc pan
        float left = sub;
        float right = sub;

        for (int g = 0; g < kNumGroups; ++g) {
            float gMix = (g == 0) ? 1.0f : groupMix;

            // Generate and soft-clip each oscillator, store for panning after filter
            float oscSamples[kOscsPerGroup];
            float groupSum = 0.0f;

            for (int o = 0; o < kOscsPerGroup; ++o) {
                int oscIdx = g * kOscsPerGroup + o + 1;
                float drift = mojoEngine.getPitchDriftCents(oscIdx, analogAmount);

                auto& osc = tripletOscs[g * kOscsPerGroup + o];
                osc.setDetuneOffset(detuneTable[g][o] + drift);

                float sample = osc.getNextSample();
                sample = mojoEngine.applySoftClip(sample, analogAmount);
                oscSamples[o] = sample;
                groupSum += sample;
            }

            // Filter the summed group
            filters[g].setCutoff(modulatedCutoff);
            float filterGain = (groupSum != 0.0f)
                ? filters[g].processSample(groupSum) / groupSum
                : 1.0f;
            // Clamp filter gain to prevent extreme values from near-zero input
            filterGain = std::clamp(filterGain, -4.0f, 4.0f);

            // Pan each oscillator individually (critical for G4 stereo spread)
            for (int o = 0; o < kOscsPerGroup; ++o) {
                float s = oscSamples[o] * filterGain * ampEnv * gMix;
                left  += s * panTable[g][o].left;
                right += s * panTable[g][o].right;
            }
        }

        leftOut[i]  += left * kVoiceGain;
        rightOut[i] += right * kVoiceGain;
    }
}

} // namespace xobese
