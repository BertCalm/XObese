#include "ParameterLayout.h"

namespace xobese {

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    // --- 3.1 Oscillator & Mix ---
    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_mojo", 1}, "Mojo Blend",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_sub_lvl", 1}, "Sub Level",
        NormalisableRange<float>(-100.0f, 6.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<AudioParameterChoice>(
        ParameterID{"p_sub_oct", 1}, "Sub Octave",
        StringArray{"-2", "-1", "0"}, 1));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_grp_mix", 1}, "Triplet Group Mix",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));

    // --- 3.2 Amplitude Envelope ---
    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_amp_a", 1}, "Amp Attack",
        NormalisableRange<float>(0.0f, 5000.0f, 1.0f, 0.3f), 5.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_amp_d", 1}, "Amp Decay",
        NormalisableRange<float>(0.0f, 5000.0f, 1.0f, 0.3f), 200.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_amp_s", 1}, "Amp Sustain",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.8f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_amp_r", 1}, "Amp Release",
        NormalisableRange<float>(0.0f, 10000.0f, 1.0f, 0.3f), 150.0f));

    // --- 3.3 Filter ---
    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_filt_cut", 1}, "Master Cutoff",
        NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f), 2000.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_filt_res", 1}, "Master Resonance",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.2f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_filt_ktrk", 1}, "Filter Key Track",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_filt_env_amt", 1}, "Filter Env Depth",
        NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_filt_env_a", 1}, "Filter Env Attack",
        NormalisableRange<float>(0.0f, 5000.0f, 1.0f, 0.3f), 1.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_filt_env_d", 1}, "Filter Env Decay",
        NormalisableRange<float>(0.0f, 5000.0f, 1.0f, 0.3f), 300.0f));

    // --- 3.4 Saturation & Output ---
    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_drive", 1}, "Obese Drive",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.3f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_master_vol", 1}, "Master Volume",
        NormalisableRange<float>(-100.0f, 0.0f, 0.1f), -6.0f));

    // --- 3.5 FX Parameters ---
    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_crush_depth", 1}, "Bitcrush Depth",
        NormalisableRange<float>(2.0f, 16.0f, 1.0f), 16.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_crush_rate", 1}, "Bitcrush Rate",
        NormalisableRange<float>(500.0f, 44100.0f, 1.0f, 0.3f), 44100.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_chorus_rate", 1}, "Chorus Rate",
        NormalisableRange<float>(0.1f, 5.0f, 0.01f), 0.8f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_chorus_depth", 1}, "Chorus Depth",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_delay_time", 1}, "Delay Time",
        NormalisableRange<float>(1.0f, 1000.0f, 1.0f), 250.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_delay_fb", 1}, "Delay Feedback",
        NormalisableRange<float>(0.0f, 0.95f, 0.01f), 0.3f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_delay_mix", 1}, "Delay Mix",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_reverb_size", 1}, "Reverb Size",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_fx_reverb_mix", 1}, "Reverb Mix",
        NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));

    // --- 3.6 Playable Surfaces ---
    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_pad1_x", 1}, "Note Pad X-Axis",
        NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_pad1_y", 1}, "Note Pad Y-Axis",
        NormalisableRange<float>(24.0f, 96.0f, 1.0f), 60.0f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_pad2_x", 1}, "FX Pad X-Axis",
        NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));

    params.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"p_pad2_y", 1}, "FX Pad Y-Axis",
        NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));

    return { params.begin(), params.end() };
}

} // namespace xobese
