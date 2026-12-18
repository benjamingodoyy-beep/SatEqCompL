#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
    const float defFreq[4] = { 100.0f, 500.0f, 2500.0f, 8000.0f };
    const float defQ[4]    = { 0.707f, 1.0f, 1.0f, 0.707f };

    void raisePeak (std::atomic<float>& a, float v)
    {
        if (v > a.load (std::memory_order_relaxed))
            a.store (v, std::memory_order_relaxed);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SatEqCompLAudioProcessor::createLayout()
{
    using FP = juce::AudioParameterFloat;
    using BP = juce::AudioParameterBool;
    using NR = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<BP> (juce::ParameterID { "bypass_all", 1 }, "Bypass", false));

    layout.add (std::make_unique<BP> (juce::ParameterID { "eq_bypass", 1 }, "EQ Bypass", false));
    for (int b = 0; b < 4; ++b)
    {
        const juce::String n = juce::String (b + 1);
        layout.add (std::make_unique<FP> (juce::ParameterID { "eq" + n + "_freq", 1 },
                                          "EQ " + n + " Freq", NR (20.0f, 20000.0f, 0.0f, 0.3f), defFreq[b]));
        layout.add (std::make_unique<FP> (juce::ParameterID { "eq" + n + "_gain", 1 },
                                          "EQ " + n + " Gain", NR (-18.0f, 18.0f, 0.01f), 0.0f));
        layout.add (std::make_unique<FP> (juce::ParameterID { "eq" + n + "_q", 1 },
                                          "EQ " + n + " Q", NR (0.1f, 10.0f, 0.01f, 0.5f), defQ[b]));
    }

    layout.add (std::make_unique<BP> (juce::ParameterID { "sat_bypass", 1 }, "Saturator Bypass", false));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_pregain", 1 }, "Pre-Gain", NR (-24.0f, 24.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_drive", 1 }, "Saturate", NR (0.0f, 1.0f, 0.001f), 0.25f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_postgain", 1 }, "Post Gain", NR (-24.0f, 24.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_wet", 1 }, "Wet", NR (0.0f, 1.0f, 0.001f), 0.5f));

    layout.add (std::make_unique<BP> (juce::ParameterID { "lim_bypass", 1 }, "Limiter Bypass", false));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_gain", 1 }, "Limiter Gain", NR (-12.0f, 24.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_threshold", 1 }, "Threshold", NR (-30.0f, 0.0f, 0.01f), -1.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_attack", 1 }, "Attack (ms)", NR (0.1f, 50.0f, 0.01f, 0.4f), 1.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_release", 1 }, "Release (ms)", NR (10.0f, 1000.0f, 0.1f, 0.4f), 100.0f));
    layout.add (std::make_unique<BP> (juce::ParameterID { "lim_softclip", 1 }, "Soft Clip", false));

    layout.add (std::make_unique<FP> (juce::ParameterID { "stereo_width", 1 }, "Stereo Width", NR (0.0f, 2.0f, 0.001f), 1.0f));

    return layout;
}

SatEqCompLAudioProcessor::SatEqCompLAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SatEqCompL", createLayout())
{
    bypassAll = apvts.getRawParameterValue ("bypass_all");
    eqBypass  = apvts.getRawParameterValue ("eq_bypass");
    for (int b = 0; b < 4; ++b)
    {
        const juce::String n = juce::String (b + 1);
        eqFreq[b] = apvts.getRawParameterValue ("eq" + n + "_freq");
        eqGain[b] = apvts.getRawParameterValue ("eq" + n + "_gain");
        eqQ[b]    = apvts.getRawParameterValue ("eq" + n + "_q");
    }
    satBypass = apvts.getRawParameterValue ("sat_bypass");
    satPre    = apvts.getRawParameterValue ("sat_pregain");
    satDrive  = apvts.getRawParameterValue ("sat_drive");
    satPost   = apvts.getRawParameterValue ("sat_postgain");
    satWet    = apvts.getRawParameterValue ("sat_wet");
    limBypass = apvts.getRawParameterValue ("lim_bypass");
    limGain   = apvts.getRawParameterValue ("lim_gain");
    limThr    = apvts.getRawParameterValue ("lim_threshold");
    limAtk    = apvts.getRawParameterValue ("lim_attack");
    limRel    = apvts.getRawParameterValue ("lim_release");
    limSoft   = apvts.getRawParameterValue ("lim_softclip");
    width     = apvts.getRawParameterValue ("stereo_width");
}

void SatEqCompLAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    limState = 1.0f;

    for (auto& ch : eq)
        for (auto& f : ch)
            f.reset();

    for (auto& row : cachedEq)
        for (auto& v : row)
            v = -1000.0f;

    auto init = [this] (juce::SmoothedValue<float>& s, float v)
    {
        s.reset (sr, 0.02);
        s.setCurrentAndTargetValue (v);
    };

    init (preS,     juce::Decibels::decibelsToGain (satPre->load()));
    init (drvS,     satDrive->load());
    init (postS,    juce::Decibels::decibelsToGain (satPost->load()));
    init (wetS,     satWet->load());
    init (limGainS, juce::Decibels::decibelsToGain (limGain->load()));
    init (widthS,   width->load());
}

