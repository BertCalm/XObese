#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "State/ParameterLayout.h"

XObeseProcessor::XObeseProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "XObeseState", xobese::createParameterLayout()),
      presetManager(apvts)
{
    pAmpA = apvts.getRawParameterValue("p_amp_a");
    pAmpD = apvts.getRawParameterValue("p_amp_d");
    pAmpS = apvts.getRawParameterValue("p_amp_s");
    pAmpR = apvts.getRawParameterValue("p_amp_r");
    pMasterVol = apvts.getRawParameterValue("p_master_vol");
    pMojo = apvts.getRawParameterValue("p_mojo");
    pSubLvl = apvts.getRawParameterValue("p_sub_lvl");
    pSubOct = apvts.getRawParameterValue("p_sub_oct");
    pGrpMix = apvts.getRawParameterValue("p_grp_mix");
    pFiltCut = apvts.getRawParameterValue("p_filt_cut");
    pFiltRes = apvts.getRawParameterValue("p_filt_res");
    pFiltKtrk = apvts.getRawParameterValue("p_filt_ktrk");
    pFiltEnvAmt = apvts.getRawParameterValue("p_filt_env_amt");
    pFiltEnvA = apvts.getRawParameterValue("p_filt_env_a");
    pFiltEnvD = apvts.getRawParameterValue("p_filt_env_d");
    pDrive = apvts.getRawParameterValue("p_drive");
    pCrushDepth = apvts.getRawParameterValue("p_fx_crush_depth");
    pCrushRate = apvts.getRawParameterValue("p_fx_crush_rate");
    pChorusRate = apvts.getRawParameterValue("p_fx_chorus_rate");
    pChorusDepth = apvts.getRawParameterValue("p_fx_chorus_depth");
    pDelayTime = apvts.getRawParameterValue("p_fx_delay_time");
    pDelayFb = apvts.getRawParameterValue("p_fx_delay_fb");
    pDelayMix = apvts.getRawParameterValue("p_fx_delay_mix");
    pReverbSize = apvts.getRawParameterValue("p_fx_reverb_size");
    pReverbMix = apvts.getRawParameterValue("p_fx_reverb_mix");
}

void XObeseProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synthEngine.prepare(sampleRate, samplesPerBlock);
}

void XObeseProcessor::releaseResources()
{
    synthEngine.reset();
}

void XObeseProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    xobese::SynthParams p;
    p.ampA = pAmpA->load();
    p.ampD = pAmpD->load();
    p.ampS = pAmpS->load();
    p.ampR = pAmpR->load();
    p.mojo = pMojo->load();
    p.subLevelDb = pSubLvl->load();
    p.subOct = (int)pSubOct->load() - 2; // choice index 0=-2, 1=-1, 2=0
    p.grpMix = pGrpMix->load();
    p.filtCut = pFiltCut->load();
    p.filtRes = pFiltRes->load();
    p.filtKtrk = pFiltKtrk->load();
    p.filtEnvAmt = pFiltEnvAmt->load();
    p.filtEnvA = pFiltEnvA->load();
    p.filtEnvD = pFiltEnvD->load();
    p.drive = pDrive->load();
    p.masterVolDb = pMasterVol->load();

    // FX params
    p.fx.drive = p.drive;
    p.fx.crushBits = pCrushDepth->load();
    p.fx.crushRate = pCrushRate->load();
    p.fx.chorusRate = pChorusRate->load();
    p.fx.chorusDepth = pChorusDepth->load();
    p.fx.delayTime = pDelayTime->load();
    p.fx.delayFeedback = pDelayFb->load();
    p.fx.delayMix = pDelayMix->load();
    p.fx.reverbSize = pReverbSize->load();
    p.fx.reverbMix = pReverbMix->load();

    synthEngine.updateParameters(p);
    synthEngine.processBlock(buffer, midi);
}

juce::AudioProcessorEditor* XObeseProcessor::createEditor()
{
    return new XObeseEditor(*this);
}

void XObeseProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIndex", presetManager.getCurrentIndex(), nullptr);
    auto xml = state.createXml();
    copyXmlToBinary(*xml, destData);
}

void XObeseProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml && xml->hasTagName(apvts.state.getType())) {
        auto tree = juce::ValueTree::fromXml(*xml);
        int presetIdx = tree.getProperty("presetIndex", 0);
        apvts.replaceState(tree);
        presetManager.setState(presetIdx);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new XObeseProcessor();
}
