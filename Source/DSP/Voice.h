#pragma once

#include "Oscillator.h"
#include "Envelope.h"
#include "LadderFilter.h"
#include "MojoEngine.h"
#include "WavetableBank.h"
#include <array>

namespace xobese {

// Full 13-oscillator voice:
//   Osc 0:     Sub (triangle, -12st default, bypasses filters)
//   Osc 1-3:   Group 1 (Root, +12, -12) — center, no detune → Filter 1
//   Osc 4-6:   Group 2 (Root, +12, -12) — left pan, -5 cents → Filter 2
//   Osc 7-9:   Group 3 (Root, +12, -12) — right pan, +5 cents → Filter 3
//   Osc 10-12: Group 4 (Root, +12, -12) — stereo wide, ±10 cents → Filter 4

static constexpr int kNumOscillators = 13;
static constexpr int kNumGroups = 4;
static constexpr int kOscsPerGroup = 3;

class Voice {
public:
    void prepare(double sampleRate, int maxBlockSize, const WavetableBank* bank);
    void reset();

    void noteOn(int midiNote, float velocity);
    void noteOff();
    bool isActive() const;
    int getNote() const { return currentNote; }
    int getAge() const { return age; }
    void incrementAge() { ++age; }

    void renderBlock(float* leftOut, float* rightOut, int numSamples);

    // Parameters (set from APVTS before each block by SynthEngine)
    float ampAttackMs = 5.0f;
    float ampDecayMs = 200.0f;
    float ampSustain = 0.8f;
    float ampReleaseMs = 150.0f;
    float mojoBlend = 0.5f;         // 0=analog, 1=digital
    float subLevel = 1.0f;          // linear gain
    int subOctOffset = -1;          // -2, -1, or 0
    float groupMix = 1.0f;          // scales G2, G3, G4

    // Filter parameters
    float filterCutoffHz = 2000.0f;
    float filterResonance = 0.2f;
    float filterKeyTrack = 0.5f;    // 0=static, 1=1:1 tracking
    float filterEnvDepth = 0.5f;    // bipolar: -1 to +1
    float filterEnvAttackMs = 1.0f;
    float filterEnvDecayMs = 300.0f;
    float filterDrive = 0.0f;       // derived from p_drive for filter internal saturation

    // Velocity/aftertouch (set per-block by SynthEngine)
    float channelAftertouch = 0.0f; // 0-1, mapped to cutoff boost

private:
    const WavetableBank* wavetableBank = nullptr;
    double sr = 44100.0;

    // Sub oscillator (index 0)
    Oscillator subOsc;

    // Triplet oscillators (indices 1-12)
    std::array<Oscillator, kNumGroups * kOscsPerGroup> tripletOscs;

    // 4 ladder filters — one per group
    std::array<LadderFilter, kNumGroups> filters;

    // MojoEngine — analog drift + soft-clip
    MojoEngine mojoEngine;

    // Envelopes
    Envelope ampEnvelope;
    Envelope filterEnvelope;

    // Panning tables [group][osc] → {L, R} gain
    struct PanGains { float left; float right; };
    std::array<std::array<PanGains, kOscsPerGroup>, kNumGroups> panTable;

    // Detune offsets in cents [group][osc]
    std::array<std::array<float, kOscsPerGroup>, kNumGroups> detuneTable;

    // Semitone offsets for the 3 oscillators in each group
    static constexpr std::array<int, kOscsPerGroup> kGroupSemitones = {0, 12, -12};

    int currentNote = -1;
    int age = 0;
    float velocityGain = 1.0f;
    float keyTrackOffset = 0.0f; // Hz offset from key tracking (computed at noteOn)

    // Voice-steal fade
    bool stealing = false;
    float stealFadeGain = 1.0f;
    float stealFadeRate = 0.0f;
    int pendingNote = -1;
    float pendingVelocity = 0.0f;

    void setupTuningTables();
    void applyNoteFrequencies(int midiNote);
    void computeKeyTrackOffset(int midiNote);
};

} // namespace xobese
