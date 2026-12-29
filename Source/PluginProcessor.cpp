#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
    const float defFreq[4] = { 100.0f, 500.0f, 2500.0f, 8000.0f };
    const float defQ[4]    = { 0.707f, 1.0f, 1.0f, 0.707f };
    const int   defType[4] = { 1, 0, 0, 2 };

    const float tubeBias   = 0.2f;
    const float tubeOffset = std::tanh (0.2f);
    const float tubeNorm   = 1.0f / (1.0f - std::tanh (0.2f) * std::tanh (0.2f));

    // 0 Tape, 1 Tube, 2 Sat, 3 Clip (todas con ganancia 1 para senales chicas)
    inline float satCurve (int curve, float x)
    {
        switch (curve)
        {
            case 0:  return std::tanh (x);
            case 1:  return (std::tanh (x + tubeBias) - tubeOffset) * tubeNorm;
            case 2:  return x / (1.0f + std::abs (x));
            default:
            {
                const float c = juce::jlimit (-1.5f, 1.5f, x);
                return c - (4.0f / 27.0f) * c * c * c;
            }
        }
    }

    // modo falso / verdadero para LOW (Tape/Tube), MID (Tube/Sat), HIGH (Tape/Sat)
    const int msCurves[3][2] = { { 0, 1 }, { 1, 2 }, { 0, 2 } };

    void raisePeak (std::atomic<float>& a, float v)
    {
        if (v > a.load (std::memory_order_relaxed))
            a.store (v, std::memory_order_relaxed);
    }
}

