#include "WavetableBank.h"
#include <algorithm>

namespace xobese {

static constexpr float kTwoPi = 2.0f * (float)M_PI;

WavetableBank::WavetableBank()
{
    // Allocate all tables
    for (int wf = 0; wf < kNumWaveforms; ++wf)
        for (int mip = 0; mip < kNumMipLevels; ++mip)
            tables[wf][mip].resize(kTableSize + 1); // +1 for interpolation wraparound

    generateTables();
}

void WavetableBank::generateTables()
{
    // Each mip level limits harmonics to prevent aliasing at that octave.
    // Mip 0 = lowest notes (most harmonics), mip 9 = highest notes (fewest).
    // At mip level m, max harmonics = tableSize/2 >> m
    for (int mip = 0; mip < kNumMipLevels; ++mip) {
        int maxHarmonics = std::max(1, (kTableSize / 2) >> mip);
        generateSine(mip, maxHarmonics);
        generateSaw(mip, maxHarmonics);
        generateSquare(mip, maxHarmonics);
    }
}

void WavetableBank::generateSine(int mipLevel, int /*maxHarmonics*/)
{
    auto& table = tables[static_cast<int>(Waveform::Sine)][mipLevel];
    for (int i = 0; i < kTableSize; ++i) {
        float phase = (float)i / (float)kTableSize;
        table[i] = std::sin(phase * kTwoPi);
    }
    table[kTableSize] = table[0]; // wraparound
}

void WavetableBank::generateSaw(int mipLevel, int maxHarmonics)
{
    auto& table = tables[static_cast<int>(Waveform::Saw)][mipLevel];
    std::fill(table.begin(), table.end(), 0.0f);

    // Additive synthesis: saw = sum of sin(n*x)/n for n=1..N
    for (int h = 1; h <= maxHarmonics; ++h) {
        float amplitude = 1.0f / (float)h;
        // Alternate sign: -1^(h+1) gives standard sawtooth orientation
        float sign = (h % 2 == 0) ? -1.0f : 1.0f;
        for (int i = 0; i < kTableSize; ++i) {
            float phase = (float)i / (float)kTableSize;
            table[i] += sign * amplitude * std::sin(phase * kTwoPi * (float)h);
        }
    }

    // Normalize to [-1, 1]
    float maxVal = 0.0f;
    for (int i = 0; i < kTableSize; ++i)
        maxVal = std::max(maxVal, std::abs(table[i]));
    if (maxVal > 0.0f) {
        float scale = 1.0f / maxVal;
        for (int i = 0; i < kTableSize; ++i)
            table[i] *= scale;
    }

    table[kTableSize] = table[0];
}

void WavetableBank::generateSquare(int mipLevel, int maxHarmonics)
{
    auto& table = tables[static_cast<int>(Waveform::Square)][mipLevel];
    std::fill(table.begin(), table.end(), 0.0f);

    // Additive synthesis: square = sum of sin((2n-1)*x)/(2n-1) for n=1..N
    for (int h = 1; h <= maxHarmonics; h += 2) {
        float amplitude = 1.0f / (float)h;
        for (int i = 0; i < kTableSize; ++i) {
            float phase = (float)i / (float)kTableSize;
            table[i] += amplitude * std::sin(phase * kTwoPi * (float)h);
        }
    }

    // Normalize
    float maxVal = 0.0f;
    for (int i = 0; i < kTableSize; ++i)
        maxVal = std::max(maxVal, std::abs(table[i]));
    if (maxVal > 0.0f) {
        float scale = 1.0f / maxVal;
        for (int i = 0; i < kTableSize; ++i)
            table[i] *= scale;
    }

    table[kTableSize] = table[0];
}

int WavetableBank::mipLevelForNote(int midiNote) const
{
    // Map MIDI 0-127 across 10 mip levels
    // Lower notes → lower mip level (more harmonics)
    int level = midiNote / 13; // ~13 notes per level
    return std::clamp(level, 0, kNumMipLevels - 1);
}

const float* WavetableBank::getTable(Waveform wf, int midiNote) const
{
    return tables[static_cast<int>(wf)][mipLevelForNote(midiNote)].data();
}

float WavetableBank::readSample(const float* table, float phase)
{
    // Cubic interpolation (Hermite)
    float pos = phase * (float)kTableSize;
    int idx0 = (int)pos;
    float frac = pos - (float)idx0;

    // Four sample points for cubic
    int idx_m1 = (idx0 - 1 + kTableSize) % kTableSize;
    int idx1 = idx0 + 1; // Safe because table has kTableSize+1 entries
    int idx2 = std::min(idx0 + 2, kTableSize);

    float y_m1 = table[idx_m1];
    float y0 = table[idx0];
    float y1 = table[idx1];
    float y2 = table[idx2];

    // Hermite interpolation
    float c0 = y0;
    float c1 = 0.5f * (y1 - y_m1);
    float c2 = y_m1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
    float c3 = 0.5f * (y2 - y_m1) + 1.5f * (y0 - y1);

    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

float WavetableBank::readMorphed(Waveform wfA, Waveform wfB, float morph,
                                  int midiNote, float phase) const
{
    float sampleA = readSample(getTable(wfA, midiNote), phase);
    float sampleB = readSample(getTable(wfB, midiNote), phase);
    return sampleA + morph * (sampleB - sampleA);
}

} // namespace xobese
