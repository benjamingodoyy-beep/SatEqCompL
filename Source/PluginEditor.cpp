#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour bgColour    (0xff0d1118);
    const juce::Colour panelColour (0xff161c26);
    const juce::Colour borderColour(0xff2a3442);
    const juce::Colour textColour  (0xffc9d3df);
    const juce::Colour dimColour   (0xff6f7d8f);
    const juce::Colour plotColour  (0xff0b1018);

    void paintPanelBackground (juce::Graphics& g, juce::Rectangle<float> r)
    {
        juce::ColourGradient grad (juce::Colour (0xff1d2533), 0.0f, r.getY(),
                                   juce::Colour (0xff10151d), 0.0f, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        g.drawRoundedRectangle (r.reduced (1.5f), 7.0f, 1.0f);
    }

    float meterY (float db, juce::Rectangle<float> r)
    {
        static const float dbs[] = { 0.0f, -3.0f, -6.0f, -12.0f, -16.0f, -24.0f, -32.0f, -40.0f, -48.0f, -60.0f };
        static const float pos[] = { 0.0f, 0.08f, 0.16f, 0.30f, 0.38f, 0.52f, 0.65f, 0.77f, 0.88f, 1.0f };

        db = juce::jlimit (-60.0f, 0.0f, db);
        int i = 0;
        while (i < 8 && db < dbs[i + 1])
            ++i;

        const float t = (db - dbs[i]) / (dbs[i + 1] - dbs[i]);
        const float p = pos[i] + t * (pos[i + 1] - pos[i]);
        return r.getY() + p * r.getHeight();
    }
}

//==============================================================================
SatLookAndFeel::SatLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, textColour);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, plotColour);
    setColour (juce::Label::textColourId, textColour);
    setColour (juce::ComboBox::backgroundColourId, plotColour);
    setColour (juce::ComboBox::textColourId, textColour);
    setColour (juce::ComboBox::outlineColourId, borderColour);
    setColour (juce::ComboBox::arrowColourId, accent());
    setColour (juce::PopupMenu::backgroundColourId, panelColour);
    setColour (juce::PopupMenu::textColourId, textColour);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent().darker (0.6f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void SatLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float pos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float arcR = radius - 2.0f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff0a0e14));
    g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xff222d3b));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (accent().withAlpha (0.22f));
        g.strokePath (value, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent());
        g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float r = radius - 8.0f;

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (centre.x - r, centre.y - r + 2.5f, r * 2.0f, r * 2.0f);

    juce::ColourGradient body (juce::Colour (0xff4b5666), centre.x - r * 0.4f, centre.y - r * 0.6f,
                               juce::Colour (0xff12161d), centre.x + r * 0.7f, centre.y + r * 0.9f, true);
    g.setGradientFill (body);
    g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colour (0xff05080c));
    g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.3f);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawEllipse (centre.x - r + 1.5f, centre.y - r + 1.5f, r * 2.0f - 3.0f, r * 2.0f - 3.0f, 1.0f);

    const float cr = r * 0.66f;
    juce::ColourGradient cap (juce::Colour (0xff2b3441), centre.x, centre.y - cr,
                              juce::Colour (0xff171d26), centre.x, centre.y + cr, false);
    g.setGradientFill (cap);
    g.fillEllipse (centre.x - cr, centre.y - cr, cr * 2.0f, cr * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawEllipse (centre.x - cr, centre.y - cr, cr * 2.0f, cr * 2.0f, 1.0f);

    juce::Path pointer;
    pointer.startNewSubPath (0.0f, -r * 0.30f);
    pointer.lineTo (0.0f, -r * 0.92f);
    const auto tf = juce::AffineTransform::rotation (angle).translated (centre.x, centre.y);
    g.setColour (accent().withAlpha (0.3f));
    g.strokePath (pointer, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), tf);
    g.setColour (accent().brighter (0.3f));
    g.strokePath (pointer, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), tf);
}

void SatLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float, float,
                                       const juce::Slider::SliderStyle style, juce::Slider&)
{
    const bool vertical = (style == juce::Slider::LinearVertical);
    juce::Rectangle<float> groove;

    if (vertical)
        groove = juce::Rectangle<float> ((float) x + width * 0.5f - 3.0f, (float) y + 8.0f, 6.0f, (float) height - 16.0f);
    else
        groove = juce::Rectangle<float> ((float) x + 8.0f, (float) y + height * 0.5f - 3.0f, (float) width - 16.0f, 6.0f);

    g.setColour (juce::Colour (0xff05080c));
    g.fillRoundedRectangle (groove.expanded (1.5f), 4.0f);
    g.setColour (juce::Colour (0xff0e131b));
    g.fillRoundedRectangle (groove, 3.0f);

    juce::Rectangle<float> filled = groove;
    if (vertical)
        filled.setTop (sliderPos);
    else
        filled.setRight (sliderPos);

    g.setColour (accent().withAlpha (0.2f));
    g.fillRoundedRectangle (filled.expanded (2.0f), 4.0f);
    g.setColour (accent().withAlpha (0.85f));
    g.fillRoundedRectangle (filled, 3.0f);

    const float cx = vertical ? groove.getCentreX() : sliderPos;
    const float cy = vertical ? sliderPos : groove.getCentreY();
    const float tw = vertical ? 26.0f : 14.0f;
    const float th = vertical ? 14.0f : 26.0f;
    juce::Rectangle<float> thumb (cx - tw * 0.5f, cy - th * 0.5f, tw, th);

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (thumb.translated (0.0f, 2.0f), 3.0f);

    juce::ColourGradient tg (juce::Colour (0xff566275), thumb.getX(), thumb.getY(),
                             juce::Colour (0xff1a2029), thumb.getX(), thumb.getBottom(), false);
    g.setGradientFill (tg);
    g.fillRoundedRectangle (thumb, 3.0f);
    g.setColour (juce::Colour (0xff05080c));
    g.drawRoundedRectangle (thumb, 3.0f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.15f));
    g.drawRoundedRectangle (thumb.reduced (1.5f), 2.0f, 1.0f);

    g.setColour (accent());
    if (vertical)
        g.fillRect (thumb.getX() + 3.0f, thumb.getCentreY() - 1.0f, thumb.getWidth() - 6.0f, 2.0f);
    else
        g.fillRect (thumb.getCentreX() - 1.0f, thumb.getY() + 3.0f, 2.0f, thumb.getHeight() - 6.0f);
}

void SatLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool, bool)
{
    auto b = button.getLocalBounds().toFloat();

    if (button.getComponentID() == "led")
    {
        const bool on = ! button.getToggleState();
        auto led = juce::Rectangle<float> (b.getX() + 2.0f, b.getCentreY() - 7.0f, 14.0f, 14.0f);

        if (on)
        {
            g.setColour (juce::Colour (0x553ddc4b));
            g.fillEllipse (led.expanded (3.0f));
        }

        juce::ColourGradient lg (on ? juce::Colour (0xff9dffa6) : juce::Colour (0xff3a424d), led.getCentreX() - 2.0f, led.getY() + 2.0f,
                                 on ? juce::Colour (0xff1fa82c) : juce::Colour (0xff1a1f26), led.getRight(), led.getBottom(), true);
        g.setGradientFill (lg);
        g.fillEllipse (led);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawEllipse (led, 1.0f);

        g.setColour (textColour);
        g.setFont (14.0f);
        g.drawText (button.getButtonText(), b.withTrimmedLeft (24.0f), juce::Justification::centredLeft);
    }
    else
    {
        const bool on = button.getToggleState();
        auto br = b.reduced (1.0f);
        juce::ColourGradient bgr (on ? accent().brighter (0.2f) : juce::Colour (0xff2c3644), br.getX(), br.getY(),
                                  on ? accent().darker (0.4f) : juce::Colour (0xff181e27), br.getX(), br.getBottom(), false);
        g.setGradientFill (bgr);
        g.fillRoundedRectangle (br, 5.0f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (br.reduced (1.0f), 4.0f, 1.0f);
        g.setColour (on ? accent().darker (0.6f) : borderColour);
        g.drawRoundedRectangle (br, 5.0f, 1.0f);
        g.setColour (on ? juce::Colour (0xff06202a) : textColour);
        g.setFont (14.0f);
        g.drawText (button.getButtonText(), b, juce::Justification::centred);
    }
}

void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    const bool en = isEnabled();

    juce::ColourGradient bgr (down ? juce::Colour (0xff141a22) : juce::Colour (0xff2c3644), b.getX(), b.getY(),
                              juce::Colour (0xff181e27), b.getX(), b.getBottom(), false);
    g.setGradientFill (bgr);
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (b.reduced (1.0f), 4.0f, 1.0f);
    g.setColour (over && en ? SatLookAndFeel::accent().darker (0.3f) : borderColour);
    g.drawRoundedRectangle (b, 5.0f, 1.0f);

    const juce::Colour col = ! en ? juce::Colour (0xff4a5360)
                                  : (over ? SatLookAndFeel::accent() : juce::Colour (0xffd8e2ee));
    g.setColour (col);

    const auto c = b.getCentre();
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const juce::PathStrokeType st (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const float pi = juce::MathConstants<float>::pi;

    switch (type)
    {
        case Undo:
        case Redo:
        {
            const float rr = r * 0.5f;
            const float a0 = type == Undo ? -0.55f * pi : -0.70f * pi;
            const float a1 = type == Undo ?  0.70f * pi :  0.55f * pi;

            juce::Path arc;
            arc.addCentredArc (c.x, c.y + 1.0f, rr, rr, 0.0f, a0, a1, true);
            g.strokePath (arc, st);

            const float ha = type == Undo ? a0 : a1;
            const float px = c.x + rr * std::sin (ha);
            const float py = c.y + 1.0f - rr * std::cos (ha);
            float dx = std::cos (ha), dy = std::sin (ha);
            if (type == Undo) { dx = -dx; dy = -dy; }

            const float hl = r * 0.55f, hw = r * 0.38f;
            juce::Path head;
            head.addTriangle (px + dx * hl, py + dy * hl,
                              px - dy * hw, py + dx * hw,
                              px + dy * hw, py - dx * hw);
            g.fillPath (head);
            break;
        }

        case Save:
        {
            auto f = juce::Rectangle<float> (r * 1.1f, r * 1.1f).withCentre (c);
            g.drawRoundedRectangle (f, 2.0f, 1.6f);
            g.fillRect (f.getX() + f.getWidth() * 0.25f, f.getY() + 1.5f, f.getWidth() * 0.5f, f.getHeight() * 0.3f);
            g.drawRect (f.getX() + f.getWidth() * 0.25f, f.getBottom() - f.getHeight() * 0.45f,
                        f.getWidth() * 0.5f, f.getHeight() * 0.35f, 1.4f);
            break;
        }

        case Prev:
        {
            juce::Path p;
            p.startNewSubPath (c.x + r * 0.2f, c.y - r * 0.45f);
            p.lineTo (c.x - r * 0.2f, c.y);
            p.lineTo (c.x + r * 0.2f, c.y + r * 0.45f);
            g.strokePath (p, st);
            break;
        }

        case Next:
        {
            juce::Path p;
            p.startNewSubPath (c.x - r * 0.2f, c.y - r * 0.45f);
            p.lineTo (c.x + r * 0.2f, c.y);
            p.lineTo (c.x - r * 0.2f, c.y + r * 0.45f);
            g.strokePath (p, st);
            break;
        }
    }
}

//==============================================================================
EqDisplay::EqDisplay (SatEqCompLAudioProcessor& p) : proc (p)
{
    spectrumDb.fill (-120.0f);
}

juce::Rectangle<float> EqDisplay::plotArea() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (46.0f).withTrimmedRight (14.0f)
                                     .withTrimmedTop (70.0f).withTrimmedBottom (26.0f);
}

float EqDisplay::freqToX (float f) const
{
    auto a = plotArea();
    return a.getX() + a.getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
}

float EqDisplay::xToFreq (float x) const
{
    auto a = plotArea();
    const float t = juce::jlimit (0.0f, 1.0f, (x - a.getX()) / a.getWidth());
    return 20.0f * std::pow (1000.0f, t);
}

float EqDisplay::gainToY (float g) const
{
    auto a = plotArea();
    return a.getBottom() - a.getHeight() * (g + 18.0f) / 36.0f;
}

