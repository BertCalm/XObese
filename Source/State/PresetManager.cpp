#include "PresetManager.h"
#include <algorithm>

namespace xobese {

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& state)
    : apvts(state)
{
    loadFactoryPresets();
}

void PresetManager::addFactoryPreset(const juce::String& name, const juce::String& category,
                                      const juce::String& desc,
                                      std::initializer_list<std::pair<const char*, float>> params)
{
    Preset p;
    p.name = name;
    p.category = category;
    p.description = desc;
    p.author = "XO_OX";

    // Start with defaults from APVTS
    for (auto* param : apvts.processor.getParameters()) {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(param))
            p.parameters[rp->getParameterID()] = rp->getDefaultValue() * rp->getNormalisableRange().getRange().getLength() + rp->getNormalisableRange().start;
    }

    // Override with preset-specific values
    for (auto& [id, val] : params)
        p.parameters[juce::String(id)] = val;

    allPresets.push_back(std::move(p));
}

const Preset& PresetManager::getPreset(int index) const
{
    return allPresets[std::clamp(index, 0, (int)allPresets.size() - 1)];
}

const Preset& PresetManager::getCurrentPreset() const
{
    return getPreset(currentIndex);
}

void PresetManager::selectPreset(int index)
{
    currentIndex = std::clamp(index, 0, (int)allPresets.size() - 1);
    applyPreset(allPresets[currentIndex]);
}

void PresetManager::nextPreset()
{
    selectPreset((currentIndex + 1) % (int)allPresets.size());
}

void PresetManager::prevPreset()
{
    selectPreset((currentIndex - 1 + (int)allPresets.size()) % (int)allPresets.size());
}

void PresetManager::applyPreset(const Preset& preset)
{
    for (auto& [id, value] : preset.parameters) {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->getNormalisableRange().convertTo0to1(value));
    }
}

Preset PresetManager::captureCurrentState(const juce::String& name, const juce::String& category) const
{
    Preset p;
    p.name = name;
    p.category = category;
    p.author = "User";

    for (auto* param : apvts.processor.getParameters()) {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(param))
            p.parameters[rp->getParameterID()] = rp->getValue() * rp->getNormalisableRange().getRange().getLength() + rp->getNormalisableRange().start;
    }
    return p;
}

void PresetManager::saveUserPreset(const juce::String& name, const juce::String& category)
{
    auto preset = captureCurrentState(name, category);

    // Save as JSON
    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty("name", preset.name);
    obj->setProperty("category", preset.category);
    obj->setProperty("author", preset.author);

    juce::DynamicObject::Ptr params = new juce::DynamicObject();
    for (auto& [id, val] : preset.parameters)
        params->setProperty(id, val);
    obj->setProperty("parameters", juce::var(params.get()));

    auto json = juce::JSON::toString(juce::var(obj.get()));
    auto dir = getUserPresetDirectory();
    dir.createDirectory();
    auto file = dir.getChildFile(name.replaceCharacters(" /\\", "___") + ".json");
    file.replaceWithText(json);

    // Add to bank
    allPresets.push_back(std::move(preset));
}

void PresetManager::loadUserPresets()
{
    auto dir = getUserPresetDirectory();
    if (!dir.exists()) return;

    for (auto& file : dir.findChildFiles(juce::File::findFiles, false, "*.json")) {
        auto json = juce::JSON::parse(file.loadFileAsString());
        if (!json.isObject()) continue;

        Preset p;
        p.name = json.getProperty("name", "Untitled").toString();
        p.category = json.getProperty("category", "User").toString();
        p.author = json.getProperty("author", "User").toString();

        if (auto* params = json.getProperty("parameters", {}).getDynamicObject()) {
            for (auto& prop : params->getProperties())
                p.parameters[prop.name.toString()] = (float)prop.value;
        }

        allPresets.push_back(std::move(p));
    }
}

juce::File PresetManager::getUserPresetDirectory()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
               .getChildFile("XO_OX").getChildFile("XObese").getChildFile("Presets");
}

std::vector<juce::String> PresetManager::getCategories() const
{
    std::vector<juce::String> cats;
    for (auto& p : allPresets) {
        if (std::find(cats.begin(), cats.end(), p.category) == cats.end())
            cats.push_back(p.category);
    }
    return cats;
}

std::vector<int> PresetManager::getPresetsInCategory(const juce::String& category) const
{
    std::vector<int> indices;
    for (int i = 0; i < (int)allPresets.size(); ++i) {
        if (allPresets[i].category == category)
            indices.push_back(i);
    }
    return indices;
}

// ============================================================================
// FACTORY PRESET LIBRARY
// ============================================================================

