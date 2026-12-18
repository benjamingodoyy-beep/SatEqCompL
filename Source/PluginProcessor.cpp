#include "PluginEditor.h"

SatEqCompLAudioProcessorEditor::SatEqCompLAudioProcessorEditor (SatEqCompLAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (400, 200);
}

void SatEqCompLAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    g.setColour (juce::Colours::white);
    g.setFont (20.0f);
    g.drawFittedText ("SatEqCompL", getLocalBounds(), juce::Justification::centred, 1);
}

void SatEqCompLAudioProcessorEditor::resized() {}