float EqDisplay::yToGain (float y) const
{
    auto a = plotArea();
    return juce::jlimit (-18.0f, 18.0f, 18.0f - 36.0f * (y - a.getY()) / a.getHeight());
}

float EqDisplay::getValue (const juce::String& id) const
{
    return proc.apvts.getRawParameterValue (id)->load();
}

void EqDisplay::setParam (const juce::String& id, float value)
{
    if (auto* prm = proc.apvts.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

void EqDisplay::gesture (int band, bool begin)
{
    const juce::String n = juce::String (band + 1);
    for (auto* suffix : { "_freq", "_gain" })
    {
        if (auto* prm = proc.apvts.getParameter ("eq" + n + suffix))
        {
            if (begin) prm->beginChangeGesture();
            else       prm->endChangeGesture();
        }
    }
}

int EqDisplay::getType (int band) const
{
    return (int) std::lround (getValue ("eq" + juce::String (band + 1) + "_type"));
}

float EqDisplay::nodeGain (int band) const
{
    return getType (band) >= 3 ? 0.0f : getValue ("eq" + juce::String (band + 1) + "_gain");
}

int EqDisplay::findNode (juce::Point<float> pos) const
{
    int best = -1;
    float bestDist = 14.0f;

    for (int b = 0; b < 4; ++b)
    {
        const juce::String n = juce::String (b + 1);
        juce::Point<float> c (freqToX (getValue ("eq" + n + "_freq")),
                              gainToY (nodeGain (b)));
        const float d = c.getDistanceFrom (pos);
        if (d < bestDist)
        {
            bestDist = d;
            best = b;
        }
    }
    return best;
}

void EqDisplay::mouseDown (const juce::MouseEvent& e)
{
    dragNode = findNode (e.position);
    if (dragNode >= 0)
        gesture (dragNode, true);
}

void EqDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (dragNode < 0)
        return;

    const juce::String n = juce::String (dragNode + 1);
    setParam ("eq" + n + "_freq", xToFreq (e.position.x));
    if (getType (dragNode) < 3)
        setParam ("eq" + n + "_gain", yToGain (e.position.y));
    repaint();
}

void EqDisplay::mouseUp (const juce::MouseEvent&)
{
    if (dragNode >= 0)
        gesture (dragNode, false);
    dragNode = -1;
}

void EqDisplay::mouseMove (const juce::MouseEvent& e)
{
    const int h = findNode (e.position);
    if (h != hoverNode)
    {
        hoverNode = h;
        repaint();
    }
}

void EqDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int b = findNode (e.position);
    if (b >= 0)
        setParam ("eq" + juce::String (b + 1) + "_gain", 0.0f);
}

void EqDisplay::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const int b = dragNode >= 0 ? dragNode : hoverNode;
    if (b < 0)
        return;

    const juce::String id = "eq" + juce::String (b + 1) + "_q";
    setParam (id, getValue (id) * std::exp (w.deltaY * 0.8f));
    repaint();
}

void EqDisplay::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    paintPanelBackground (g, full);
    g.setColour (borderColour);
    g.drawRoundedRectangle (full.reduced (0.5f), 8.0f, 1.5f);

    g.setColour (textColour);
    g.setFont (16.0f);
    g.drawText ("EQ", juce::Rectangle<float> (40.0f, 8.0f, 80.0f, 22.0f), juce::Justification::centredLeft);

    auto area = plotArea();
    g.setColour (plotColour);
    g.fillRect (area);

    g.setFont (11.0f);
    for (float db : { -18.0f, -12.0f, -6.0f, 0.0f, 6.0f, 12.0f, 18.0f })
    {
        const float y = gainToY (db);
        g.setColour (db == 0.0f ? juce::Colour (0xff3a4656) : juce::Colour (0xff1c2530));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
        g.setColour (dimColour);
        g.drawText (juce::String (db > 0 ? "+" : "") + juce::String ((int) db) + " dB",
                    juce::Rectangle<float> (2.0f, y - 7.0f, 42.0f, 14.0f), juce::Justification::centredRight);
    }

    const float freqs[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    const char* names[] = { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };
    for (int i = 0; i < 10; ++i)
    {
        const float x = freqToX (freqs[i]);
        g.setColour (juce::Colour (0xff1c2530));
        g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
        g.setColour (dimColour);
        g.drawText (names[i], juce::Rectangle<float> (x - 18.0f, area.getBottom() + 4.0f, 36.0f, 14.0f),
                    juce::Justification::centred);
    }

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (area.toNearestInt());

    const double sr = proc.getSampleRate() > 0.0 ? proc.getSampleRate() : 44100.0;

    juce::Path sp;
    bool started = false;
    float lastX = area.getX();
    for (int i = 1; i < 1024; ++i)
    {
        const float f = (float) (i * sr / 2048.0);
        if (f < 20.0f || f > 20000.0f)
            continue;

        const float x = freqToX (f);
        const float t = juce::jlimit (0.0f, 1.0f, (spectrumDb[(size_t) i] + 100.0f) / 100.0f);
        const float y = area.getBottom() - area.getHeight() * t;

        if (! started)
        {
            sp.startNewSubPath (x, area.getBottom());
            started = true;
        }
        sp.lineTo (x, y);
        lastX = x;
    }
    if (started)
    {
        sp.lineTo (lastX, area.getBottom());
        sp.closeSubPath();
        g.setColour (SatLookAndFeel::accent().withAlpha (0.22f));
        g.fillPath (sp);
    }

    const bool eqOn = getValue ("eq_bypass") < 0.5f;
    juce::dsp::IIR::Coefficients<float>::Ptr coeffs[4][4];
    int stageCount[4] = { 1, 1, 1, 1 };
    for (int b = 0; b < 4; ++b)
    {
        const juce::String n = juce::String (b + 1);
        stageCount[b] = SatEqCompLAudioProcessor::makeBandCoefficients (
            getType (b), (int) std::lround (getValue ("eq" + n + "_slope")), sr,
            getValue ("eq" + n + "_freq"), getValue ("eq" + n + "_gain"), getValue ("eq" + n + "_q"),
            coeffs[b]);
    }

    juce::Path curve;
    bool first = true;
    for (float x = area.getX(); x <= area.getRight(); x += 2.0f)
    {
        const float f = xToFreq (x);
        double mag = 1.0;
        if (eqOn)
            for (int b = 0; b < 4; ++b)
                for (int k = 0; k < stageCount[b]; ++k)
                    mag *= coeffs[b][k]->getMagnitudeForFrequency ((double) f, sr);

        const float db = juce::Decibels::gainToDecibels ((float) mag, -60.0f);
        const float y = gainToY (juce::jlimit (-18.0f, 18.0f, db));

        if (first) { curve.startNewSubPath (x, y); first = false; }
        else       curve.lineTo (x, y);
    }
    g.setColour (SatLookAndFeel::accent());
    g.strokePath (curve, juce::PathStrokeType (2.2f));

    for (int b = 0; b < 4; ++b)
    {
        const juce::String n = juce::String (b + 1);
        const float fr = getValue ("eq" + n + "_freq");
        const float ga = nodeGain (b);
        const float cx = freqToX (fr);
        const float cy = gainToY (ga);
        const bool active = (b == hoverNode || b == dragNode);

        g.setColour (SatLookAndFeel::accent().withAlpha (active ? 0.5f : 0.25f));
        g.fillEllipse (cx - 11.0f, cy - 11.0f, 22.0f, 22.0f);
        g.setColour (SatLookAndFeel::accent());
        g.drawEllipse (cx - 9.0f, cy - 9.0f, 18.0f, 18.0f, 1.5f);
        g.setColour (juce::Colours::white);
        g.setFont (12.0f);
        g.drawText (n, juce::Rectangle<float> (cx - 9.0f, cy - 9.0f, 18.0f, 18.0f), juce::Justification::centred);

        if (active)
        {
            const char* typeNames[] = { "Bell", "Low Shelf", "High Shelf", "Notch", "High Pass", "Low Pass" };
            juce::String txt = juce::String (typeNames[juce::jlimit (0, 5, getType (b))]) + "  " + juce::String ((int) fr) + " Hz";
            if (getType (b) < 3)
                txt += "  " + juce::String (ga, 1) + " dB";
            txt += "  Q " + juce::String (getValue ("eq" + n + "_q"), 2);
            auto tb = juce::Rectangle<float> (cx - 100.0f, cy - 36.0f, 200.0f, 18.0f);
            tb = tb.withX (juce::jlimit (area.getX(), area.getRight() - 200.0f, tb.getX()));
            g.setColour (juce::Colour (0xdd0b1018));
            g.fillRoundedRectangle (tb, 4.0f);
            g.setColour (textColour);
            g.drawText (txt, tb, juce::Justification::centred);
        }
    }
}

