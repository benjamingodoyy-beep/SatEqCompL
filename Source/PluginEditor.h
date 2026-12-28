#pragma once
#include "PluginProcessor.h"
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <vector>

//==============================================================================
class SatLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SatLookAndFeel();

    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    juce::Image getKnobImage (int diameter);

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    int getSliderThumbRadius (juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    static juce::Colour accent() { return juce::Colour (0xff39c6e6); }

    void setUiScale (float s) { uiScale = juce::jlimit (0.6f, 1.6f, s); }
    float getUiScale() const { return uiScale; }

private:
    float uiScale = 1.0f;
    std::map<int, juce::Image> knobImages;
};

//==============================================================================
class WidthLookAndFeel : public SatLookAndFeel
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

private:
    juce::Image cachedRing, cachedKnob;
    int cachedDim = 0;
};

//==============================================================================
class IconButton : public juce::Button
{
public:
    enum Type { Undo, Redo, Save, Prev, Next };
    explicit IconButton (Type t) : juce::Button ("icon"), type (t) {}
    void paintButton (juce::Graphics&, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    Type type;
};

//==============================================================================
class EqDisplay : public juce::Component
{
public:
    explicit EqDisplay (SatEqCompLAudioProcessor& p);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    std::array<float, 1024> spectrumDb;
    std::function<void()> onBypassToggle;

private:
    juce::Rectangle<float> plotArea() const;
    float freqToX (float f) const;
    float xToFreq (float x) const;
    float gainToY (float g) const;
    float yToGain (float y) const;
    int findNode (juce::Point<float> pos) const;
    float getValue (const juce::String& id) const;
    int getType (int band) const;
    float nodeGain (int band) const;
    void setParam (const juce::String& id, float value);
    void gesture (int band, bool begin);

    SatEqCompLAudioProcessor& proc;
    int dragNode = -1;
    int hoverNode = -1;
    bool showSpectrum = true;
    juce::Rectangle<float> bypassRect, spectrumRect;
};

//==============================================================================
class BandSlopeSelector : public juce::Component
{
public:
    BandSlopeSelector (juce::ComboBox& typeBox, juce::ComboBox& slopeBox, juce::Colour c, int bandIndex);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    juce::Rectangle<float> iconArea() const;
    juce::Rectangle<float> dotsArea() const;
    void stepSlope (int dir);
    void stepType (int dir);

    juce::ComboBox& typeCombo;
    juce::ComboBox& slopeCombo;
    juce::Colour colour;
    int band = 0;
    float accum = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandSlopeSelector)
};

//==============================================================================
class LevelMeter : public juce::Component
{
public:
    explicit LevelMeter (const juce::String& t) : title (t) {}
    void setLevels (float leftDb, float rightDb) { l = leftDb; r = rightDb; repaint(); }
    void paint (juce::Graphics&) override;

private:
    juce::String title;
    float l = -100.0f, r = -100.0f;
};

//==============================================================================
class ScopeView : public juce::Component
{
public:
    enum Mode { Left, Right, Vector };
    ScopeView (SatEqCompLAudioProcessor& p, Mode m) : proc (p), mode (m) {}
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void paintVector (juce::Graphics&);

    SatEqCompLAudioProcessor& proc;
    Mode mode;
    juce::Image frameImg, gridImg;
};

//==============================================================================
class ModeSelector : public juce::Component
{
public:
    void init (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
               const juce::String& first, const juce::String& second);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::String a, b;
    bool second = false;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

//==============================================================================
struct KnobControl
{
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    void setup (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                const juce::String& paramId, const juce::String& name,
                juce::Slider::SliderStyle style);

    void setBoundsTop (juce::Rectangle<int> r, float scale = 1.0f);
};

//==============================================================================
class SatEqCompLAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit SatEqCompLAudioProcessorEditor (SatEqCompLAudioProcessor&);
    ~SatEqCompLAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawPanel (juce::Graphics&, juce::Rectangle<int> r, const juce::String& title, bool led);

    SatEqCompLAudioProcessor& proc;
    SatLookAndFeel laf;

    EqDisplay eqDisplay;
    LevelMeter inMeter, outMeter;
    ScopeView vectorView;

    WidthLookAndFeel widthLaf;
    KnobControl limGain, limThr, limCeil, limAtk, limRel;
    KnobControl msDrive[3], msLevel[3], msMix, msTrim;
    ModeSelector msMode[3];
    juce::ToggleButton msSolo[3];
    juce::TextButton msResetBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aMsSolo[3];
    KnobControl widthCtl;

    juce::ToggleButton eqBypassBtn, satBypassBtn, limBypassBtn, softClipBtn, bypassAllBtn;

    juce::ToggleButton widthBypassBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aWidth;

    juce::ToggleButton slotLed[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aSlotLed[4];
    int ledModule[4] { -1, -1, -1, -1 };
    void refreshSlotLeds();

    IconButton prevBtn { IconButton::Prev }, nextBtn { IconButton::Next }, saveBtn { IconButton::Save };
    IconButton undoBtn { IconButton::Undo }, redoBtn { IconButton::Redo };
    juce::ComboBox presetCombo;
    juce::StringArray presetList;
    juce::ToggleButton abA, abB, abCopy;

    void refreshPresets (const juce::String& select);
    void loadPresetId (int id);
    void stepPreset (int delta);
    void promptSavePreset();
    void updateAbUi();

    juce::ValueTree lastSnap;
    std::vector<juce::ValueTree> undoStack, redoStack;
    void trackUndo();
    void doUndo();
    void doRedo();
    void updateUndoButtons();

    std::unique_ptr<BandSlopeSelector> bandSel[4];
    juce::Label bandLabel[4];
    juce::ComboBox typeCombo[4], slopeCombo[4], slotCombo[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aType[4], aSlope[4], aSlot[4];
    int lastSlot[4] { 0, 1, 2, 3 };
    bool swapping = false;
    void onSlotChanged (int index);

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aEq, aSat, aLim, aSoft, aAll;

    juce::dsp::FFT fft { 11 };
    juce::dsp::WindowingFunction<float> window { 2048, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, 4096> fftData {};

    float inL = -100.0f, inR = -100.0f, outL = -100.0f, outR = -100.0f;
    float grDb = 0.0f;
    juce::Image bottomBarImg;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SatEqCompLAudioProcessorEditor)
};