void PresetManager::loadFactoryPresets()
{
    allPresets.clear();

    // Default values reference:
    // p_mojo: 0.5, p_sub_lvl: 0dB, p_sub_oct: 1 (=-1), p_grp_mix: 1.0
    // p_amp_a: 5, p_amp_d: 200, p_amp_s: 0.8, p_amp_r: 150
    // p_filt_cut: 2000, p_filt_res: 0.2, p_filt_ktrk: 0.5
    // p_filt_env_amt: 0.5, p_filt_env_a: 1, p_filt_env_d: 300
    // p_drive: 0.3, p_master_vol: -6
    // p_fx_crush_depth: 16, p_fx_crush_rate: 44100
    // p_fx_chorus_rate: 0.8, p_fx_chorus_depth: 0
    // p_fx_delay_time: 250, p_fx_delay_fb: 0.3, p_fx_delay_mix: 0
    // p_fx_reverb_size: 0.5, p_fx_reverb_mix: 0

    // ========================================================================
    // SLABS — Heavy bass, foundation weight
    // ========================================================================

    addFactoryPreset("CONCRETE", "SLABS", "Sub-dominant trap monster. Chest-pressure low end.",
        {{"p_mojo", 0.15f}, {"p_sub_lvl", 3.0f}, {"p_sub_oct", 0},  // -2 oct
         {"p_grp_mix", 0.35f}, {"p_filt_cut", 400.0f}, {"p_filt_res", 0.25f},
         {"p_filt_env_amt", 0.4f}, {"p_filt_env_d", 150.0f},
         {"p_drive", 0.55f}, {"p_amp_a", 1.0f}, {"p_amp_d", 300.0f},
         {"p_amp_s", 0.85f}, {"p_amp_r", 80.0f}});

    addFactoryPreset("VINYL DRIP", "SLABS", "Liquid lo-fi bass. Bwow filter. Tape warmth.",
        {{"p_mojo", 0.5f}, {"p_sub_lvl", 0.0f}, {"p_sub_oct", 1},
         {"p_filt_cut", 900.0f}, {"p_filt_res", 0.45f},
         {"p_filt_env_amt", 0.65f}, {"p_filt_env_d", 500.0f},
         {"p_drive", 0.2f}, {"p_amp_a", 3.0f}, {"p_amp_d", 600.0f},
         {"p_amp_s", 0.6f}, {"p_amp_r", 300.0f},
         {"p_fx_chorus_depth", 0.3f}, {"p_fx_chorus_rate", 0.5f}});

    addFactoryPreset("SLAB", "SLABS", "13-osc digital crusher. Maximum density.",
        {{"p_mojo", 0.95f}, {"p_sub_lvl", 2.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 1.0f}, {"p_filt_cut", 3500.0f}, {"p_filt_res", 0.1f},
         {"p_filt_env_amt", 0.7f}, {"p_filt_env_d", 80.0f},
         {"p_drive", 0.8f}, {"p_amp_a", 0.0f}, {"p_amp_d", 150.0f},
         {"p_amp_s", 1.0f}, {"p_amp_r", 30.0f}});

    addFactoryPreset("EARTHQUAKE", "SLABS", "Seismic sub pressure. Feels before it sounds.",
        {{"p_mojo", 0.1f}, {"p_sub_lvl", 6.0f}, {"p_sub_oct", 0},
         {"p_grp_mix", 0.2f}, {"p_filt_cut", 250.0f}, {"p_filt_res", 0.15f},
         {"p_filt_env_amt", 0.2f}, {"p_filt_env_d", 400.0f},
         {"p_drive", 0.65f}, {"p_amp_a", 2.0f}, {"p_amp_s", 0.9f},
         {"p_amp_r", 200.0f}});

    addFactoryPreset("MOLASSES", "SLABS", "Thick sticky analog ooze. Slow and heavy.",
        {{"p_mojo", 0.08f}, {"p_sub_lvl", 4.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 0.7f}, {"p_filt_cut", 600.0f}, {"p_filt_res", 0.35f},
         {"p_filt_env_amt", 0.5f}, {"p_filt_env_d", 800.0f},
         {"p_drive", 0.45f}, {"p_amp_a", 8.0f}, {"p_amp_d", 500.0f},
         {"p_amp_s", 0.75f}, {"p_amp_r", 400.0f}});

    addFactoryPreset("DEBT COLLECTOR", "SLABS", "Menacing mid-bass growl. Aggressive and dark.",
        {{"p_mojo", 0.3f}, {"p_sub_lvl", 1.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 0.85f}, {"p_filt_cut", 1200.0f}, {"p_filt_res", 0.55f},
         {"p_filt_env_amt", 0.75f}, {"p_filt_env_d", 120.0f},
         {"p_drive", 0.7f}, {"p_amp_a", 0.0f}, {"p_amp_d", 200.0f},
         {"p_amp_s", 0.7f}, {"p_amp_r", 60.0f}});

    addFactoryPreset("BLACK ICE", "SLABS", "Clean digital sub with razor precision.",
        {{"p_mojo", 0.9f}, {"p_sub_lvl", 5.0f}, {"p_sub_oct", 0},
         {"p_grp_mix", 0.4f}, {"p_filt_cut", 500.0f}, {"p_filt_res", 0.08f},
         {"p_drive", 0.15f}, {"p_amp_a", 0.0f}, {"p_amp_s", 0.95f},
         {"p_amp_r", 40.0f}});

    // ========================================================================
    // NEON — Leads that cut
    // ========================================================================

    addFactoryPreset("NEON TONGUE", "NEON", "Synthwave supersaw lead. Cascading delays.",
        {{"p_mojo", 0.85f}, {"p_grp_mix", 1.0f}, {"p_sub_lvl", -100.0f},
         {"p_filt_cut", 6000.0f}, {"p_filt_res", 0.4f}, {"p_filt_ktrk", 0.8f},
         {"p_filt_env_amt", 0.25f}, {"p_filt_env_d", 100.0f},
         {"p_drive", 0.2f}, {"p_amp_a", 2.0f}, {"p_amp_s", 0.85f},
         {"p_amp_r", 250.0f},
         {"p_fx_delay_time", 188.0f}, {"p_fx_delay_fb", 0.45f}, {"p_fx_delay_mix", 0.3f}});

    addFactoryPreset("GRAFFITI SOLO", "NEON", "Raw overdriven lead. Lo-fi spray paint.",
        {{"p_mojo", 0.18f}, {"p_sub_lvl", -100.0f},
         {"p_grp_mix", 0.6f}, {"p_filt_cut", 1500.0f}, {"p_filt_res", 0.75f},
         {"p_filt_env_amt", 0.8f}, {"p_filt_env_d", 200.0f},
         {"p_drive", 0.75f}, {"p_amp_a", 0.0f}, {"p_amp_s", 1.0f},
         {"p_amp_r", 50.0f},
         {"p_fx_crush_depth", 9.0f}, {"p_fx_crush_rate", 18000.0f}});

    addFactoryPreset("FEVER DREAM", "NEON", "Detuned unison lead. Wide and shimmering.",
        {{"p_mojo", 0.7f}, {"p_grp_mix", 1.0f}, {"p_sub_lvl", -100.0f},
         {"p_filt_cut", 4500.0f}, {"p_filt_res", 0.3f}, {"p_filt_ktrk", 0.7f},
         {"p_filt_env_amt", 0.35f}, {"p_filt_env_d", 180.0f},
         {"p_drive", 0.3f}, {"p_amp_a", 5.0f}, {"p_amp_s", 0.9f},
         {"p_amp_r", 400.0f},
         {"p_fx_chorus_depth", 0.5f}, {"p_fx_chorus_rate", 0.6f}});

    addFactoryPreset("HOT TAKE", "NEON", "Bright aggressive mono lead. Arguments in E minor.",
        {{"p_mojo", 0.6f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.5f},
         {"p_filt_cut", 8000.0f}, {"p_filt_res", 0.5f}, {"p_filt_ktrk", 0.9f},
         {"p_filt_env_amt", 0.6f}, {"p_filt_env_d", 60.0f},
         {"p_drive", 0.55f}, {"p_amp_a", 0.0f}, {"p_amp_s", 0.8f},
         {"p_amp_r", 80.0f}});

    addFactoryPreset("DOPAMINE", "NEON", "Euphoric trance lead. Built for the drop.",
        {{"p_mojo", 0.8f}, {"p_grp_mix", 1.0f}, {"p_sub_lvl", -20.0f},
         {"p_filt_cut", 5000.0f}, {"p_filt_res", 0.35f}, {"p_filt_ktrk", 0.6f},
         {"p_filt_env_amt", 0.45f}, {"p_filt_env_d", 250.0f},
         {"p_drive", 0.35f}, {"p_amp_a", 3.0f}, {"p_amp_s", 0.9f},
         {"p_amp_r", 350.0f},
         {"p_fx_delay_time", 375.0f}, {"p_fx_delay_fb", 0.35f}, {"p_fx_delay_mix", 0.2f},
         {"p_fx_reverb_size", 0.4f}, {"p_fx_reverb_mix", 0.15f}});

    addFactoryPreset("SCALPEL", "NEON", "Razor-thin digital lead. Surgical precision.",
        {{"p_mojo", 1.0f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.3f},
         {"p_filt_cut", 12000.0f}, {"p_filt_res", 0.6f}, {"p_filt_ktrk", 1.0f},
         {"p_drive", 0.1f}, {"p_amp_a", 0.0f}, {"p_amp_s", 0.9f},
         {"p_amp_r", 40.0f}});

    // ========================================================================
    // CLOUDS — Pads and atmospheres
    // ========================================================================

    addFactoryPreset("TAKASHI FOG", "CLOUDS", "Murakami flower field. Dreamy ambient cloud.",
        {{"p_mojo", 0.5f}, {"p_sub_lvl", -6.0f}, {"p_grp_mix", 1.0f},
         {"p_filt_cut", 800.0f}, {"p_filt_res", 0.12f},
         {"p_filt_env_amt", 0.15f}, {"p_filt_env_a", 800.0f}, {"p_filt_env_d", 2000.0f},
         {"p_drive", 0.08f},
         {"p_amp_a", 1500.0f}, {"p_amp_d", 0.0f}, {"p_amp_s", 1.0f}, {"p_amp_r", 3000.0f},
         {"p_fx_reverb_size", 0.9f}, {"p_fx_reverb_mix", 0.7f},
         {"p_fx_chorus_depth", 0.25f}, {"p_fx_chorus_rate", 0.3f}});

    addFactoryPreset("PHANTOM GALLERY", "CLOUDS", "Ghostly resonant whistle. Hollow and haunted.",
        {{"p_mojo", 0.8f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 1.0f},
         {"p_filt_cut", 500.0f}, {"p_filt_res", 0.8f}, {"p_filt_ktrk", 0.6f},
         {"p_filt_env_amt", -0.2f}, {"p_filt_env_d", 1500.0f},
         {"p_drive", 0.05f},
         {"p_amp_a", 1000.0f}, {"p_amp_s", 1.0f}, {"p_amp_r", 2000.0f},
         {"p_fx_chorus_depth", 0.4f}, {"p_fx_chorus_rate", 0.4f},
         {"p_fx_reverb_size", 0.7f}, {"p_fx_reverb_mix", 0.45f}});

    addFactoryPreset("SCREENPRINT", "CLOUDS", "Delay-as-rhythm ambient tool. Play staccato.",
        {{"p_mojo", 0.05f}, {"p_sub_lvl", -12.0f}, {"p_grp_mix", 0.6f},
         {"p_filt_cut", 1500.0f}, {"p_filt_res", 0.15f},
         {"p_filt_env_amt", 0.3f}, {"p_filt_env_d", 400.0f},
         {"p_drive", 0.1f},
         {"p_amp_a", 100.0f}, {"p_amp_d", 400.0f}, {"p_amp_s", 0.5f}, {"p_amp_r", 300.0f},
         {"p_fx_delay_time", 375.0f}, {"p_fx_delay_fb", 0.7f}, {"p_fx_delay_mix", 0.55f},
         {"p_fx_reverb_size", 0.5f}, {"p_fx_reverb_mix", 0.35f}});

    addFactoryPreset("HEAT DEATH", "CLOUDS", "Infinite decay pad. The universe ending slowly.",
        {{"p_mojo", 0.4f}, {"p_sub_lvl", -8.0f}, {"p_grp_mix", 1.0f},
         {"p_filt_cut", 1200.0f}, {"p_filt_res", 0.2f},
         {"p_filt_env_amt", 0.1f}, {"p_filt_env_a", 2000.0f}, {"p_filt_env_d", 3000.0f},
         {"p_drive", 0.12f},
         {"p_amp_a", 3000.0f}, {"p_amp_s", 1.0f}, {"p_amp_r", 5000.0f},
         {"p_fx_reverb_size", 1.0f}, {"p_fx_reverb_mix", 0.8f}});

    addFactoryPreset("POLAROID", "CLOUDS", "Warm faded texture. Nostalgia in waveform.",
        {{"p_mojo", 0.2f}, {"p_sub_lvl", -4.0f}, {"p_grp_mix", 0.8f},
         {"p_filt_cut", 1800.0f}, {"p_filt_res", 0.25f},
         {"p_filt_env_amt", 0.2f}, {"p_filt_env_d", 600.0f},
         {"p_drive", 0.2f},
         {"p_amp_a", 800.0f}, {"p_amp_s", 0.85f}, {"p_amp_r", 2000.0f},
         {"p_fx_chorus_depth", 0.35f}, {"p_fx_chorus_rate", 0.5f},
         {"p_fx_reverb_size", 0.6f}, {"p_fx_reverb_mix", 0.4f}});

    addFactoryPreset("DEEP FAKE", "CLOUDS", "Digital shimmer pad. Uncanny valley beauty.",
        {{"p_mojo", 0.9f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 1.0f},
         {"p_filt_cut", 3000.0f}, {"p_filt_res", 0.45f}, {"p_filt_ktrk", 0.7f},
         {"p_filt_env_amt", 0.3f}, {"p_filt_env_d", 1200.0f},
         {"p_drive", 0.05f},
         {"p_amp_a", 600.0f}, {"p_amp_s", 1.0f}, {"p_amp_r", 2500.0f},
         {"p_fx_chorus_depth", 0.5f}, {"p_fx_chorus_rate", 0.2f},
         {"p_fx_reverb_size", 0.8f}, {"p_fx_reverb_mix", 0.55f}});

    addFactoryPreset("LAST VOICEMAIL", "CLOUDS", "Lo-fi filtered haze. Words you never said.",
        {{"p_mojo", 0.3f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.7f},
         {"p_filt_cut", 700.0f}, {"p_filt_res", 0.4f},
         {"p_filt_env_amt", 0.15f}, {"p_filt_env_d", 800.0f},
         {"p_drive", 0.25f},
         {"p_amp_a", 500.0f}, {"p_amp_s", 0.9f}, {"p_amp_r", 3000.0f},
         {"p_fx_crush_depth", 12.0f}, {"p_fx_crush_rate", 22000.0f},
         {"p_fx_reverb_size", 0.75f}, {"p_fx_reverb_mix", 0.5f}});

    // ========================================================================
    // ACID — Squelch and resonance
    // ========================================================================

    addFactoryPreset("ACID COMPANION", "ACID", "Stadium-scale 303. Impolite acid bass.",
        {{"p_mojo", 0.85f}, {"p_sub_lvl", 0.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 0.6f}, {"p_filt_cut", 300.0f}, {"p_filt_res", 0.85f},
         {"p_filt_ktrk", 0.8f},
         {"p_filt_env_amt", 0.95f}, {"p_filt_env_d", 120.0f},
         {"p_drive", 0.5f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 250.0f}, {"p_amp_s", 0.55f}, {"p_amp_r", 30.0f}});

    addFactoryPreset("MELTED PLASTIC", "ACID", "Drifting dub-acid. 303 on a hot dashboard.",
        {{"p_mojo", 0.0f}, {"p_sub_lvl", 3.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 1.0f}, {"p_filt_cut", 1000.0f}, {"p_filt_res", 0.65f},
         {"p_filt_ktrk", 0.2f},
         {"p_filt_env_amt", 0.7f}, {"p_filt_env_d", 700.0f},
         {"p_drive", 0.4f},
         {"p_amp_a", 2.0f}, {"p_amp_d", 800.0f}, {"p_amp_s", 0.5f}, {"p_amp_r", 200.0f},
         {"p_fx_delay_time", 375.0f}, {"p_fx_delay_fb", 0.4f}, {"p_fx_delay_mix", 0.3f},
         {"p_fx_reverb_size", 0.3f}, {"p_fx_reverb_mix", 0.15f}});

    addFactoryPreset("TEETH", "ACID", "Industrial snap. Bitcrushed acid for dark rooms.",
        {{"p_mojo", 0.8f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.6f},
         {"p_filt_cut", 700.0f}, {"p_filt_res", 0.78f}, {"p_filt_ktrk", 0.5f},
         {"p_filt_env_amt", 0.85f}, {"p_filt_env_d", 50.0f},
         {"p_drive", 0.7f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 180.0f}, {"p_amp_s", 0.8f}, {"p_amp_r", 20.0f},
         {"p_fx_crush_depth", 10.0f}, {"p_fx_crush_rate", 24000.0f}});

    addFactoryPreset("STOMACH ACID", "ACID", "Gurgling low acid. Digestive-tract techno.",
        {{"p_mojo", 0.25f}, {"p_sub_lvl", 2.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 0.5f}, {"p_filt_cut", 450.0f}, {"p_filt_res", 0.7f},
         {"p_filt_env_amt", 0.6f}, {"p_filt_env_d", 350.0f},
         {"p_drive", 0.6f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 300.0f}, {"p_amp_s", 0.6f}, {"p_amp_r", 50.0f}});

    addFactoryPreset("BATTERY LEAK", "ACID", "Corroded digital acid. Unstable and buzzing.",
        {{"p_mojo", 0.92f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.8f},
         {"p_filt_cut", 550.0f}, {"p_filt_res", 0.82f}, {"p_filt_ktrk", 0.6f},
         {"p_filt_env_amt", 0.9f}, {"p_filt_env_d", 90.0f},
         {"p_drive", 0.65f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 200.0f}, {"p_amp_s", 0.65f}, {"p_amp_r", 25.0f},
         {"p_fx_crush_depth", 11.0f}, {"p_fx_crush_rate", 30000.0f}});

    addFactoryPreset("DRAIN CLEANER", "ACID", "Harsh resonant acid. Eats through speakers.",
        {{"p_mojo", 0.5f}, {"p_sub_lvl", -8.0f}, {"p_grp_mix", 0.7f},
         {"p_filt_cut", 200.0f}, {"p_filt_res", 0.92f}, {"p_filt_ktrk", 0.9f},
         {"p_filt_env_amt", 1.0f}, {"p_filt_env_d", 80.0f},
         {"p_drive", 0.8f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 150.0f}, {"p_amp_s", 0.7f}, {"p_amp_r", 15.0f}});

    // ========================================================================
    // WEIRD SHELF — Experimental / sound design
    // ========================================================================

    addFactoryPreset("SIGNAL LOSS", "WEIRD SHELF", "Disintegrating noise texture. Controlled chaos.",
        {{"p_mojo", 1.0f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 1.0f},
         {"p_filt_cut", 4000.0f}, {"p_filt_res", 0.1f},
         {"p_drive", 0.4f},
         {"p_amp_a", 200.0f}, {"p_amp_s", 1.0f}, {"p_amp_r", 800.0f},
         {"p_fx_crush_depth", 4.0f}, {"p_fx_crush_rate", 4000.0f},
         {"p_fx_reverb_size", 0.85f}, {"p_fx_reverb_mix", 0.65f}});

    addFactoryPreset("WRONG NUMBER", "WEIRD SHELF", "Glitch percussion. Metallic Karplus-Strong.",
        {{"p_mojo", 0.5f}, {"p_sub_lvl", -12.0f}, {"p_grp_mix", 0.6f},
         {"p_filt_cut", 6000.0f}, {"p_filt_res", 0.4f},
         {"p_filt_env_amt", 0.5f}, {"p_filt_env_d", 30.0f},
         {"p_drive", 0.4f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 40.0f}, {"p_amp_s", 0.0f}, {"p_amp_r", 10.0f},
         {"p_fx_delay_time", 50.0f}, {"p_fx_delay_fb", 0.8f}, {"p_fx_delay_mix", 0.7f},
         {"p_fx_reverb_size", 0.3f}, {"p_fx_reverb_mix", 0.2f}});

    addFactoryPreset("SLEEP PARALYSIS", "WEIRD SHELF", "Dark drone with shifting harmonics.",
        {{"p_mojo", 0.35f}, {"p_sub_lvl", 0.0f}, {"p_grp_mix", 1.0f},
         {"p_filt_cut", 600.0f}, {"p_filt_res", 0.6f},
         {"p_filt_env_amt", 0.1f}, {"p_filt_env_a", 3000.0f}, {"p_filt_env_d", 4000.0f},
         {"p_drive", 0.3f},
         {"p_amp_a", 2000.0f}, {"p_amp_s", 1.0f}, {"p_amp_r", 4000.0f},
         {"p_fx_reverb_size", 0.95f}, {"p_fx_reverb_mix", 0.6f}});

    addFactoryPreset("BUGGED PHONE", "WEIRD SHELF", "Aliased digital artifacts. NSA aesthetic.",
        {{"p_mojo", 1.0f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.4f},
         {"p_filt_cut", 2500.0f}, {"p_filt_res", 0.55f},
         {"p_drive", 0.5f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 100.0f}, {"p_amp_s", 0.7f}, {"p_amp_r", 60.0f},
         {"p_fx_crush_depth", 6.0f}, {"p_fx_crush_rate", 8000.0f},
         {"p_fx_delay_time", 80.0f}, {"p_fx_delay_fb", 0.6f}, {"p_fx_delay_mix", 0.4f}});

    addFactoryPreset("CURSED OBJECT", "WEIRD SHELF", "Haunted texture. Something is very wrong.",
        {{"p_mojo", 0.6f}, {"p_sub_lvl", -6.0f}, {"p_grp_mix", 0.9f},
         {"p_filt_cut", 900.0f}, {"p_filt_res", 0.7f},
         {"p_filt_env_amt", -0.5f}, {"p_filt_env_d", 1000.0f},
         {"p_drive", 0.55f},
         {"p_amp_a", 300.0f}, {"p_amp_s", 0.8f}, {"p_amp_r", 1500.0f},
         {"p_fx_crush_depth", 8.0f}, {"p_fx_crush_rate", 12000.0f},
         {"p_fx_reverb_size", 0.7f}, {"p_fx_reverb_mix", 0.5f}});

    addFactoryPreset("RENDER ERROR", "WEIRD SHELF", "Glitched wavetable stutter. GPU artifact.",
        {{"p_mojo", 0.95f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.5f},
         {"p_filt_cut", 7000.0f}, {"p_filt_res", 0.3f},
         {"p_filt_env_amt", 0.8f}, {"p_filt_env_d", 20.0f},
         {"p_drive", 0.45f},
         {"p_amp_a", 0.0f}, {"p_amp_d", 25.0f}, {"p_amp_s", 0.0f}, {"p_amp_r", 5.0f},
         {"p_fx_delay_time", 30.0f}, {"p_fx_delay_fb", 0.85f}, {"p_fx_delay_mix", 0.6f}});

    // ========================================================================
    // IVORY — Keys and playable tones
    // ========================================================================

    addFactoryPreset("FLOWER POWER", "IVORY", "Rhodes warmth. Chord progression starter.",
        {{"p_mojo", 0.2f}, {"p_sub_lvl", -3.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 0.55f}, {"p_filt_cut", 2000.0f}, {"p_filt_res", 0.15f},
         {"p_filt_ktrk", 0.8f},
         {"p_filt_env_amt", 0.35f}, {"p_filt_env_d", 300.0f},
         {"p_drive", 0.1f},
         {"p_amp_a", 3.0f}, {"p_amp_d", 400.0f}, {"p_amp_s", 0.6f}, {"p_amp_r", 250.0f},
         {"p_fx_chorus_depth", 0.3f}, {"p_fx_chorus_rate", 0.6f},
         {"p_fx_reverb_size", 0.35f}, {"p_fx_reverb_mix", 0.2f}});

    addFactoryPreset("SUNDAY ORGAN", "IVORY", "Full drawbar stack. All stops pulled.",
        {{"p_mojo", 1.0f}, {"p_sub_lvl", 2.0f}, {"p_sub_oct", 2},
         {"p_grp_mix", 1.0f}, {"p_filt_cut", 18000.0f}, {"p_filt_res", 0.0f},
         {"p_filt_ktrk", 1.0f},
         {"p_filt_env_amt", 0.0f}, {"p_drive", 0.25f},
         {"p_amp_a", 0.0f}, {"p_amp_s", 1.0f}, {"p_amp_r", 20.0f},
         {"p_fx_chorus_depth", 0.4f}, {"p_fx_chorus_rate", 1.5f},
         {"p_fx_reverb_size", 0.45f}, {"p_fx_reverb_mix", 0.25f}});

    addFactoryPreset("NIGHT SCHOOL", "IVORY", "Dark mellow keys. Late-night jazz chords.",
        {{"p_mojo", 0.25f}, {"p_sub_lvl", -6.0f}, {"p_grp_mix", 0.45f},
         {"p_filt_cut", 1400.0f}, {"p_filt_res", 0.2f}, {"p_filt_ktrk", 0.6f},
         {"p_filt_env_amt", 0.25f}, {"p_filt_env_d", 400.0f},
         {"p_drive", 0.15f},
         {"p_amp_a", 5.0f}, {"p_amp_d", 500.0f}, {"p_amp_s", 0.55f}, {"p_amp_r", 350.0f},
         {"p_fx_reverb_size", 0.4f}, {"p_fx_reverb_mix", 0.25f}});

    addFactoryPreset("GLASS PIANO", "IVORY", "Crystalline digital keys. Clean and delicate.",
        {{"p_mojo", 0.9f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.4f},
         {"p_filt_cut", 5000.0f}, {"p_filt_res", 0.3f}, {"p_filt_ktrk", 0.9f},
         {"p_filt_env_amt", 0.4f}, {"p_filt_env_d", 200.0f},
         {"p_drive", 0.0f},
         {"p_amp_a", 2.0f}, {"p_amp_d", 600.0f}, {"p_amp_s", 0.4f}, {"p_amp_r", 500.0f},
         {"p_fx_reverb_size", 0.55f}, {"p_fx_reverb_mix", 0.35f}});

    addFactoryPreset("VELVET HAMMER", "IVORY", "Soft attack, heavy body. Plush and powerful.",
        {{"p_mojo", 0.35f}, {"p_sub_lvl", 0.0f}, {"p_grp_mix", 0.7f},
         {"p_filt_cut", 1800.0f}, {"p_filt_res", 0.18f}, {"p_filt_ktrk", 0.7f},
         {"p_filt_env_amt", 0.5f}, {"p_filt_env_d", 350.0f},
         {"p_drive", 0.2f},
         {"p_amp_a", 15.0f}, {"p_amp_d", 450.0f}, {"p_amp_s", 0.65f}, {"p_amp_r", 300.0f},
         {"p_fx_chorus_depth", 0.2f}, {"p_fx_chorus_rate", 0.7f},
         {"p_fx_reverb_size", 0.3f}, {"p_fx_reverb_mix", 0.2f}});

    // ========================================================================
    // SAUCE — Thick textures, layering, production tools
    // ========================================================================

    addFactoryPreset("SECRET SAUCE", "SAUCE", "The preset you put under everything. Glue.",
        {{"p_mojo", 0.4f}, {"p_sub_lvl", 0.0f}, {"p_grp_mix", 0.7f},
         {"p_filt_cut", 1500.0f}, {"p_filt_res", 0.2f},
         {"p_filt_env_amt", 0.2f}, {"p_filt_env_d", 500.0f},
         {"p_drive", 0.2f},
         {"p_amp_a", 50.0f}, {"p_amp_s", 0.75f}, {"p_amp_r", 400.0f},
         {"p_fx_chorus_depth", 0.25f}, {"p_fx_reverb_size", 0.4f}, {"p_fx_reverb_mix", 0.2f}});

    addFactoryPreset("TRUFFLE BUTTER", "SAUCE", "Rich layered warmth. Expensive sounding.",
        {{"p_mojo", 0.15f}, {"p_sub_lvl", -4.0f}, {"p_grp_mix", 0.85f},
         {"p_filt_cut", 2200.0f}, {"p_filt_res", 0.22f},
         {"p_filt_env_amt", 0.3f}, {"p_filt_env_d", 600.0f},
         {"p_drive", 0.3f},
         {"p_amp_a", 30.0f}, {"p_amp_s", 0.8f}, {"p_amp_r", 500.0f},
         {"p_fx_chorus_depth", 0.35f}, {"p_fx_chorus_rate", 0.4f},
         {"p_fx_reverb_size", 0.5f}, {"p_fx_reverb_mix", 0.3f}});

    addFactoryPreset("UMAMI", "SAUCE", "Fifth taste. Savory depth that fills the spectrum.",
        {{"p_mojo", 0.45f}, {"p_sub_lvl", 2.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 1.0f}, {"p_filt_cut", 1800.0f}, {"p_filt_res", 0.3f},
         {"p_filt_env_amt", 0.25f}, {"p_filt_env_d", 800.0f},
         {"p_drive", 0.35f},
         {"p_amp_a", 80.0f}, {"p_amp_s", 0.85f}, {"p_amp_r", 600.0f},
         {"p_fx_reverb_size", 0.55f}, {"p_fx_reverb_mix", 0.3f}});

    addFactoryPreset("MSG", "SAUCE", "Flavor enhancer. Makes everything better under it.",
        {{"p_mojo", 0.55f}, {"p_sub_lvl", -2.0f}, {"p_grp_mix", 0.6f},
         {"p_filt_cut", 2500.0f}, {"p_filt_res", 0.15f},
         {"p_drive", 0.15f},
         {"p_amp_a", 20.0f}, {"p_amp_s", 0.7f}, {"p_amp_r", 350.0f},
         {"p_fx_chorus_depth", 0.2f}});

    addFactoryPreset("REDUCED", "SAUCE", "Concentrated essence. Less is more, but heavier.",
        {{"p_mojo", 0.3f}, {"p_sub_lvl", 4.0f}, {"p_sub_oct", 1},
         {"p_grp_mix", 0.45f}, {"p_filt_cut", 1000.0f}, {"p_filt_res", 0.35f},
         {"p_filt_env_amt", 0.4f}, {"p_filt_env_d", 400.0f},
         {"p_drive", 0.5f},
         {"p_amp_a", 10.0f}, {"p_amp_s", 0.8f}, {"p_amp_r", 250.0f}});

    // ========================================================================
    // AFTER HOURS — Dark, late-night, introspective
    // ========================================================================

    addFactoryPreset("3AM THOUGHT", "AFTER HOURS", "The sound of staring at the ceiling.",
        {{"p_mojo", 0.3f}, {"p_sub_lvl", -8.0f}, {"p_grp_mix", 0.5f},
         {"p_filt_cut", 900.0f}, {"p_filt_res", 0.3f},
         {"p_filt_env_amt", 0.1f}, {"p_filt_env_d", 1500.0f},
         {"p_drive", 0.1f},
         {"p_amp_a", 400.0f}, {"p_amp_s", 0.8f}, {"p_amp_r", 2000.0f},
         {"p_fx_delay_time", 500.0f}, {"p_fx_delay_fb", 0.5f}, {"p_fx_delay_mix", 0.35f},
         {"p_fx_reverb_size", 0.7f}, {"p_fx_reverb_mix", 0.45f}});

    addFactoryPreset("NEON RAIN", "AFTER HOURS", "City lights through wet glass. Bladerunner vibes.",
        {{"p_mojo", 0.65f}, {"p_sub_lvl", -6.0f}, {"p_grp_mix", 0.75f},
         {"p_filt_cut", 2000.0f}, {"p_filt_res", 0.4f}, {"p_filt_ktrk", 0.5f},
         {"p_filt_env_amt", 0.35f}, {"p_filt_env_d", 600.0f},
         {"p_drive", 0.15f},
         {"p_amp_a", 100.0f}, {"p_amp_s", 0.7f}, {"p_amp_r", 800.0f},
         {"p_fx_delay_time", 333.0f}, {"p_fx_delay_fb", 0.45f}, {"p_fx_delay_mix", 0.3f},
         {"p_fx_reverb_size", 0.6f}, {"p_fx_reverb_mix", 0.4f}});

    addFactoryPreset("EMPTY PARKING LOT", "AFTER HOURS", "Reverb so big it has an address.",
        {{"p_mojo", 0.4f}, {"p_sub_lvl", -10.0f}, {"p_grp_mix", 0.6f},
         {"p_filt_cut", 1100.0f}, {"p_filt_res", 0.25f},
         {"p_drive", 0.08f},
         {"p_amp_a", 200.0f}, {"p_amp_s", 0.85f}, {"p_amp_r", 3000.0f},
         {"p_fx_reverb_size", 0.95f}, {"p_fx_reverb_mix", 0.7f}});

    addFactoryPreset("GHOST WIFI", "AFTER HOURS", "Distant digital signals fading in and out.",
        {{"p_mojo", 0.75f}, {"p_sub_lvl", -100.0f}, {"p_grp_mix", 0.45f},
         {"p_filt_cut", 1600.0f}, {"p_filt_res", 0.5f},
         {"p_filt_env_amt", 0.2f}, {"p_filt_env_d", 1000.0f},
         {"p_drive", 0.2f},
         {"p_amp_a", 300.0f}, {"p_amp_s", 0.6f}, {"p_amp_r", 1500.0f},
         {"p_fx_crush_depth", 13.0f}, {"p_fx_crush_rate", 28000.0f},
         {"p_fx_delay_time", 450.0f}, {"p_fx_delay_fb", 0.55f}, {"p_fx_delay_mix", 0.25f},
         {"p_fx_reverb_size", 0.65f}, {"p_fx_reverb_mix", 0.4f}});

    addFactoryPreset("CLOSING TIME", "AFTER HOURS", "Last song energy. Warm and final.",
        {{"p_mojo", 0.15f}, {"p_sub_lvl", 0.0f}, {"p_grp_mix", 0.65f},
         {"p_filt_cut", 1400.0f}, {"p_filt_res", 0.2f},
         {"p_filt_env_amt", 0.15f}, {"p_filt_env_d", 700.0f},
         {"p_drive", 0.18f},
         {"p_amp_a", 150.0f}, {"p_amp_s", 0.75f}, {"p_amp_r", 1200.0f},
         {"p_fx_chorus_depth", 0.3f}, {"p_fx_chorus_rate", 0.4f},
         {"p_fx_reverb_size", 0.5f}, {"p_fx_reverb_mix", 0.35f}});

    // ========================================================================
    // INIT — Starting points
    // ========================================================================

    addFactoryPreset("INIT", "INIT", "Blank canvas. Default everything.",
        {});

    addFactoryPreset("INIT ANALOG", "INIT", "Clean analog starting point. Warm and simple.",
        {{"p_mojo", 0.0f}, {"p_drive", 0.0f}});

    addFactoryPreset("INIT DIGITAL", "INIT", "Clean digital starting point. Precise and bright.",
        {{"p_mojo", 1.0f}, {"p_drive", 0.0f},
         {"p_filt_cut", 8000.0f}, {"p_filt_res", 0.0f}});

    addFactoryPreset("INIT FAT", "INIT", "All oscillators blazing. Shape from here.",
        {{"p_grp_mix", 1.0f}, {"p_sub_lvl", 3.0f}, {"p_drive", 0.3f}});

    // Load user presets on top
    loadUserPresets();
}

} // namespace xobese