//==============================================================================
void LevelMeter::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    paintPanelBackground (g, full);
    g.setColour (borderColour);
    g.drawRoundedRectangle (full.reduced (0.5f), 8.0f, 1.5f);

    g.setColour (textColour);
    g.setFont (15.0f);
    g.drawText (title, full.removeFromTop (30.0f), juce::Justification::centred);

    auto area = getLocalBounds().toFloat().withTrimmedTop (36.0f).withTrimmedBottom (26.0f)
                                           .withTrimmedLeft (36.0f).withTrimmedRight (10.0f);

    g.setFont (10.0f);
    for (float db : { 0.0f, -3.0f, -6.0f, -12.0f, -16.0f, -24.0f, -32.0f, -40.0f, -48.0f, -60.0f })
    {
        const float y = meterY (db, area);
        g.setColour (juce::Colour (0xff222c39));
        g.drawHorizontalLine ((int) y, area.getX() - 3.0f, area.getRight());
        g.setColour (dimColour);
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (2.0f, y - 6.0f, 32.0f, 12.0f),
                    juce::Justification::centredRight);
    }

    const float barW = (area.getWidth() - 8.0f) * 0.5f;
    const float levels[2] = { l, r };
    const char* names[2] = { "L", "R" };

    for (int i = 0; i < 2; ++i)
    {
        juce::Rectangle<float> bar (area.getX() + i * (barW + 8.0f), area.getY(), barW, area.getHeight());
        g.setColour (plotColour);
        g.fillRoundedRectangle (bar, 3.0f);

        const float top = meterY (levels[i], bar);
        juce::Rectangle<float> fill (bar.getX(), top, bar.getWidth(), bar.getBottom() - top);

        juce::ColourGradient grad (juce::Colour (0xffe03a3a), 0.0f, bar.getY(),
                                   juce::Colour (0xff2fd04a), 0.0f, bar.getBottom(), false);
        grad.addColour (0.16, juce::Colour (0xffe0c53a));
        grad.addColour (0.30, juce::Colour (0xff2fd04a));
        g.setGradientFill (grad);
        g.fillRect (fill);

        g.setColour (dimColour);
        g.setFont (13.0f);
        g.drawText (names[i], juce::Rectangle<float> (bar.getX() - 4.0f, bar.getBottom() + 4.0f, bar.getWidth() + 8.0f, 16.0f),
                    juce::Justification::centred);
    }
}

