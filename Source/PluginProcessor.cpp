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

    // Push APVTS values to engine (once per block)
    synthEngine.updateParameters(
        pAmpA->load(), pAmpD->load(), pAmpS->load(), pAmpR->load(),
        pMasterVol->load());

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