bool SatEqCompLAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void SatEqCompLAudioProcessor::updateEq()
{
    for (int b = 0; b < 4; ++b)
    {
        const float f = juce::jlimit (20.0f, (float) (sr * 0.45), eqFreq[b]->load());
        const float g = eqGain[b]->load();
        const float q = eqQ[b]->load();

        if (f == cachedEq[b][0] && g == cachedEq[b][1] && q == cachedEq[b][2])
            continue;

        cachedEq[b][0] = f;
        cachedEq[b][1] = g;
        cachedEq[b][2] = q;

        const float gainLin = juce::Decibels::decibelsToGain (g);
        juce::dsp::IIR::Coefficients<float>::Ptr c;

        if (b == 0)
            c = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, f, q, gainLin);
        else if (b == 3)
            c = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, f, q, gainLin);
        else
            c = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, f, q, gainLin);

        eq[0][b].coefficients = c;
        eq[1][b].coefficients = c;
    }
}

void SatEqCompLAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, numSamples);

    if (buffer.getNumChannels() < 2 || bypassAll->load() > 0.5f)
        return;

    raisePeak (inPeakL, buffer.getMagnitude (0, 0, numSamples));
    raisePeak (inPeakR, buffer.getMagnitude (1, 0, numSamples));

    const bool eqOn  = eqBypass->load()  < 0.5f;
    const bool satOn = satBypass->load() < 0.5f;
    const bool limOn = limBypass->load() < 0.5f;
    const bool soft  = limSoft->load()   > 0.5f;

    if (eqOn)
        updateEq();

    preS.setTargetValue     (juce::Decibels::decibelsToGain (satPre->load()));
    drvS.setTargetValue     (satDrive->load());
    postS.setTargetValue    (juce::Decibels::decibelsToGain (satPost->load()));
    wetS.setTargetValue     (satWet->load());
    limGainS.setTargetValue (juce::Decibels::decibelsToGain (limGain->load()));
    widthS.setTargetValue   (width->load());

    const float thr = juce::Decibels::decibelsToGain (limThr->load());
    const float atk = std::exp (-1.0f / (float) (juce::jmax (0.1f, limAtk->load()) * 0.001 * sr));
    const float rel = std::exp (-1.0f / (float) (juce::jmax (10.0f, limRel->load()) * 0.001 * sr));

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    const int scopePos = scopeWritePos.load();
    float blockGrMin = 1.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float l = left[i];
        float r = right[i];

        if (eqOn)
        {
            for (int b = 0; b < 4; ++b)
            {
                l = eq[0][b].processSample (l);
                r = eq[1][b].processSample (r);
            }
        }

        const float pre  = preS.getNextValue();
        const float drv  = drvS.getNextValue();
        const float post = postS.getNextValue();
        const float wet  = wetS.getNextValue();
        const float lg   = limGainS.getNextValue();
        const float w    = widthS.getNextValue();

        if (satOn)
        {
            const float d    = 1.0f + drv * 19.0f;
            const float norm = 1.0f / std::tanh (d);
            const float sl = std::tanh (l * pre * d) * norm * post;
            const float sr_ = std::tanh (r * pre * d) * norm * post;
            l = l * (1.0f - wet) + sl * wet;
            r = r * (1.0f - wet) + sr_ * wet;
        }

        if (limOn)
        {
            l *= lg;
            r *= lg;

            if (soft)
            {
                l = thr * std::tanh (l / thr);
                r = thr * std::tanh (r / thr);
            }

            const float peak   = juce::jmax (std::abs (l), std::abs (r));
            const float target = peak > thr ? thr / peak : 1.0f;

            if (target < limState)
                limState = atk * limState + (1.0f - atk) * target;
            else
                limState = rel * limState + (1.0f - rel) * target;

            l = juce::jlimit (-1.0f, 1.0f, l * limState);
            r = juce::jlimit (-1.0f, 1.0f, r * limState);
            blockGrMin = juce::jmin (blockGrMin, limState);
        }
        else
        {
            limState = 1.0f;
        }

        const float mid  = 0.5f * (l + r);
        const float side = 0.5f * (l - r) * w;
        left[i]  = mid + side;
        right[i] = mid - side;

        const size_t sp = (size_t) ((scopePos + i) & (scopeSize - 1));
        scopeL[sp].store (left[i], std::memory_order_relaxed);
        scopeR[sp].store (right[i], std::memory_order_relaxed);
    }

    scopeWritePos.store ((scopePos + numSamples) & (scopeSize - 1));
    raisePeak (outPeakL, buffer.getMagnitude (0, 0, numSamples));
    raisePeak (outPeakR, buffer.getMagnitude (1, 0, numSamples));

    if (blockGrMin < grMin.load (std::memory_order_relaxed))
        grMin.store (blockGrMin, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* SatEqCompLAudioProcessor::createEditor()
{
    return new SatEqCompLAudioProcessorEditor (*this);
}

void SatEqCompLAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SatEqCompLAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SatEqCompLAudioProcessor();
}
