#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <map>

namespace xobese {

struct Preset {
    juce::String name;
    juce::String category;
    juce::String author = "XO_OX";

    // All parameter values stored by ID
    std::map<juce::String, float> parameters;

    // Metadata
    juce::String description;
    juce::String suggestedScale;
};

// Manages factory + user preset banks.
// Factory presets are embedded in code (no external files needed).
// User presets save to JSON in the plugin data directory.
class PresetManager {
public:
    PresetManager(juce::AudioProcessorValueTreeState& apvts);

    void loadFactoryPresets();
    int getNumPresets() const { return (int)allPresets.size(); }
    int getCurrentIndex() const { return currentIndex; }

    const Preset& getPreset(int index) const;
    const Preset& getCurrentPreset() const;

    void selectPreset(int index);
    void nextPreset();
    void prevPreset();

    // Apply current preset to APVTS
    void applyPreset(const Preset& preset);

    // Save/load user presets
    void saveUserPreset(const juce::String& name, const juce::String& category);
    void loadUserPresets();

    // Category browsing
    std::vector<juce::String> getCategories() const;
    std::vector<int> getPresetsInCategory(const juce::String& category) const;

    // State persistence (save/restore current preset index)
    int getState() const { return currentIndex; }
    void setState(int index) { selectPreset(index); }

private:
    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Preset> allPresets;
    int currentIndex = 0;

    Preset captureCurrentState(const juce::String& name, const juce::String& category) const;
    static juce::File getUserPresetDirectory();

    // Factory preset builders
    void addFactoryPreset(const juce::String& name, const juce::String& category,
                          const juce::String& desc,
                          std::initializer_list<std::pair<const char*, float>> params);
};

} // namespace xobese
