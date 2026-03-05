#include "VoiceAllocator.h"

namespace xobese {

void VoiceAllocator::prepare(double sampleRate, int maxBlockSize, const WavetableBank* bank)
{
    for (auto& v : voices)
        v.prepare(sampleRate, maxBlockSize, bank);
}

void VoiceAllocator::reset()
{
    for (auto& v : voices)
        v.reset();
}

void VoiceAllocator::noteOn(int midiNote, float velocity)
{
    // If the same note is already playing, retrigger that voice
    for (auto& v : voices) {
        if (v.isActive() && v.getNote() == midiNote) {
            v.noteOn(midiNote, velocity);
            return;
        }
    }

    Voice* voice = findFreeVoice();
    if (!voice)
        voice = stealOldestVoice();

    voice->noteOn(midiNote, velocity);
}

void VoiceAllocator::noteOff(int midiNote)
{
    for (auto& v : voices) {
        if (v.isActive() && v.getNote() == midiNote)
            v.noteOff();
    }
}

Voice* VoiceAllocator::findFreeVoice()
{
    for (auto& v : voices) {
        if (!v.isActive())
            return &v;
    }
    return nullptr;
}

Voice* VoiceAllocator::stealOldestVoice()
{
    Voice* oldest = &voices[0];
    for (auto& v : voices) {
        if (v.getAge() > oldest->getAge())
            oldest = &v;
    }
    return oldest;
}

} // namespace xobese
