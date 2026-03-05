#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "State/ParameterLayout.h"

XObeseProcessor::XObeseProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "XObeseState", xobese::createParameterLayout())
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
    auto xml = state.createXml();
    copyXmlToBinary(*xml, destData);
}

void XObeseProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new XObeseProcessor();
}
