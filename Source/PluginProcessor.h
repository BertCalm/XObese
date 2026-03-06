#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/SynthEngine.h"
#include "State/PresetManager.h"

class XObeseProcessor : public juce::AudioProcessor {
public:
    XObeseProcessor();
    ~XObeseProcessor() override = default;

    xobese::PresetManager& getPresetManager() { return presetManager; }

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "XObese"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return presetManager.getNumPresets(); }
    int getCurrentProgram() override { return presetManager.getCurrentIndex(); }
    void setCurrentProgram(int index) override { presetManager.selectPreset(index); }
    const juce::String getProgramName(int index) override { return presetManager.getPreset(index).name; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    xobese::SynthEngine synthEngine;
    xobese::PresetManager presetManager;

    // Cached parameter pointers for lock-free audio-thread reads
    std::atomic<float>* pAmpA = nullptr;
    std::atomic<float>* pAmpD = nullptr;
    std::atomic<float>* pAmpS = nullptr;
    std::atomic<float>* pAmpR = nullptr;
    std::atomic<float>* pMasterVol = nullptr;
    std::atomic<float>* pMojo = nullptr;
    std::atomic<float>* pSubLvl = nullptr;
    std::atomic<float>* pSubOct = nullptr;
    std::atomic<float>* pGrpMix = nullptr;
    std::atomic<float>* pFiltCut = nullptr;
    std::atomic<float>* pFiltRes = nullptr;
    std::atomic<float>* pFiltKtrk = nullptr;
    std::atomic<float>* pFiltEnvAmt = nullptr;
    std::atomic<float>* pFiltEnvA = nullptr;
    std::atomic<float>* pFiltEnvD = nullptr;
    std::atomic<float>* pDrive = nullptr;

    // FX parameter pointers
    std::atomic<float>* pCrushDepth = nullptr;
    std::atomic<float>* pCrushRate = nullptr;
    std::atomic<float>* pChorusRate = nullptr;
    std::atomic<float>* pChorusDepth = nullptr;
    std::atomic<float>* pDelayTime = nullptr;
    std::atomic<float>* pDelayFb = nullptr;
    std::atomic<float>* pDelayMix = nullptr;
    std::atomic<float>* pReverbSize = nullptr;
    std::atomic<float>* pReverbMix = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XObeseProcessor)
};
