#pragma once
#include "PluginProcessor.h"

class SatEqCompLAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SatEqCompLAudioProcessorEditor (SatEqCompLAudioProcessor&);
    ~SatEqCompLAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    SatEqCompLAudioProcessor& processorRef;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SatEqCompLAudioProcessorEditor)
};
