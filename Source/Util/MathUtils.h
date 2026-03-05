#pragma once

#include <cmath>
#include <algorithm>

namespace xobese {

inline float dbToGain(float dB) {
    return std::pow(10.0f, dB / 20.0f);
}

inline float gainToDb(float gain) {
    return (gain > 0.0f) ? 20.0f * std::log10(gain) : -100.0f;
}

inline float midiNoteToFreq(float note) {
    return 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f);
}

inline float freqToMidiNote(float freq) {
    return 69.0f + 12.0f * std::log2(freq / 440.0f);
}

inline float clamp01(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}

} // namespace xobese
