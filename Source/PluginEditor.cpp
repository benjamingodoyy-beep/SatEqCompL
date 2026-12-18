#include "PluginEditor.h"

SatEqCompLAudioProcessorEditor::SatEqCompLAudioProcessorEditor (SatEqCompLAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setSize (900, 560);
}

void SatEqCompLAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff15171a));
    g.setColour (juce::Colour (0xff22d3ee)); // cian electrico
    g.setFont (juce::FontOptions (28.0f));
    g.drawFittedText ("SatEqCompL", getLocalBounds(), juce::Justification::centred, 1);
}
