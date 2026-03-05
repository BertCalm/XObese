#pragma once

#include "Voice.h"
#include "WavetableBank.h"
#include <array>

namespace xobese {

static constexpr int kMaxVoices = 5;

class VoiceAllocator {
public:
    void prepare(double sampleRate, int maxBlockSize, const WavetableBank* bank);
    void reset();

    void noteOn(int midiNote, float velocity);
    void noteOff(int midiNote);

    std::array<Voice, kMaxVoices>& getVoices() { return voices; }

private:
    std::array<Voice, kMaxVoices> voices;
    Voice* findFreeVoice();
    Voice* stealOldestVoice();
};

} // namespace xobese