//==============================================================================
void ScopeView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (plotColour);
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (borderColour);
    g.drawRoundedRectangle (b.reduced (0.5f), 5.0f, 1.0f);

    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    g.setColour (juce::Colour (0xff1c2530));
    g.drawHorizontalLine ((int) cy, b.getX(), b.getRight());
    g.drawVerticalLine ((int) cx, b.getY(), b.getBottom());

    constexpr int N = SatEqCompLAudioProcessor::scopeSize;
    constexpr int mask = N - 1;
    const int pos = proc.scopeWritePos.load();

    if (mode == Vector)
    {
        g.setColour (SatLookAndFeel::accent().withAlpha (0.55f));
        const float sx = b.getWidth() * 0.5f * 0.9f * 0.7071f;
        const float sy = b.getHeight() * 0.5f * 0.9f * 0.7071f;

        for (int i = 0; i < 1024; i += 2)
        {
            const int idx = (pos - 1024 + i) & mask;
            const float l = proc.scopeL[(size_t) idx].load (std::memory_order_relaxed);
            const float r = proc.scopeR[(size_t) idx].load (std::memory_order_relaxed);
            const float x = cx + (r - l) * sx;
            const float y = cy - (l + r) * sy;
            g.fillRect (x, y, 1.6f, 1.6f);
        }
    }
    else
    {
        auto& buf = (mode == Left) ? proc.scopeL : proc.scopeR;
        constexpr int shown = 512;

        int start = pos - shown - 1;
        for (int k = 1; k <= 1024; ++k)
        {
            const int s = pos - shown - k;
            const float a = buf[(size_t) (s & mask)].load (std::memory_order_relaxed);
            const float c = buf[(size_t) ((s + 1) & mask)].load (std::memory_order_relaxed);
            if (a < 0.0f && c >= 0.0f)
            {
                start = s;
                break;
            }
        }

        juce::Path p;
        for (int i = 0; i < shown; ++i)
        {
            const float v = buf[(size_t) ((start + i) & mask)].load (std::memory_order_relaxed);
            const float x = b.getX() + b.getWidth() * (float) i / (float) (shown - 1);
            const float y = cy - juce::jlimit (-1.0f, 1.0f, v) * b.getHeight() * 0.45f;
            if (i == 0) p.startNewSubPath (x, y);
            else        p.lineTo (x, y);
        }
        g.setColour (SatLookAndFeel::accent());
        g.strokePath (p, juce::PathStrokeType (1.6f));

        g.setColour (dimColour);
        g.setFont (13.0f);
        g.drawText (mode == Left ? "L" : "R", b.reduced (6.0f), juce::Justification::bottomLeft);
    }
}

//==============================================================================
void KnobControl::setup (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                         const juce::String& paramId, const juce::String& name,
                         juce::Slider::SliderStyle style)
{
    slider.setSliderStyle (style);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    if (style == juce::Slider::RotaryHorizontalVerticalDrag)
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                    juce::MathConstants<float>::pi * 2.8f, true);

    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, textColour);
    label.setFont (14.0f);

    parent.addAndMakeVisible (slider);
    parent.addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
}

void KnobControl::setBoundsTop (juce::Rectangle<int> r)
{
    label.setBounds (r.removeFromTop (18));
    slider.setBounds (r);
}

//==============================================================================
SatEqCompLAudioProcessorEditor::SatEqCompLAudioProcessorEditor (SatEqCompLAudioProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      eqDisplay (p),
      inMeter ("Input"),
      outMeter ("Output"),
      scopeLeft (p, ScopeView::Left),
      scopeRight (p, ScopeView::Right),
      vectorView (p, ScopeView::Vector)
{
    setLookAndFeel (&laf);

    addAndMakeVisible (eqDisplay);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (scopeLeft);
    addAndMakeVisible (scopeRight);
    addAndMakeVisible (vectorView);

    auto& ap = proc.apvts;
    const auto vert = juce::Slider::LinearVertical;
    const auto rot  = juce::Slider::RotaryHorizontalVerticalDrag;

    limGain.setup (*this, ap, "lim_gain", "Gain", vert);
    limThr.setup  (*this, ap, "lim_threshold", "Threshold", vert);
    limCeil.setup (*this, ap, "lim_ceiling", "Ceiling", vert);
    limAtk.setup  (*this, ap, "lim_lookahead", "Lookahead", rot);
    limRel.setup  (*this, ap, "lim_release", "Release", rot);
    satPre.setup  (*this, ap, "sat_pregain", "Pre-Gain", rot);
    satPost.setup (*this, ap, "sat_postgain", "Post Gain", rot);
    satDrive.setup (*this, ap, "sat_drive", "Saturate", rot);
    satWet.setup  (*this, ap, "sat_wet", "Wet", rot);
    widthCtl.setup (*this, ap, "stereo_width", "Stereo Width", juce::Slider::LinearHorizontal);
    widthCtl.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);

    for (auto* k : { &limGain, &limThr, &limCeil, &satPre, &satPost })
    {
        k->slider.setTextValueSuffix (" dB");
        k->slider.setNumDecimalPlacesToDisplay (1);
    }
    for (auto* k : { &limAtk, &limRel })
    {
        k->slider.setTextValueSuffix (" ms");
        k->slider.setNumDecimalPlacesToDisplay (1);
    }
    for (auto* k : { &satDrive, &satWet, &widthCtl })
    {
        k->slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
        k->slider.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
    }
    for (auto* k : { &limGain, &limThr, &limCeil, &limAtk, &limRel, &satPre, &satPost, &satDrive, &satWet, &widthCtl })
        k->slider.updateText();

    for (auto* k : { &limGain, &limThr, &limCeil })
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 18);

    auto setupToggle = [this] (juce::ToggleButton& b, const juce::String& text, bool led)
    {
        b.setButtonText (text);
        if (led)
            b.setComponentID ("led");
        addAndMakeVisible (b);
    };

    setupToggle (eqBypassBtn, "", true);
    setupToggle (satBypassBtn, "", true);
    setupToggle (limBypassBtn, "", true);
    setupToggle (softClipBtn, "SOFT CLIP", false);
    setupToggle (bypassAllBtn, "Bypass", true);
    setupToggle (widthBypassBtn, "", true);

    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    aEq   = std::make_unique<BA> (ap, "eq_bypass", eqBypassBtn);
    aSat  = std::make_unique<BA> (ap, "sat_bypass", satBypassBtn);
    aLim  = std::make_unique<BA> (ap, "lim_bypass", limBypassBtn);
    aSoft = std::make_unique<BA> (ap, "lim_softclip", softClipBtn);
    aAll  = std::make_unique<BA> (ap, "bypass_all", bypassAllBtn);
    aWidth = std::make_unique<BA> (ap, "width_bypass", widthBypassBtn);

    {
        const juce::StringArray types { "Bell", "Low Shelf", "High Shelf", "Notch", "High Pass", "Low Pass" };
        const juce::StringArray slopes { "12", "24", "36", "48" };
        const juce::StringArray mods { "EQ", "Saturator", "Limiter", "Width" };
        using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

        for (int b = 0; b < 4; ++b)
        {
            const juce::String n = juce::String (b + 1);

            bandLabel[b].setText (n, juce::dontSendNotification);
            bandLabel[b].setJustificationType (juce::Justification::centred);
            bandLabel[b].setColour (juce::Label::textColourId, SatLookAndFeel::accent());
            addAndMakeVisible (bandLabel[b]);

            typeCombo[b].addItemList (types, 1);
            slopeCombo[b].addItemList (slopes, 1);
            slotCombo[b].addItemList (mods, 1);
            addAndMakeVisible (typeCombo[b]);
            addAndMakeVisible (slopeCombo[b]);
            addAndMakeVisible (slotCombo[b]);

            aType[b]  = std::make_unique<CA> (ap, "eq" + n + "_type", typeCombo[b]);
            aSlope[b] = std::make_unique<CA> (ap, "eq" + n + "_slope", slopeCombo[b]);
            aSlot[b]  = std::make_unique<CA> (ap, "slot" + n, slotCombo[b]);

            slotLed[b].setComponentID ("led");
            addAndMakeVisible (slotLed[b]);

            slotCombo[b].onChange = [this, b] { onSlotChanged (b); };
            lastSlot[b] = slotCombo[b].getSelectedItemIndex();
            slopeCombo[b].setVisible (typeCombo[b].getSelectedItemIndex() >= 4);
        }

        refreshSlotLeds();
    }

    {
        auto setupBar = [this] (juce::ToggleButton& b, const juce::String& text)
        {
            b.setButtonText (text);
            addAndMakeVisible (b);
        };

        setupBar (abA, "A");
        setupBar (abB, "B");
        setupBar (abCopy, "A>B");
        abA.setRadioGroupId (7001);
        abB.setRadioGroupId (7001);
        abCopy.setClickingTogglesState (false);

        abA.onClick = [this] { if (abA.getToggleState()) { proc.switchAB (0); updateAbUi(); } };
        abB.onClick = [this] { if (abB.getToggleState()) { proc.switchAB (1); updateAbUi(); } };
        abCopy.onClick = [this] { proc.copyActiveToOtherAB(); };
        updateAbUi();

        for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &nextBtn, &saveBtn, &undoBtn, &redoBtn, &presetCombo })
            addAndMakeVisible (*c);

        prevBtn.onClick = [this] { stepPreset (-1); };
        nextBtn.onClick = [this] { stepPreset (1); };
        saveBtn.onClick = [this] { promptSavePreset(); };
        undoBtn.onClick = [this] { doUndo(); };
        redoBtn.onClick = [this] { doRedo(); };
        presetCombo.onChange = [this] { loadPresetId (presetCombo.getSelectedId()); };

        refreshPresets ({});
        lastSnap = proc.apvts.copyState();
        updateUndoButtons();
    }

    setResizable (true, true);
    setResizeLimits (768, 432, 2048, 1152);
    getConstrainer()->setFixedAspectRatio (16.0 / 9.0);
    setSize (1024, 576);

    startTimerHz (30);
}

