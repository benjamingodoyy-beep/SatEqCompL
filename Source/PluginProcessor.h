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

    juce::File getPresetFolder() const;
    juce::StringArray getPresetNames() const;
    bool savePreset (const juce::String& name);
    bool loadPreset (const juce::String& name);
    void resetToDefaults();

    void switchAB (int slotIndex);
    void copyActiveToOtherAB();
    int getActiveAB() const { return abActive; }

    // type: 0 Bell, 1 Low Shelf, 2 High Shelf, 3 Notch, 4 High Pass, 5 Low Pass
    // slope: 0..3 -> 12/24/36/48 dB/oct (solo HP/LP). Devuelve la cantidad de etapas (max 4).
    static int makeBandCoefficients (int type, int slope, double sampleRate, float freq,
                                     float gainDb, float q,
                                     juce::dsp::IIR::Coefficients<float>::Ptr* out);

    static constexpr int scopeSize = 2048;
    std::array<std::atomic<float>, scopeSize> scopeL {}, scopeR {};
    std::array<std::atomic<float>, scopeSize> scopeInL {}, scopeInR {};
    std::atomic<int> scopeWritePos { 0 };
    std::atomic<float> inPeakL { 0.0f }, inPeakR { 0.0f }, outPeakL { 0.0f }, outPeakR { 0.0f };
    std::atomic<float> grMin { 1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateEq();

    using Filter = juce::dsp::IIR::Filter<float>;
    Filter eq[2][4][4];
    float cachedEq[4][5] {};
    int stages[4] { 1, 1, 1, 1 };

    juce::ValueTree abState[2];
    int abActive = 0;

    double sr = 44100.0;
    float limState = 1.0f;

    static constexpr int limBufSize = 4096;
    std::array<float, limBufSize> limAudioL {}, limAudioR {}, limReq {}, limEnv {};
    int limPos = 0;

    juce::SmoothedValue<float> preS, drvS, postS, wetS, limGainS, widthS;

    std::atomic<float>* bypassAll = nullptr;
    std::atomic<float>* eqBypass = nullptr;
    std::atomic<float>* eqFreq[4] {};
    std::atomic<float>* eqGain[4] {};
    std::atomic<float>* eqQ[4] {};
    std::atomic<float>* eqType[4] {};
    std::atomic<float>* eqSlope[4] {};
    std::atomic<float>* slot[4] {};
    std::atomic<float>* satBypass = nullptr;
    std::atomic<float>* satPre = nullptr;
    std::atomic<float>* satDrive = nullptr;
    std::atomic<float>* satPost = nullptr;
    std::atomic<float>* satWet = nullptr;
    std::atomic<float>* limBypass = nullptr;
    std::atomic<float>* limGain = nullptr;
    std::atomic<float>* limThr = nullptr;
    std::atomic<float>* limLook = nullptr;
    std::atomic<float>* limCeil = nullptr;
    std::atomic<float>* limRel = nullptr;
    std::atomic<float>* limSoft = nullptr;
    std::atomic<float>* width = nullptr;
    std::atomic<float>* widthBypass = nullptr;

    juce::dsp::LinkwitzRileyFilter<float> xoLow, xoHigh, xoComp;
    juce::SmoothedValue<float> msDriveS[3], msLevelS[3], msMixS, msTrimS;
    std::atomic<float>* msDrive[3] {};
    std::atomic<float>* msLevel[3] {};
    std::atomic<float>* msSolo[3] {};
    std::atomic<float>* msMode[3] {};
    std::atomic<float>* msMix = nullptr;
    std::atomic<float>* msTrim = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SatEqCompLAudioProcessor)
};
