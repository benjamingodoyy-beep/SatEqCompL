#include "PluginProcessor.h"
#include "PluginEditor.h"

SatEqCompLAudioProcessor::SatEqCompLAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void SatEqCompLAudioProcessor::prepareToPlay (double, int) {}

bool SatEqCompLAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void SatEqCompLAudioProcessor::processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    // Etapa 1: el audio pasa sin cambios (plugin vacio).
}

juce::AudioProcessorEditor* SatEqCompLAudioProcessor::createEditor()
{
    return new SatEqCompLAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SatEqCompLAudioProcessor();
}