SatEqCompLAudioProcessorEditor::~SatEqCompLAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SatEqCompLAudioProcessorEditor::updateAbUi()
{
    const bool isA = proc.getActiveAB() == 0;
    abA.setToggleState (isA, juce::dontSendNotification);
    abB.setToggleState (! isA, juce::dontSendNotification);
    abCopy.setButtonText (isA ? juce::String::fromUTF8 ("A\xe2\x86\x92" "B")
                              : juce::String::fromUTF8 ("B\xe2\x86\x92" "A"));
}

void SatEqCompLAudioProcessorEditor::refreshPresets (const juce::String& select)
{
    presetList = proc.getPresetNames();
    presetCombo.clear (juce::dontSendNotification);
    presetCombo.addItem ("Default Master", 1);
    presetCombo.addSeparator();

    for (int i = 0; i < presetList.size(); ++i)
        presetCombo.addItem (presetList[i], i + 2);

    const int idx = presetList.indexOf (select);
    presetCombo.setSelectedId (idx >= 0 ? idx + 2 : 1, juce::dontSendNotification);
}

void SatEqCompLAudioProcessorEditor::loadPresetId (int id)
{
    if (id == 1)
        proc.resetToDefaults();
    else if (id >= 2 && id - 2 < presetList.size())
        proc.loadPreset (presetList[id - 2]);
}

void SatEqCompLAudioProcessorEditor::stepPreset (int delta)
{
    const int count = presetList.size() + 1;
    int cur = presetCombo.getSelectedId();
    if (cur <= 0)
        cur = 1;

    const int next = (((cur - 1 + delta) % count) + count) % count + 1;
    presetCombo.setSelectedId (next, juce::dontSendNotification);
    loadPresetId (next);
}

void SatEqCompLAudioProcessorEditor::promptSavePreset()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:",
                                     juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", "", "");
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<SatEqCompLAudioProcessorEditor> safe (this);

    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr)
            return;

        const auto name = juce::File::createLegalFileName (w->getTextEditorContents ("name").trim());
        if (name.isEmpty())
            return;

        if (safe->proc.savePreset (name))
            safe->refreshPresets (name);
    }), true);
}

void SatEqCompLAudioProcessorEditor::updateUndoButtons()
{
    undoBtn.setEnabled (! undoStack.empty());
    redoBtn.setEnabled (! redoStack.empty());
}

void SatEqCompLAudioProcessorEditor::trackUndo()
{
    if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
        return;

    auto now = proc.apvts.copyState();

    if (! lastSnap.isValid())
    {
        lastSnap = now;
        return;
    }

    if (! now.isEquivalentTo (lastSnap))
    {
        undoStack.push_back (lastSnap);
        if (undoStack.size() > 100)
            undoStack.erase (undoStack.begin());

        redoStack.clear();
        lastSnap = now;
    }

    updateUndoButtons();
}

void SatEqCompLAudioProcessorEditor::doUndo()
{
    if (undoStack.empty())
        return;

    redoStack.push_back (lastSnap);
    auto target = undoStack.back();
    undoStack.pop_back();

    proc.apvts.replaceState (target.createCopy());
    lastSnap = proc.apvts.copyState();
    updateUndoButtons();
}

void SatEqCompLAudioProcessorEditor::doRedo()
{
    if (redoStack.empty())
        return;

    undoStack.push_back (lastSnap);
    auto target = redoStack.back();
    redoStack.pop_back();

    proc.apvts.replaceState (target.createCopy());
    lastSnap = proc.apvts.copyState();
    updateUndoButtons();
}