int SatEqCompLAudioProcessor::makeBandCoefficients (int type, int slope, double sampleRate, float freq,
                                                    float gainDb, float q,
                                                    juce::dsp::IIR::Coefficients<float>::Ptr* out)
{
    using C = juce::dsp::IIR::Coefficients<float>;
    const float f = juce::jlimit (20.0f, (float) (sampleRate * 0.45), freq);
    const float gl = juce::Decibels::decibelsToGain (gainDb);

    switch (type)
    {
        case 1:
            out[0] = C::makeLowShelf (sampleRate, f, q, gl);
            return 1;
        case 2:
            out[0] = C::makeHighShelf (sampleRate, f, q, gl);
            return 1;
        case 3:
            out[0] = C::makeNotch (sampleRate, f, q);
            return 1;
        case 4:
        case 5:
        {
            // slope index: 0 = off (pass-through), 1..4 = 12, 24, 36, 48 dB/oct
            if (slope <= 0)
            {
                out[0] = new C (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
                return 1;
            }

            const int n = juce::jlimit (1, 4, slope);
            const int order = n * 2;
            for (int k = 1; k <= n; ++k)
            {
                const float theta = (float) (2 * k - 1) * juce::MathConstants<float>::pi / (float) (2 * order);
                const float qk = (1.0f / (2.0f * std::sin (theta))) * (q / 0.7071f);
                out[k - 1] = (type == 4) ? C::makeHighPass (sampleRate, f, qk)
                                         : C::makeLowPass  (sampleRate, f, qk);
            }
            return n;
        }
        default:
            out[0] = C::makePeakFilter (sampleRate, f, q, gl);
            return 1;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SatEqCompLAudioProcessor::createLayout()
{
    using FP = juce::AudioParameterFloat;
    using BP = juce::AudioParameterBool;
    using CP = juce::AudioParameterChoice;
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
        layout.add (std::make_unique<CP> (juce::ParameterID { "eq" + n + "_type", 1 },
                                          "EQ " + n + " Type",
                                          juce::StringArray { "Bell", "Low Shelf", "High Shelf", "Notch", "High Pass", "Low Pass" },
                                          defType[b]));
        layout.add (std::make_unique<CP> (juce::ParameterID { "eq" + n + "_slope", 1 },
                                          "EQ " + n + " Slope (dB/oct)",
                                          juce::StringArray { "0", "12", "24", "36", "48" }, 2));
    }

    for (int s = 0; s < 4; ++s)
        layout.add (std::make_unique<CP> (juce::ParameterID { "slot" + juce::String (s + 1), 1 },
                                          "Chain Slot " + juce::String (s + 1),
                                          juce::StringArray { "EQ", "Multiband Sat", "Limiter", "Width" }, s));

    layout.add (std::make_unique<BP> (juce::ParameterID { "sat_bypass", 1 }, "Saturator Bypass", false));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_pregain", 1 }, "Pre-Gain", NR (-24.0f, 24.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_drive", 1 }, "Saturate", NR (0.0f, 1.0f, 0.001f), 0.25f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_postgain", 1 }, "Post Gain", NR (-24.0f, 24.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "sat_wet", 1 }, "Wet", NR (0.0f, 1.0f, 0.001f), 0.5f));

    {
        const char* ids[3]    = { "low", "mid", "high" };
        const char* titles[3] = { "Low", "Mid", "High" };
        for (int b = 0; b < 3; ++b)
        {
            const juce::String id = juce::String ("ms_") + ids[b] + "_";
            const juce::String t  = juce::String ("MB ") + titles[b] + " ";
            layout.add (std::make_unique<FP> (juce::ParameterID { id + "drive", 1 }, t + "Drive", NR (0.0f, 24.0f, 0.01f), 0.0f));
            layout.add (std::make_unique<FP> (juce::ParameterID { id + "level", 1 }, t + "Level", NR (0.0f, 1.0f, 0.001f), 0.25f));
            layout.add (std::make_unique<BP> (juce::ParameterID { id + "solo", 1 }, t + "Solo", false));
            layout.add (std::make_unique<BP> (juce::ParameterID { id + "mode", 1 }, t + "Mode", false));
        }
        layout.add (std::make_unique<FP> (juce::ParameterID { "ms_mix", 1 }, "MB Master Mix", NR (0.0f, 1.0f, 0.001f), 1.0f));
        layout.add (std::make_unique<FP> (juce::ParameterID { "ms_trim", 1 }, "MB Trim", NR (-12.0f, 12.0f, 0.01f), 0.0f));
    }

    layout.add (std::make_unique<BP> (juce::ParameterID { "lim_bypass", 1 }, "Limiter Bypass", false));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_gain", 1 }, "Limiter Gain", NR (-12.0f, 24.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_threshold", 1 }, "Threshold", NR (-30.0f, 0.0f, 0.01f), -1.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_ceiling", 1 }, "Ceiling", NR (-12.0f, 0.0f, 0.01f), -1.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_lookahead", 1 }, "Lookahead (ms)", NR (0.0f, 5.0f, 0.01f), 1.0f));
    layout.add (std::make_unique<FP> (juce::ParameterID { "lim_release", 1 }, "Release (ms)", NR (10.0f, 1000.0f, 0.1f, 0.4f), 100.0f));
    layout.add (std::make_unique<BP> (juce::ParameterID { "lim_softclip", 1 }, "Soft Clip", false));

    layout.add (std::make_unique<BP> (juce::ParameterID { "width_bypass", 1 }, "Width Bypass", false));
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
        eqFreq[b]  = apvts.getRawParameterValue ("eq" + n + "_freq");
        eqGain[b]  = apvts.getRawParameterValue ("eq" + n + "_gain");
        eqQ[b]     = apvts.getRawParameterValue ("eq" + n + "_q");
        eqType[b]  = apvts.getRawParameterValue ("eq" + n + "_type");
        eqSlope[b] = apvts.getRawParameterValue ("eq" + n + "_slope");
        slot[b]    = apvts.getRawParameterValue ("slot" + n);
    }
    satBypass = apvts.getRawParameterValue ("sat_bypass");
    satPre    = apvts.getRawParameterValue ("sat_pregain");
    satDrive  = apvts.getRawParameterValue ("sat_drive");
    satPost   = apvts.getRawParameterValue ("sat_postgain");
    satWet    = apvts.getRawParameterValue ("sat_wet");
    {
        const char* ids[3] = { "low", "mid", "high" };
        for (int b = 0; b < 3; ++b)
        {
            const juce::String id = juce::String ("ms_") + ids[b] + "_";
            msDrive[b] = apvts.getRawParameterValue (id + "drive");
            msLevel[b] = apvts.getRawParameterValue (id + "level");
            msSolo[b]  = apvts.getRawParameterValue (id + "solo");
            msMode[b]  = apvts.getRawParameterValue (id + "mode");
        }
        msMix  = apvts.getRawParameterValue ("ms_mix");
        msTrim = apvts.getRawParameterValue ("ms_trim");
    }
    limBypass = apvts.getRawParameterValue ("lim_bypass");
    limGain   = apvts.getRawParameterValue ("lim_gain");
    limThr    = apvts.getRawParameterValue ("lim_threshold");
    limLook   = apvts.getRawParameterValue ("lim_lookahead");
    limCeil   = apvts.getRawParameterValue ("lim_ceiling");
    limRel    = apvts.getRawParameterValue ("lim_release");
    limSoft   = apvts.getRawParameterValue ("lim_softclip");
    width     = apvts.getRawParameterValue ("stereo_width");
    widthBypass = apvts.getRawParameterValue ("width_bypass");
}

void SatEqCompLAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;

    {
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
        for (auto* f : { &xoLow, &xoHigh, &xoComp })
        {
            f->prepare (spec);
            f->reset();
        }
        xoLow.setCutoffFrequency (150.0f);
        xoHigh.setCutoffFrequency (2500.0f);
        xoComp.setCutoffFrequency (2500.0f);
    }
    limState = 1.0f;
    limPos = 0;
    limAudioL.fill (0.0f);
    limAudioR.fill (0.0f);
    limReq.fill (1.0f);
    limEnv.fill (1.0f);

    for (auto& ch : eq)
        for (auto& band : ch)
            for (auto& f : band)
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

    for (int b = 0; b < 3; ++b)
    {
        init (msDriveS[b], juce::Decibels::decibelsToGain (msDrive[b]->load()));
        init (msLevelS[b], msLevel[b]->load() * 4.0f);
    }
    init (msMixS,  msMix->load());
    init (msTrimS, juce::Decibels::decibelsToGain (msTrim->load()));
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
        const float f = eqFreq[b]->load();
        const float g = eqGain[b]->load();
        const float q = eqQ[b]->load();
        const float t = eqType[b]->load();
        const float s = eqSlope[b]->load();

        if (f == cachedEq[b][0] && g == cachedEq[b][1] && q == cachedEq[b][2]
            && t == cachedEq[b][3] && s == cachedEq[b][4])
            continue;

        const bool structural = (t != cachedEq[b][3] || s != cachedEq[b][4]);

        cachedEq[b][0] = f;
        cachedEq[b][1] = g;
        cachedEq[b][2] = q;
        cachedEq[b][3] = t;
        cachedEq[b][4] = s;

        juce::dsp::IIR::Coefficients<float>::Ptr c[4];
        const int n = makeBandCoefficients ((int) std::lround (t), (int) std::lround (s), sr, f, g, q, c);
        stages[b] = n;

        for (int ch = 0; ch < 2; ++ch)
        {
            for (int k = 0; k < n; ++k)
            {
                if (structural)
                    eq[ch][b][k].reset();
                eq[ch][b][k].coefficients = c[k];
            }
        }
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
    const bool widthOn = widthBypass->load() < 0.5f;

    if (eqOn)
        updateEq();

    int order[4] = { 0, 1, 2, 3 };
    {
        int tmp[4];
        bool seen[4] = { false, false, false, false };
        bool valid = true;
        for (int s = 0; s < 4; ++s)
        {
            tmp[s] = juce::jlimit (0, 3, (int) std::lround (slot[s]->load()));
            if (seen[tmp[s]])
                valid = false;
            seen[tmp[s]] = true;
        }
        if (valid)
            for (int s = 0; s < 4; ++s)
                order[s] = tmp[s];
    }

    preS.setTargetValue     (juce::Decibels::decibelsToGain (satPre->load()));
    drvS.setTargetValue     (satDrive->load());
    postS.setTargetValue    (juce::Decibels::decibelsToGain (satPost->load()));
    wetS.setTargetValue     (satWet->load());
    limGainS.setTargetValue (juce::Decibels::decibelsToGain (limGain->load()));
    widthS.setTargetValue   (width->load());

    bool msSoloOn[3];
    int  msCurve[3];
    bool anySolo = false;
    for (int b = 0; b < 3; ++b)
    {
        msDriveS[b].setTargetValue (juce::Decibels::decibelsToGain (msDrive[b]->load()));
        msLevelS[b].setTargetValue (msLevel[b]->load() * 4.0f);
        msSoloOn[b] = msSolo[b]->load() > 0.5f;
        msCurve[b]  = msCurves[b][msMode[b]->load() > 0.5f ? 1 : 0];
        anySolo = anySolo || msSoloOn[b];
    }
    msMixS.setTargetValue  (msMix->load());
    msTrimS.setTargetValue (juce::Decibels::decibelsToGain (msTrim->load()));

    const float thr = juce::Decibels::decibelsToGain (limThr->load());
    const int look = juce::jlimit (0, limBufSize - 2, (int) std::lround (limLook->load() * 0.001 * sr));
    const float ceilGain = juce::Decibels::decibelsToGain (limCeil->load());
    const float makeup = ceilGain / thr;
    constexpr int bufMask = limBufSize - 1;
    const float rel = std::exp (-1.0f / (float) (juce::jmax (10.0f, limRel->load()) * 0.001 * sr));

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    const int scopePos = scopeWritePos.load();
    float blockGrMin = 1.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float l = left[i];
        float r = right[i];
        const float inSampleL = l;
        const float inSampleR = r;

        float msDrv[3], msLvl[3];
        for (int b = 0; b < 3; ++b)
        {
            msDrv[b] = msDriveS[b].getNextValue();
            msLvl[b] = msLevelS[b].getNextValue();
        }
        const float msMixV  = msMixS.getNextValue();
        const float msTrimV = msTrimS.getNextValue();
        const float lg   = limGainS.getNextValue();
        const float w    = widthS.getNextValue();

        for (int s = 0; s < 4; ++s)
        {
            switch (order[s])
            {
                case 0:
                    if (eqOn)
                    {
                        for (int b = 0; b < 4; ++b)
                        {
                            for (int k = 0; k < stages[b]; ++k)
                            {
                                l = eq[0][b][k].processSample (l);
                                r = eq[1][b][k].processSample (r);
                            }
                        }
                    }
                    break;

                case 1:
                    if (satOn)
                    {
                        float outS[2];
                        for (int ch = 0; ch < 2; ++ch)
                        {
                            const float x = (ch == 0) ? l : r;
                            float lowRaw, restRaw, midRaw, highRaw, apLo, apHi;
                            xoLow.processSample (ch, x, lowRaw, restRaw);
                            xoHigh.processSample (ch, restRaw, midRaw, highRaw);
                            xoComp.processSample (ch, lowRaw, apLo, apHi);

                            const float bandIn[3] = { apLo + apHi, midRaw, highRaw };
                            float wetSum = 0.0f, drySum = 0.0f;
                            for (int b = 0; b < 3; ++b)
                            {
                                if (anySolo && ! msSoloOn[b])
                                    continue;

                                drySum += bandIn[b];
                                const float y = satCurve (msCurve[b], bandIn[b] * msDrv[b]) / std::sqrt (juce::jmax (1.0f, msDrv[b]));
                                wetSum += y * msLvl[b];
                            }
                            outS[ch] = (drySum * (1.0f - msMixV) + wetSum * msMixV) * msTrimV;
                        }
                        l = outS[0];
                        r = outS[1];
                    }
                    break;

                case 2:
                    if (limOn)
                    {
                        l *= lg;
                        r *= lg;

                        if (soft)
                        {
                            l = thr * std::tanh (l / thr);
                            r = thr * std::tanh (r / thr);
                        }

                        const int w0 = limPos;
                        limAudioL[(size_t) w0] = l;
                        limAudioR[(size_t) w0] = r;

                        const float peak = juce::jmax (std::abs (l), std::abs (r));
                        limReq[(size_t) w0] = peak > thr ? thr / peak : 1.0f;

                        float gm = 1.0f;
                        for (int k = 0; k <= look; ++k)
                            gm = juce::jmin (gm, limReq[(size_t) ((w0 - k) & bufMask)]);

                        if (gm < limState)
                            limState = gm;
                        else
                            limState = rel * limState + (1.0f - rel) * gm;

                        limEnv[(size_t) w0] = limState;

                        float sum = 0.0f;
                        for (int k = 0; k <= look; ++k)
                            sum += limEnv[(size_t) ((w0 - k) & bufMask)];
                        const float g = sum / (float) (look + 1);

                        const size_t rd = (size_t) ((w0 - look) & bufMask);
                        l = juce::jlimit (-ceilGain, ceilGain, limAudioL[rd] * g * makeup);
                        r = juce::jlimit (-ceilGain, ceilGain, limAudioR[rd] * g * makeup);

                        limPos = (w0 + 1) & bufMask;
                        blockGrMin = juce::jmin (blockGrMin, g);
                    }
                    else
                    {
                        limState = 1.0f;
                    }
                    break;

                default:
                {
                    if (widthOn)
                    {
                        const float mid  = 0.5f * (l + r);
                        const float side = 0.5f * (l - r) * w;
                        l = mid + side;
                        r = mid - side;
                    }
                    break;
                }
            }
        }

        left[i]  = l;
        right[i] = r;

        const size_t sp = (size_t) ((scopePos + i) & (scopeSize - 1));
        scopeL[sp].store (l, std::memory_order_relaxed);
        scopeR[sp].store (r, std::memory_order_relaxed);
        scopeInL[sp].store (inSampleL, std::memory_order_relaxed);
        scopeInR[sp].store (inSampleR, std::memory_order_relaxed);
    }

    scopeWritePos.store ((scopePos + numSamples) & (scopeSize - 1));
    raisePeak (outPeakL, buffer.getMagnitude (0, 0, numSamples));
    raisePeak (outPeakR, buffer.getMagnitude (1, 0, numSamples));

    if (blockGrMin < grMin.load (std::memory_order_relaxed))
        grMin.store (blockGrMin, std::memory_order_relaxed);
}

