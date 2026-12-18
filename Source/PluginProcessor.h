#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

class SatEqCompLAudioProcessor : public juce::AudioProcessor
{
public:
    SatEqCompLAudioProcessor();
    ~SatEqCompLAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SatEqCompL"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int scopeSize = 2048;
    std::array<std::atomic<float>, scopeSize> scopeL {}, scopeR {};
    std::atomic<int> scopeWritePos { 0 };
    std::atomic<float> inPeakL { 0.0f }, inPeakR { 0.0f }, outPeakL { 0.0f }, outPeakR { 0.0f };
    std::atomic<float> grMin { 1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateEq();

    using Filter = juce::dsp::IIR::Filter<float>;
    Filter eq[2][4];
    float cachedEq[4][3] {};

    double sr = 44100.0;
    float limState = 1.0f;

    juce::SmoothedValue<float> preS, drvS, postS, wetS, limGainS, widthS;

    std::atomic<float>* bypassAll = nullptr;
    std::atomic<float>* eqBypass = nullptr;
    std::atomic<float>* eqFreq[4] {};
    std::atomic<float>* eqGain[4] {};
    std::atomic<float>* eqQ[4] {};
    std::atomic<float>* satBypass = nullptr;
    std::atomic<float>* satPre = nullptr;
    std::atomic<float>* satDrive = nullptr;
    std::atomic<float>* satPost = nullptr;
    std::atomic<float>* satWet = nullptr;
    std::atomic<float>* limBypass = nullptr;
    std::atomic<float>* limGain = nullptr;
    std::atomic<float>* limThr = nullptr;
    std::atomic<float>* limAtk = nullptr;
    std::atomic<float>* limRel = nullptr;
    std::atomic<float>* limSoft = nullptr;
    std::atomic<float>* width = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SatEqCompLAudioProcessor)
};