void SatEqCompLAudioProcessorEditor::refreshSlotLeds()
{
    static const char* ids[] = { "eq_bypass", "sat_bypass", "lim_bypass", "width_bypass" };
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    for (int s = 0; s < 4; ++s)
    {
        const int m = juce::jlimit (0, 3, slotCombo[s].getSelectedItemIndex());
        if (m != ledModule[s])
        {
            aSlotLed[s].reset();
            aSlotLed[s] = std::make_unique<BA> (proc.apvts, ids[m], slotLed[s]);
            ledModule[s] = m;
        }
    }
}

void SatEqCompLAudioProcessorEditor::onSlotChanged (int index)
{
    if (swapping)
        return;

    swapping = true;
    const int newValue = slotCombo[index].getSelectedItemIndex();
    const int oldValue = lastSlot[index];

    for (int j = 0; j < 4; ++j)
    {
        if (j != index && lastSlot[j] == newValue)
        {
            slotCombo[j].setSelectedItemIndex (oldValue, juce::sendNotificationSync);
            lastSlot[j] = oldValue;
        }
    }

    lastSlot[index] = newValue;
    swapping = false;
    refreshSlotLeds();
}

void SatEqCompLAudioProcessorEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> r,
                                                const juce::String& title, bool led)
{
    auto f = r.toFloat();
    paintPanelBackground (g, f);
    g.setColour (borderColour);
    g.drawRoundedRectangle (f.reduced (0.5f), 8.0f, 1.5f);
    g.setColour (borderColour);
    g.drawHorizontalLine (r.getY() + (int) (36.0f * (float) getWidth() / 1024.0f), f.getX() + 1.0f, f.getRight() - 1.0f);

    g.setColour (textColour);
    g.setFont (18.0f * (float) getWidth() / 1024.0f);
    g.drawText (title, f.withTrimmedLeft (led ? 40.0f * (float) getWidth() / 1024.0f : 14.0f)
                       .withHeight (36.0f * (float) getWidth() / 1024.0f),
                juce::Justification::centredLeft);
}

void SatEqCompLAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bgColour);
    {
        juce::ColourGradient bg (juce::Colour (0xff17202c), (float) getWidth() * 0.2f, 0.0f,
                                 juce::Colour (0xff06080c), (float) getWidth() * 1.1f, (float) getHeight(), true);
        g.setGradientFill (bg);
        g.fillAll();
    }

    const float s = (float) getWidth() / 1024.0f;
    auto R = [s] (float x, float y, float w, float h)
    {
        return juce::Rectangle<int> (juce::roundToInt (x * s), juce::roundToInt (y * s),
                                     juce::roundToInt (w * s), juce::roundToInt (h * s));
    };

    {
        const juce::Rectangle<float> logoArea (27.0f * s, 6.0f * s, 215.0f * s, 46.0f * s);
        const auto font = juce::Font (juce::FontOptions (33.0f * s, juce::Font::bold).withKerningFactor (0.03f));

        g.setFont (font);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawText ("SatEqCompL", logoArea.translated (0.0f, 2.0f * s), juce::Justification::centredLeft);

        g.setColour (SatLookAndFeel::accent().withAlpha (0.16f));
        for (float dx : { -1.0f, 1.0f })
            for (float dy : { -1.0f, 1.0f })
                g.drawText ("SatEqCompL", logoArea.translated (dx * s, dy * s), juce::Justification::centredLeft);

        juce::ColourGradient tg (juce::Colour (0xff9af2fb), logoArea.getX(), logoArea.getY() + 6.0f * s,
                                 juce::Colour (0xff2fb4dc), logoArea.getX(), logoArea.getBottom() - 4.0f * s, false);
        g.setGradientFill (tg);
        g.setFont (font);
        g.drawText ("SatEqCompL", logoArea, juce::Justification::centredLeft);

        const float base = 60.0f * s;
        juce::Path line;
        line.startNewSubPath (29.0f * s, base);
        line.lineTo (242.0f * s, base);
        line.lineTo (254.0f * s, base);
        line.lineTo (258.0f * s, base - 4.0f * s);
        line.lineTo (262.0f * s, base + 1.0f * s);
        line.lineTo (268.0f * s, base - 17.0f * s);
        line.lineTo (274.0f * s, base + 7.0f * s);
        line.lineTo (278.0f * s, base - 2.0f * s);
        line.lineTo (282.0f * s, base);
        line.lineTo (318.0f * s, base);

        juce::ColourGradient lg (SatLookAndFeel::accent().withAlpha (0.0f), 29.0f * s, base,
                                 SatLookAndFeel::accent(), 150.0f * s, base, false);
        lg.addColour (1.0, SatLookAndFeel::accent());

        const juce::PathStrokeType glow (5.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        const juce::PathStrokeType core (1.8f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        {
            juce::ColourGradient gl (SatLookAndFeel::accent().withAlpha (0.0f), 29.0f * s, base,
                                     SatLookAndFeel::accent().withAlpha (0.2f), 150.0f * s, base, false);
            g.setGradientFill (gl);
            g.strokePath (line, glow);
        }

        g.setGradientFill (lg);
        g.strokePath (line, core);
    }

    drawPanel (g, R (27, 72, 175, 338), "LIMITER", true);
    drawPanel (g, R (715, 344, 282, 165), "SATURATOR", true);

    auto vp = R (334, 332, 357, 178);
    drawPanel (g, vp, "Vectorscope / Width", true);

    auto bar = R (27, 526, 970, 34).toFloat();
    paintPanelBackground (g, bar);
    g.setColour (borderColour);
    g.drawRoundedRectangle (bar.reduced (0.5f), 8.0f, 1.5f);

    g.setColour (dimColour);
    g.setFont (14.0f * s);
    g.drawText ("Limiter GR: " + juce::String (grDb, 1) + " dB",
                bar.withTrimmedRight (165.0f * s), juce::Justification::centredRight);

    {
        paintPanelBackground (g, R (330, 14, 580, 42).toFloat());
        g.setColour (borderColour);
        g.drawVerticalLine (juce::roundToInt (668.0f * s), 22.0f * s, 48.0f * s);
        g.drawVerticalLine (juce::roundToInt (816.0f * s), 22.0f * s, 48.0f * s);
    }

    {
        const auto badge = R (867, 532, 118, 22).toFloat();
        g.setColour (SatLookAndFeel::accent().withAlpha (0.12f));
        g.fillRoundedRectangle (badge, 6.0f * s);
        g.setColour (SatLookAndFeel::accent().withAlpha (0.7f));
        g.drawRoundedRectangle (badge, 6.0f * s, 1.2f);
        g.setColour (SatLookAndFeel::accent());
        g.setFont (juce::FontOptions (15.0f * s, juce::Font::bold));
        g.drawText ("prod. DMIND", badge, juce::Justification::centred);
    }

    g.setColour (textColour);
    g.drawText ("Orden:", R (205, 531, 80, 24), juce::Justification::centredRight);
    for (int i = 0; i < 3; ++i)
        g.drawText (">", R (290.0f + (float) i * 135.0f + 114.0f, 531, 21, 24), juce::Justification::centred);
}

void SatEqCompLAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / 1024.0f;
    auto R = [s] (float x, float y, float w, float h)
    {
        return juce::Rectangle<int> (juce::roundToInt (x * s), juce::roundToInt (y * s),
                                     juce::roundToInt (w * s), juce::roundToInt (h * s));
    };

    eqDisplay.setBounds (R (224, 72, 577, 242));
    eqBypassBtn.setBounds (R (234, 80, 22, 22));

    inMeter.setBounds (R (819, 72, 85, 242));
    outMeter.setBounds (R (912, 72, 85, 242));

    limBypassBtn.setBounds (R (37, 79, 24, 24));
    limGain.setBoundsTop (R (28, 112, 56, 152));
    limThr.setBoundsTop (R (86, 112, 56, 152));
    limCeil.setBoundsTop (R (144, 112, 56, 152));
    limAtk.setBoundsTop (R (33, 268, 72, 98));
    limRel.setBoundsTop (R (125, 268, 72, 98));
    softClipBtn.setBounds (R (60, 372, 110, 28));

    satBypassBtn.setBounds (R (725, 351, 24, 24));
    satPre.setBoundsTop (R (722, 392, 66, 108));
    satPost.setBoundsTop (R (788, 392, 66, 108));
    satDrive.setBoundsTop (R (854, 392, 66, 108));
    satWet.setBoundsTop (R (920, 392, 66, 108));

    vectorView.setBounds (R (344, 374, 337, 90));
    widthCtl.label.setBounds (R (344, 472, 90, 28));
    widthCtl.slider.setBounds (R (434, 472, 247, 28));

    scopeLeft.setBounds (R (27, 426, 142, 84));
    scopeRight.setBounds (R (177, 426, 138, 84));

    bypassAllBtn.setBounds (R (40, 531, 140, 24));
    widthBypassBtn.setBounds (R (344, 339, 24, 24));

    for (int b = 0; b < 4; ++b)
    {
        const float gx = 266.0f + (float) b * 132.0f;
        bandLabel[b].setBounds (R (gx, 104, 16, 22));
        typeCombo[b].setBounds (R (gx + 18.0f, 104, 72, 22));
        slopeCombo[b].setBounds (R (gx + 94.0f, 104, 36, 22));
        slotLed[b].setBounds (R (290.0f + (float) b * 135.0f, 531, 22, 24));
        slotCombo[b].setBounds (R (290.0f + (float) b * 135.0f + 24.0f, 531, 90, 24));
    }

    prevBtn.setBounds (R (338, 20, 28, 30));
    presetCombo.setBounds (R (370, 20, 220, 30));
    nextBtn.setBounds (R (594, 20, 28, 30));
    saveBtn.setBounds (R (626, 20, 32, 30));
    abA.setBounds (R (680, 20, 32, 30));
    abB.setBounds (R (716, 20, 32, 30));
    abCopy.setBounds (R (752, 20, 54, 30));
    undoBtn.setBounds (R (826, 20, 32, 30));
    redoBtn.setBounds (R (862, 20, 32, 30));
}