juce::File SatEqCompLAudioProcessor::getPresetFolder() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("DMIND").getChildFile ("SatEqCompL").getChildFile ("Presets");
}

juce::StringArray SatEqCompLAudioProcessor::getPresetNames() const
{
    juce::StringArray names;
    const auto dir = getPresetFolder();

    if (dir.isDirectory())
        for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.satpreset"))
            names.add (f.getFileNameWithoutExtension());

    names.sortNatural();
    return names;
}

bool SatEqCompLAudioProcessor::savePreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty())
        return false;

    const auto dir = getPresetFolder();
    if (! dir.createDirectory().wasOk())
        return false;

    auto xml = apvts.copyState().createXml();
    if (xml == nullptr)
        return false;

    return xml->writeTo (dir.getChildFile (clean + ".satpreset"));
}

bool SatEqCompLAudioProcessor::loadPreset (const juce::String& name)
{
    const auto file = getPresetFolder().getChildFile (name + ".satpreset");
    if (! file.existsAsFile())
        return false;

    if (auto xml = juce::XmlDocument::parse (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            return true;
        }
    }

    return false;
}

void SatEqCompLAudioProcessor::resetToDefaults()
{
    for (auto* p : getParameters())
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
}

void SatEqCompLAudioProcessor::switchAB (int slotIndex)
{
    slotIndex = juce::jlimit (0, 1, slotIndex);
    if (slotIndex == abActive)
        return;

    abState[abActive] = apvts.copyState();

    if (! abState[slotIndex].isValid())
        abState[slotIndex] = abState[abActive].createCopy();

    abActive = slotIndex;
    apvts.replaceState (abState[slotIndex].createCopy());
}

void SatEqCompLAudioProcessor::copyActiveToOtherAB()
{
    abState[1 - abActive] = apvts.copyState();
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
