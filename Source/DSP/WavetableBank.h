#pragma once

#include <array>
#include <vector>
#include <cmath>

namespace xobese {

// Mip-mapped wavetable bank.
// Each waveform (Sine, Saw, Square) is pre-computed at multiple bandwidth-limited
// levels (one per octave) to suppress aliasing.
class WavetableBank {
public:
    static constexpr int kTableSize = 2048;
    static constexpr int kNumMipLevels = 10; // Covers MIDI notes 0-127 (~10 octaves)

    enum class Waveform { Sine = 0, Saw, Square, NumWaveforms };
    static constexpr int kNumWaveforms = static_cast<int>(Waveform::NumWaveforms);

    WavetableBank();

    // Get a pointer to the wavetable for a given waveform and MIDI note.
    // Selects the appropriate mip level based on pitch.
    const float* getTable(Waveform wf, int midiNote) const;

    // Read a sample from the wavetable with cubic interpolation.
    // phase is 0.0 to 1.0
    static float readSample(const float* table, float phase);

    // Read with morph between two waveforms (0.0 = wfA, 1.0 = wfB)
    float readMorphed(Waveform wfA, Waveform wfB, float morph,
                      int midiNote, float phase) const;

private:
    void generateTables();
    void generateSine(int mipLevel, int maxHarmonics);
    void generateSaw(int mipLevel, int maxHarmonics);
    void generateSquare(int mipLevel, int maxHarmonics);

    int mipLevelForNote(int midiNote) const;

    // Storage: [waveform][mipLevel][sample]
    std::array<std::array<std::vector<float>, kNumMipLevels>, kNumWaveforms> tables;
};

} // namespace xobese