void SatEqCompLAudioProcessorEditor::timerCallback()
{
    auto upd = [] (float& disp, std::atomic<float>& src)
    {
        const float db = juce::Decibels::gainToDecibels (src.exchange (0.0f), -100.0f);
        disp = db > disp ? db : juce::jmax (-100.0f, disp - 1.6f);
    };

    upd (inL, proc.inPeakL);
    upd (inR, proc.inPeakR);
    upd (outL, proc.outPeakL);
    upd (outR, proc.outPeakR);

    inMeter.setLevels (inL, inR);
    outMeter.setLevels (outL, outR);

    const float gr = proc.grMin.exchange (1.0f);
    const float target = juce::Decibels::gainToDecibels (gr, -60.0f);
    grDb = target < grDb ? target : grDb + (target - grDb) * 0.2f;

    constexpr int N = SatEqCompLAudioProcessor::scopeSize;
    const int pos = proc.scopeWritePos.load();
    for (int i = 0; i < N; ++i)
    {
        const int idx = (pos + i) & (N - 1);
        fftData[(size_t) i] = 0.5f * (proc.scopeL[(size_t) idx].load (std::memory_order_relaxed)
                                    + proc.scopeR[(size_t) idx].load (std::memory_order_relaxed));
    }
    for (size_t i = (size_t) N; i < fftData.size(); ++i)
        fftData[i] = 0.0f;

    window.multiplyWithWindowingTable (fftData.data(), (size_t) N);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    for (size_t i = 0; i < eqDisplay.spectrumDb.size(); ++i)
    {
        const float db = juce::Decibels::gainToDecibels (fftData[i] / 512.0f, -120.0f);
        eqDisplay.spectrumDb[i] = eqDisplay.spectrumDb[i] * 0.7f + db * 0.3f;
    }

    if (! swapping)
        for (int b = 0; b < 4; ++b)
            lastSlot[b] = slotCombo[b].getSelectedItemIndex();

    refreshSlotLeds();

    for (int b = 0; b < 4; ++b)
        slopeCombo[b].setVisible (typeCombo[b].getSelectedItemIndex() >= 4);

    trackUndo();

    eqDisplay.repaint();
    scopeLeft.repaint();
    scopeRight.repaint();
    vectorView.repaint();
    repaint (0, getHeight() - juce::roundToInt (50.0f * (float) getWidth() / 1024.0f), getWidth(),
             juce::roundToInt (50.0f * (float) getWidth() / 1024.0f));
}
