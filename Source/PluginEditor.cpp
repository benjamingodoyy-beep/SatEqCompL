#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>

namespace
{
    const juce::Colour bgColour    (0xff0c0f0e);
    const juce::Colour panelColour (0xff1a1b1c);
    const juce::Colour borderColour(0xff34363c);
    const juce::Colour textColour  (0xffd6d6d8);
    const juce::Colour dimColour   (0xff8a8c92);
    const juce::Colour plotColour  (0xff081c1e);
    const juce::Colour orangeColour(0xffe8943a);
    const juce::Colour ledOnColour (0xff55dd7a);
    const juce::Colour ledOffColour(0xff6d7174);
    const juce::Colour bandColours[4] = { juce::Colour (0xffb58cf2), juce::Colour (0xfff0788c),
                                          juce::Colour (0xfff5a742), juce::Colour (0xff5cc8f0) };
    const juce::Colour nodeColours[4] = { juce::Colour (0xffb58cf2), juce::Colour (0xfff0788c),
                                          juce::Colour (0xfff5a742), juce::Colour (0xff5cc8f0) };

    juce::Image getLedImage (bool on)
    {
        static juce::Image imgOn  = juce::ImageCache::getFromMemory (BinaryData::led_on_png,  BinaryData::led_on_pngSize);
        static juce::Image imgOff = juce::ImageCache::getFromMemory (BinaryData::led_off_png, BinaryData::led_off_pngSize);
        return on ? imgOn : imgOff;
    }

    juce::Image getSlopeFrame (int band)
    {
        static juce::Image frames[4] = {
            juce::ImageCache::getFromMemory (BinaryData::slope_frame1_png, BinaryData::slope_frame1_pngSize),
            juce::ImageCache::getFromMemory (BinaryData::slope_frame2_png, BinaryData::slope_frame2_pngSize),
            juce::ImageCache::getFromMemory (BinaryData::slope_frame3_png, BinaryData::slope_frame3_pngSize),
            juce::ImageCache::getFromMemory (BinaryData::slope_frame4_png, BinaryData::slope_frame4_pngSize) };
        return frames[juce::jlimit (0, 3, band)];
    }

    void paintPanelBackground (juce::Graphics& g, juce::Rectangle<float> r)
    {
        juce::ColourGradient grad (juce::Colour (0xff232425), 0.0f, r.getY(),
                                   juce::Colour (0xff131414), 0.0f, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        g.drawRoundedRectangle (r.reduced (1.5f), 7.0f, 1.0f);
    }

    float meterY (float db, juce::Rectangle<float> r)
    {
        static const float dbs[] = { 0.0f, -3.0f, -6.0f, -9.0f, -12.0f, -16.0f, -24.0f, -32.0f, -40.0f, -48.0f, -60.0f };
        static const float pos[] = { 0.0f, 0.087f, 0.174f, 0.260f, 0.347f, 0.434f, 0.556f, 0.670f, 0.785f, 0.892f, 1.0f };

        db = juce::jlimit (-60.0f, 0.0f, db);
        int i = 0;
        while (i < 9 && db < dbs[i + 1])
            ++i;

        const float t = (db - dbs[i]) / (dbs[i + 1] - dbs[i]);
        const float p = pos[i] + t * (pos[i + 1] - pos[i]);
        return r.getY() + p * r.getHeight();
    }
}

//==============================================================================
SatLookAndFeel::SatLookAndFeel()
{
    setDefaultSansSerifTypefaceName ("Segoe UI");
    setColour (juce::Slider::textBoxTextColourId, textColour);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, plotColour);
    setColour (juce::Label::textColourId, textColour);
    setColour (juce::ComboBox::backgroundColourId, plotColour);
    setColour (juce::ComboBox::textColourId, textColour);
    setColour (juce::ComboBox::outlineColourId, borderColour);
    setColour (juce::ComboBox::arrowColourId, orangeColour);
    setColour (juce::PopupMenu::backgroundColourId, panelColour);
    setColour (juce::PopupMenu::textColourId, textColour);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent().darker (0.6f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

juce::Font SatLookAndFeel::getLabelFont (juce::Label&)           { return juce::Font (juce::FontOptions (14.5f * uiScale)); }
juce::Font SatLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    if (box.getComponentID() == "eqtype")
        return juce::Font (juce::FontOptions (juce::jmax (6.0f, (float) box.getHeight() * 0.44f)));

    return juce::Font (juce::FontOptions (14.5f * uiScale));
}

void SatLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                   int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box)
{
    if (box.getComponentID() == "eqtype")
    {
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        return;
    }

    juce::LookAndFeel_V4::drawComboBox (g, width, height, isButtonDown, buttonX, buttonY, buttonW, buttonH, box);
}

void SatLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    if (box.getComponentID() == "eqtype")
    {
        label.setBounds (1, 1, box.getWidth() - 2, box.getHeight() - 2);
        label.setBorderSize (juce::BorderSize<int> (0, 3, 0, 3));
        label.setJustificationType (juce::Justification::centred);
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (0.7f);
        return;
    }

    juce::LookAndFeel_V4::positionComboBoxText (box, label);
    label.setMinimumHorizontalScale (0.7f);
}
juce::Font SatLookAndFeel::getPopupMenuFont()                    { return juce::Font (juce::FontOptions (14.5f * uiScale)); }

juce::Image SatLookAndFeel::getKnobImage (int diameter)
{
    auto it = knobImages.find (diameter);
    if (it != knobImages.end())
        return it->second;

    const int S = diameter * 2;
    juce::Image img (juce::Image::ARGB, S, S, true);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);

    auto hash = [] (int n)
    {
        unsigned u = (unsigned) n;
        u = (u << 13) ^ u;
        u = u * (u * u * 15731u + 789221u) + 1376312589u;
        return 1.0f - (float) (u & 0x7fffffffu) / 1073741824.0f;
    };
    auto smooth = [] (float e0, float e1, float v)
    {
        const float t = juce::jlimit (0.0f, 1.0f, (v - e0) / (e1 - e0));
        return t * t * (3.0f - 2.0f * t);
    };

    const float half = (float) S * 0.5f;
    const float R = half - 1.0f;
    const float pi = juce::MathConstants<float>::pi;
    const float th0 = -2.35f;

    for (int py = 0; py < S; ++py)
    {
        for (int px = 0; px < S; ++px)
        {
            const float dx = (float) px + 0.5f - half;
            const float dy = (float) py + 0.5f - half;
            const float dist = std::sqrt (dx * dx + dy * dy);
            const float cov = juce::jlimit (0.0f, 1.0f, R - dist + 0.5f);
            if (cov <= 0.0f)
            {
                bd.setPixelColour (px, py, juce::Colour (0x00000000));
                continue;
            }

            const float rho = dist / R;
            const float th = std::atan2 (dy, dx);
            const float t0 = 0.785f;

            float lum;
            if (rho < 0.54f)
            {
                // brushed aluminium face with conic highlight
                lum = 0.74f + 0.15f * std::cos (2.0f * (th - t0));
                lum += hash ((int) (dist * 1.3f)) * 0.018f;
                lum += 0.08f * (1.0f - smooth (0.0f, 0.22f, rho));
                lum -= 0.20f * smooth (0.50f, 0.54f, rho);
            }
            else if (rho < 0.62f)
            {
                lum = 0.27f + 0.05f * std::cos (th - t0);
            }
            else if (rho < 0.78f)
            {
                // dark knurled band
                const float knurl = 0.5f + 0.5f * std::cos (th * 72.0f);
                lum = 0.20f + 0.10f * std::cos (th - 3.9f) + 0.09f * knurl;
                lum -= 0.10f * smooth (0.74f, 0.78f, rho);
            }
            else if (rho < 0.83f)
            {
                lum = 0.10f + 0.03f * std::cos (th - t0);
            }
            else
            {
                // outer chrome ring
                lum = 0.57f + 0.24f * std::cos (4.0f * (th - t0));
                lum += 0.10f * (1.0f - smooth (0.83f, 0.87f, rho));
                lum -= 0.30f * smooth (0.965f, 1.0f, rho);
            }

            lum = juce::jlimit (0.04f, 0.97f, lum);
            bd.setPixelColour (px, py, juce::Colour::fromFloatRGBA (lum * 0.97f, lum * 0.99f, lum, cov));
        }
    }

    (void) pi;
    knobImages[diameter] = img;
    return img;
}

void SatLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float pos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (2.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // arc track + value arc (outer ring)
    const float arcR = radius - 2.0f;
    const float arcW = juce::jmax (3.0f, radius * 0.11f);
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff454847));
    g.strokePath (track, juce::PathStrokeType (arcW * 0.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (juce::Colour (0xfff9c77b).withAlpha (0.22f));
        g.strokePath (value, juce::PathStrokeType (arcW + 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xfffcce86));
        g.strokePath (value, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // black bezel
    const float br = radius - arcW - 1.0f;
    g.setColour (juce::Colour (0xff060707));
    g.fillEllipse (centre.x - br, centre.y - br, br * 2.0f, br * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawEllipse (centre.x - br, centre.y - br, br * 2.0f, br * 2.0f, 1.0f);

    // metal body (pre-rendered brushed aluminium with knurled rim)
    const float r = radius * 0.80f;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - r - 1.0f, centre.y - r + 2.0f, r * 2.0f + 2.0f, r * 2.0f + 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (centre.x - r - 2.5f, centre.y - r + 3.0f, r * 2.0f + 5.0f, r * 2.0f + 5.0f);

    {
        static const juce::Image knobImg = juce::ImageCache::getFromMemory (BinaryData::knob_png, BinaryData::knob_pngSize);
        if (knobImg.isValid())
        {
            const float sc = (r * 2.0f) / (float) knobImg.getWidth();
            const auto tf = juce::AffineTransform::translation (-0.5f * (float) knobImg.getWidth(), -0.5f * (float) knobImg.getHeight())
                                .scaled (sc)
                                .rotated (angle)
                                .translated (centre.x, centre.y);
            g.setOpacity (1.0f);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImageTransformed (knobImg, tf, false);
        }
    }
}

int SatLookAndFeel::getSliderThumbRadius (juce::Slider& s)
{
    if (s.getSliderStyle() == juce::Slider::LinearVertical)
    {
        const int boxH = s.getTextBoxPosition() == juce::Slider::NoTextBox ? 0 : s.getTextBoxHeight();
        return juce::jmax (6, juce::roundToInt ((float) (s.getHeight() - boxH) * 0.105f));
    }

    return juce::LookAndFeel_V4::getSliderThumbRadius (s);
}

void SatLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float, float,
                                       const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    const bool vertical = (style == juce::Slider::LinearVertical);

    if (vertical)
    {
        static const juce::Image slotImg = juce::ImageCache::getFromMemory (BinaryData::fader_slot_png, BinaryData::fader_slot_pngSize);
        static const juce::Image capImg  = juce::ImageCache::getFromMemory (BinaryData::fader_cap_png,  BinaryData::fader_cap_pngSize);

        const float r = (float) getSliderThumbRadius (slider);
        const float fullTop = (float) y - r;
        const float fullH = (float) height + 2.0f * r;
        const float cxm = (float) x + (float) width * 0.5f;
        const float k = fullH * 0.97f / 1565.0f;
        const float artW = 80.0f * k;
        const float artH = 1565.0f * k;
        const float artTop = fullTop + (fullH - artH) * 0.5f;
        const float pillHalf = 38.5f * k;

        // scale ticks on both sides of the slot
        for (int i = 0; i < 21; ++i)
        {
            const float t = (float) i / 20.0f;
            const bool major = (i % 5 == 0);
            const float ty = (float) y + t * (float) height;
            const float len = major ? 11.0f : 8.0f;
            g.setColour (juce::Colour (0xffb2584a).withAlpha (major ? 0.85f : 0.55f));
            g.fillRect (cxm - pillHalf - 3.0f - len, ty - 0.5f, len, 1.0f);
            g.fillRect (cxm + pillHalf + 3.0f, ty - 0.5f, len, 1.0f);
        }

        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        if (slotImg.isValid())
            g.drawImage (slotImg, juce::Rectangle<float> (cxm - artW * 0.5f, artTop, artW, artH));

        if (capImg.isValid())
        {
            const float capW = 200.0f * k;
            const float capH = 317.0f * k;
            g.drawImage (capImg, juce::Rectangle<float> (cxm - capW * 0.5f, sliderPos - capH * 0.5426f, capW, capH));
        }
        return;
    }

    juce::Rectangle<float> groove;

    if (vertical)
        groove = juce::Rectangle<float> ((float) x + width * 0.5f - 2.5f, (float) y + 8.0f, 5.0f, (float) height - 16.0f);
    else
        groove = juce::Rectangle<float> ((float) x + 8.0f, (float) y + height * 0.5f - 2.5f, (float) width - 16.0f, 5.0f);

    // ticks on both sides of the track
    {
        const int n = vertical ? 21 : 31;
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i / (float) (n - 1);
            const bool major = (i % 5 == 0);
            if (vertical)
            {
                const float ty = groove.getY() + t * groove.getHeight();
                const float len = major ? 11.0f : 8.0f;
                g.setColour (juce::Colour (0xffb2584a).withAlpha (major ? 0.85f : 0.55f));
                g.fillRect (groove.getX() - 3.0f - len, ty - 0.5f, len, 1.0f);
                g.fillRect (groove.getRight() + 3.0f, ty - 0.5f, len, 1.0f);
            }
            else
            {
                const float tx = groove.getX() + t * groove.getWidth();
                const float len = major ? 7.0f : 5.0f;
                g.setColour (juce::Colour (0xff8f9298).withAlpha (major ? 0.85f : 0.55f));
                g.fillRect (tx - 0.5f, groove.getY() - 4.0f - len, 1.0f, len);
                g.fillRect (tx - 0.5f, groove.getBottom() + 4.0f, 1.0f, len);
            }
        }
    }

    g.setColour (juce::Colour (0xff030404));
    g.fillRoundedRectangle (groove.expanded (1.5f), 4.0f);
    g.setColour (juce::Colour (0xff17181a));
    g.fillRoundedRectangle (groove, 2.5f);

    juce::Rectangle<float> filled = groove;
    if (vertical)
        filled.setTop (sliderPos);
    else
        filled.setRight (sliderPos);

    const juce::Colour peach (0xfff0a878);
    g.setColour (peach.withAlpha (0.18f));
    g.fillRoundedRectangle (filled.expanded (1.5f), 3.5f);
    g.setColour (peach);
    g.fillRoundedRectangle (filled, 2.5f);

    const float cx = vertical ? groove.getCentreX() : sliderPos;
    const float cy = vertical ? sliderPos : groove.getCentreY();
    const float tw = (vertical ? 30.0f : 15.0f) * uiScale;
    const float th = (vertical ? 16.0f : 30.0f) * uiScale;
    juce::Rectangle<float> thumb (cx - tw * 0.5f, cy - th * 0.5f, tw, th);

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (thumb.translated (0.0f, 2.0f), 3.5f);

    juce::ColourGradient tg (juce::Colour (0xfff4f4f5), thumb.getX(), thumb.getY(),
                             juce::Colour (0xff9b9da3), thumb.getX(), thumb.getBottom(), false);
    g.setGradientFill (tg);
    g.fillRoundedRectangle (thumb, 3.5f);
    g.setColour (juce::Colour (0xff1a1b1d));
    g.drawRoundedRectangle (thumb, 3.5f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawRoundedRectangle (thumb.reduced (1.2f), 2.8f, 0.8f);

    g.setColour (juce::Colour (0xff3a3b3f));
    if (vertical)
        g.fillRect (thumb.getX() + 4.0f, thumb.getCentreY() - 0.75f, thumb.getWidth() - 8.0f, 1.5f);
    else
        g.fillRect (thumb.getCentreX() - 0.75f, thumb.getY() + 4.0f, 1.5f, thumb.getHeight() - 8.0f);
}

void SatLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool, bool)
{
    auto b = button.getLocalBounds().toFloat();

    if (button.getComponentID() == "led")
    {
        const bool on = ! button.getToggleState();
        const float d = juce::jlimit (7.0f, 20.0f, b.getHeight() * 0.58f);
        auto led = juce::Rectangle<float> (b.getX() + 4.0f, b.getCentreY() - d * 0.5f, d, d);

        const juce::Colour ledGreen = ledOnColour;

        if (on)
        {
            g.setColour (ledGreen.withAlpha (0.28f));
            g.fillEllipse (led.expanded (3.0f));
        }

        const auto ledImg = getLedImage (on);
        if (ledImg.isValid())
        {
            g.setOpacity (1.0f);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (ledImg, led.expanded (d * 0.16f), juce::RectanglePlacement::centred);
        }
        else
        {
            juce::ColourGradient lg (on ? juce::Colour (0xffc4ffd2) : juce::Colour (0xff8a8e92), led.getCentreX() - 2.0f, led.getY() + 2.0f,
                                     on ? juce::Colour (0xff1f9d49) : ledOffColour.darker (0.6f), led.getRight(), led.getBottom(), true);
            g.setGradientFill (lg);
            g.fillEllipse (led);
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.drawEllipse (led, 1.0f);
        }

        g.setColour (button.getProperties().getWithDefault ("onLight", false) ? juce::Colour (0xff1f2022) : textColour);
        g.setFont (juce::FontOptions (14.0f * uiScale));
        g.drawFittedText (button.getButtonText(), b.withTrimmedLeft (d + 12.0f * uiScale).toNearestInt(),
                          juce::Justification::centredLeft, 1, 0.7f);
    }
    else
    {
        const bool on = button.getToggleState();
        auto br = b.reduced (1.0f);
        juce::ColourGradient bgr (on ? juce::Colour (0xffffb067) : juce::Colour (0xff34343a), br.getX(), br.getY(),
                                  on ? juce::Colour (0xffd9742a) : juce::Colour (0xff1a1a1e), br.getX(), br.getBottom(), false);
        g.setGradientFill (bgr);
        g.fillRoundedRectangle (br, 5.0f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (br.reduced (1.0f), 4.0f, 1.0f);
        g.setColour (on ? juce::Colour (0xff7a3d0e) : borderColour);
        g.drawRoundedRectangle (br, 5.0f, 1.0f);
        g.setColour (on ? juce::Colour (0xff2a1500) : textColour);
        g.setFont (14.0f * uiScale);
        g.drawFittedText (button.getButtonText(), b.reduced (2.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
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
    const float sc = (float) getWidth() / 577.0f;
    return getLocalBounds().toFloat().withTrimmedLeft (46.0f * sc).withTrimmedRight (20.0f * sc)
                                     .withTrimmedTop (96.0f * sc).withTrimmedBottom (22.0f * sc);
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
    float bestDist = 14.0f * ((float) getWidth() / 577.0f);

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
    if (bypassRect.contains (e.position))
    {
        if (onBypassToggle)
            onBypassToggle();
        return;
    }

    if (spectrumRect.contains (e.position))
    {
        showSpectrum = ! showSpectrum;
        repaint();
        return;
    }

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
    const float sc = (float) getWidth() / 577.0f;
    auto S = [sc] (float v) { return v * sc; };

    auto full = getLocalBounds().toFloat();
    paintPanelBackground (g, full);
    g.setColour (borderColour);
    g.drawRoundedRectangle (full.reduced (0.5f), 8.0f, 1.5f);

    const float headH = S (30.0f);
    const float bandH = S (58.0f);

    // ---- header: EQ title, BYPASS / SPECTRUM toggles
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (S (16.0f), juce::Font::bold));
    g.drawText ("EQ", juce::Rectangle<float> (S (36.0f), 0.0f, S (40.0f), headH), juce::Justification::centredLeft);

    const bool bypassed = getValue ("eq_bypass") > 0.5f;
    bypassRect   = juce::Rectangle<float> (S (84.0f), S (6.0f), S (70.0f), S (18.0f));
    spectrumRect = juce::Rectangle<float> (S (160.0f), S (6.0f), S (86.0f), S (18.0f));

    g.setFont (juce::FontOptions (S (11.5f)));
    g.setColour (bypassed ? orangeColour : dimColour);
    g.drawText ("[ BYPASS ]", bypassRect, juce::Justification::centred);
    g.setColour (showSpectrum ? textColour : dimColour.darker (0.5f));
    g.drawText ("[ SPECTRUM ]", spectrumRect, juce::Justification::centred);

    // ---- band strip
    {
        auto row = juce::Rectangle<float> (S (1.0f), headH, full.getWidth() - S (2.0f), bandH);
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        g.fillRect (row);
        g.setColour (borderColour);
        g.drawHorizontalLine ((int) headH, S (1.0f), full.getRight() - S (1.0f));
        g.drawHorizontalLine ((int) (headH + bandH), S (1.0f), full.getRight() - S (1.0f));
    }

    const float cw = (full.getWidth() - S (12.0f)) / 4.0f;
    const char* typeShort[] = { "BELL", "LOW SHELF", "HIGH SHELF", "NOTCH", "HIGH PASS", "LOW PASS" };
    (void) typeShort;

    for (int b = 0; b < 4; ++b)
    {
        const juce::String n = juce::String (b + 1);
        const float L = S (6.0f) + (float) b * cw;
        const juce::Colour col = bandColours[b];

        if (b > 0)
        {
            g.setColour (borderColour);
            g.drawVerticalLine ((int) L, headH, headH + bandH);
        }

        // colour dot + number
        const float dotY = headH + S (18.0f);
        g.setColour (col.withAlpha (0.30f));
        g.fillEllipse (L + S (6.0f) - S (6.0f), dotY - S (6.0f), S (12.0f), S (12.0f));
        g.setColour (col);
        g.fillEllipse (L + S (6.0f) - S (3.6f), dotY - S (3.6f), S (7.2f), S (7.2f));

        g.setColour (col);
        g.setFont (juce::FontOptions (S (13.5f), juce::Font::bold));
        g.drawText (n, juce::Rectangle<float> (L + S (11.0f), dotY - S (9.0f), S (14.0f), S (18.0f)),
                    juce::Justification::centred);

        // readout box
        const float fr = getValue ("eq" + n + "_freq");
        const float ga = getValue ("eq" + n + "_gain");
        const int type = getType (b);

        auto rb = juce::Rectangle<float> (L + S (26.0f), headH + S (32.0f), S (84.0f), S (18.0f));
        g.setColour (juce::Colour (0xff0e1112).interpolatedWith (col, 0.14f));
        g.fillRoundedRectangle (rb, S (4.0f));
        g.setColour (col.withAlpha (0.28f));
        g.drawRoundedRectangle (rb.reduced (0.5f), S (4.0f), 1.0f);

        const juce::Font rf (juce::FontOptions (S (9.6f)));
        const juce::Colour bright = juce::Colour (0xfff2f2f4);
        const juce::Colour unit = juce::Colour (0xff8d929c);

        juce::String fv, fu;
        if (fr >= 1000.0f)
        {
            const float kv = fr / 1000.0f;
            fv = kv >= 10.0f ? juce::String (juce::roundToInt (kv)) : juce::String (kv, 1);
            fu = " kHz";
        }
        else
        {
            fv = juce::String (juce::roundToInt (fr));
            fu = " Hz";
        }

        juce::AttributedString as;
        as.setJustification (juce::Justification::centred);
        as.setWordWrap (juce::AttributedString::none);
        as.append (fv, rf, bright);
        as.append (fu, rf, unit);
        as.append ("  |  ", rf, unit.darker (0.5f));

        if (type < 3)
        {
            juce::String gs = juce::String (ga, 1);
            if (ga > 0.049f)
                gs = "+" + gs;
            as.append (gs, rf, bright);
            as.append (" dB", rf, unit);
        }
        else
        {
            as.append ("Q ", rf, unit);
            as.append (juce::String (getValue ("eq" + n + "_q"), 2), rf, bright);
        }
        as.draw (g, rb);

        // slope label above the selector
        g.setColour (juce::Colour (0xffc4c8d0));
        g.setFont (juce::FontOptions (S (8.5f)));
        g.drawText ("SLOPE", juce::Rectangle<float> (L + S (108.0f), headH + S (3.0f), S (32.0f), S (10.0f)),
                    juce::Justification::centred);
    }

    // ---- plot
    auto area = plotArea();
    g.setColour (plotColour);
    g.fillRoundedRectangle (area, S (3.0f));

    const float freqs[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    const char* names[] = { "20 Hz", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k Hz" };

    // minor vertical grid
    for (float decade : { 10.0f, 100.0f, 1000.0f, 10000.0f })
    {
        for (int m = 1; m <= 9; ++m)
        {
            const float f = decade * (float) m;
            if (f < 20.0f || f > 20000.0f)
                continue;
            bool major = false;
            for (float mf : freqs)
                if (std::abs (mf - f) < 0.5f)
                    major = true;

            g.setColour (major ? juce::Colour (0xff25353a) : juce::Colour (0xff152428));
            g.drawVerticalLine ((int) freqToX (f), area.getY(), area.getBottom());
        }
    }

    g.setFont (juce::FontOptions (S (9.5f)));
    for (float db : { -18.0f, -12.0f, -6.0f, 0.0f, 6.0f, 12.0f, 18.0f })
    {
        const float y = gainToY (db);
        g.setColour (db == 0.0f ? juce::Colour (0xff3a5058) : juce::Colour (0xff1d2d33));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
        g.setColour (dimColour);
        g.drawText (juce::String (db > 0 ? "+" : "") + juce::String ((int) db) + " dB",
                    juce::Rectangle<float> (S (1.0f), y - S (7.0f), S (42.0f), S (14.0f)), juce::Justification::centredRight);
    }

    for (int i = 0; i < 10; ++i)
    {
        const float x = freqToX (freqs[i]);
        const float lw = (i == 0 || i == 9) ? S (44.0f) : S (30.0f);
        const float lx = juce::jlimit (S (1.0f), (float) getWidth() - lw - S (1.0f), x - lw * 0.5f);
        g.setColour (dimColour);
        g.drawText (names[i], juce::Rectangle<float> (lx, area.getBottom() + S (4.0f), lw, S (14.0f)),
                    juce::Justification::centred);
    }

    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (area.toNearestInt());

        const double sr = proc.getSampleRate() > 0.0 ? proc.getSampleRate() : 44100.0;

        if (showSpectrum)
        {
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
                g.setColour (SatLookAndFeel::accent().withAlpha (0.16f));
                g.fillPath (sp);
            }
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

        {
            juce::Path under (curve);
            under.lineTo (area.getRight(), area.getBottom());
            under.lineTo (area.getX(), area.getBottom());
            under.closeSubPath();
            juce::ColourGradient ug (SatLookAndFeel::accent().withAlpha (0.30f), 0.0f, area.getY(),
                                     SatLookAndFeel::accent().withAlpha (0.05f), 0.0f, area.getBottom(), false);
            g.setGradientFill (ug);
            g.fillPath (under);
        }

        g.setColour (SatLookAndFeel::accent());
        g.strokePath (curve, juce::PathStrokeType (juce::jmax (2.0f, S (2.2f))));
    }

    // ---- nodes (may overhang the plot edges)
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (area.expanded (S (13.0f)).toNearestInt());

        for (int b = 0; b < 4; ++b)
        {
            const juce::String n = juce::String (b + 1);
            const float fr = getValue ("eq" + n + "_freq");
            const float ga = nodeGain (b);
            const float cx = freqToX (fr);
            const float cy = gainToY (ga);
            const bool active = (b == hoverNode || b == dragNode);
            const float rr = S (9.5f);

            g.setColour (nodeColours[b].withAlpha (active ? 0.38f : 0.20f));
            g.fillEllipse (cx - rr - S (3.5f), cy - rr - S (3.5f), (rr + S (3.5f)) * 2.0f, (rr + S (3.5f)) * 2.0f);
            g.setColour (juce::Colour (0xff0b1517));
            g.fillEllipse (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f);
            g.setColour (nodeColours[b]);
            g.drawEllipse (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f, juce::jmax (1.5f, S (1.8f)));
            g.setFont (juce::FontOptions (S (11.0f), juce::Font::bold));
            g.drawText (n, juce::Rectangle<float> (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f), juce::Justification::centred);
        }
    }

    for (int b = 0; b < 4; ++b)
    {
        if (! (b == hoverNode || b == dragNode))
            continue;

        const juce::String n = juce::String (b + 1);
        const float fr = getValue ("eq" + n + "_freq");
        const float ga = nodeGain (b);
        const float cx = freqToX (fr);
        const float cy = gainToY (ga);

        const char* typeNames[] = { "Bell", "Low Shelf", "High Shelf", "Notch", "High Pass", "Low Pass" };
        juce::String txt = juce::String (typeNames[juce::jlimit (0, 5, getType (b))]) + "  " + juce::String ((int) fr) + " Hz";
        if (getType (b) < 3)
            txt += "  " + juce::String (ga, 1) + " dB";
        txt += "  Q " + juce::String (getValue ("eq" + n + "_q"), 2);

        const float tw = S (200.0f);
        auto tb = juce::Rectangle<float> (cx - tw * 0.5f, cy - S (38.0f), tw, S (18.0f));
        tb = tb.withX (juce::jlimit (area.getX(), area.getRight() - tw, tb.getX()));
        if (tb.getY() < area.getY())
            tb = tb.withY (cy + S (14.0f));
        g.setColour (juce::Colour (0xdd0b1018));
        g.fillRoundedRectangle (tb, 4.0f);
        g.setColour (textColour);
        g.setFont (juce::FontOptions (S (11.0f)));
        g.drawText (txt, tb, juce::Justification::centred);
    }
}

//==============================================================================
void LevelMeter::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    paintPanelBackground (g, full);
    g.setColour (borderColour);
    g.drawRoundedRectangle (full.reduced (0.5f), 8.0f, 1.5f);

    const float sc = juce::jlimit (0.7f, 1.4f, full.getHeight() / 294.0f);

    g.setColour (textColour);
    g.setFont (juce::FontOptions (14.0f * sc));
    g.drawText (title, full.withHeight (34.0f * sc), juce::Justification::centred);

    auto area = full.withTrimmedTop (44.0f * sc).withTrimmedBottom (32.0f * sc)
                    .withTrimmedLeft (34.0f * sc).withTrimmedRight (10.0f * sc);

    g.setFont (juce::FontOptions (11.0f * sc));
    for (float db : { 0.0f, -3.0f, -6.0f, -9.0f, -12.0f, -16.0f, -24.0f, -32.0f, -40.0f, -48.0f, -60.0f })
    {
        const float y = meterY (db, area);
        g.setColour (juce::Colour (0xff2a2d2e));
        g.drawHorizontalLine ((int) y, area.getX() - 4.0f * sc, area.getX() - 1.0f);
        g.setColour (db == -9.0f ? textColour : dimColour);
        g.drawText (juce::String ((int) db),
                    juce::Rectangle<float> (area.getX() - 34.0f * sc, y - 7.0f * sc, 28.0f * sc, 14.0f * sc),
                    juce::Justification::centredRight);
    }

    const float gap = 6.0f * sc;
    const float barW = (area.getWidth() - gap) * 0.5f;
    const float levels[2] = { l, r };
    const char* names[2] = { "L", "R" };

    for (int i = 0; i < 2; ++i)
    {
        juce::Rectangle<float> bar (area.getX() + (float) i * (barW + gap), area.getY(), barW, area.getHeight());
        g.setColour (plotColour);
        g.fillRoundedRectangle (bar, 3.0f);

        const float top = meterY (levels[i], bar);
        const float segH = 3.0f * sc, segStep = 4.0f * sc;

        for (float y = bar.getBottom() - segStep; y >= bar.getY() - 0.5f; y -= segStep)
        {
            const float p = (y - bar.getY()) / bar.getHeight();
            juce::Colour col = p < 0.087f ? juce::Colour (0xffd9534a)
                             : p < 0.260f ? juce::Colour (0xffe8943a)
                             : p < 0.347f ? juce::Colour (0xffd8c444)
                                          : juce::Colour (0xff4fcf68);
            const bool lit = (y + segH * 0.5f) >= top;
            g.setColour (lit ? col : col.withAlpha (0.10f));
            g.fillRect (bar.getX() + 1.0f, y, bar.getWidth() - 2.0f, segH);
        }

        g.setColour (dimColour);
        g.setFont (juce::FontOptions (13.0f * sc));
        g.drawText (names[i], juce::Rectangle<float> (bar.getX() - 4.0f, bar.getBottom() + 5.0f * sc, bar.getWidth() + 8.0f, 18.0f * sc),
                    juce::Justification::centred);
    }
}

//==============================================================================
void WidthLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float pos, float startAngle, float endAngle, juce::Slider& s)
{
    static const juce::Image ringSrc = juce::ImageCache::getFromMemory (BinaryData::width_ring_png, BinaryData::width_ring_pngSize);
    static const juce::Image knobSrc = juce::ImageCache::getFromMemory (BinaryData::width_knob_png, BinaryData::width_knob_pngSize);

    if (! ringSrc.isValid() || ! knobSrc.isValid() || width < 4 || height < 4)
    {
        SatLookAndFeel::drawRotarySlider (g, x, y, width, height, pos, startAngle, endAngle, s);
        return;
    }

    constexpr float srcSize = 1024.0f;
    constexpr float cropX = 96.0f, cropY = 60.0f, cropW = 832.0f, cropH = 840.0f;
    constexpr float knobCx = 511.5f, knobCy = 512.5f;

    const float sc = juce::jmin ((float) width / cropW, (float) height / cropH);
    const int dim = juce::jmax (1, juce::roundToInt (srcSize * sc));

    if (dim != cachedDim || ! cachedRing.isValid() || ! cachedKnob.isValid())
    {
        cachedRing = ringSrc.rescaled (dim, dim, juce::Graphics::highResamplingQuality);
        cachedKnob = knobSrc.rescaled (dim, dim, juce::Graphics::highResamplingQuality);
        cachedDim = dim;
    }

    const float k = (float) dim / srcSize;
    const float ox = (float) x + ((float) width - cropW * k) * 0.5f - cropX * k;
    const float oy = (float) y + ((float) height - cropH * k) * 0.5f - cropY * k;

    g.drawImageAt (cachedRing, juce::roundToInt (ox), juce::roundToInt (oy));

    const float angle = startAngle + pos * (endAngle - startAngle);
    const auto tf = juce::AffineTransform::rotation (angle, knobCx * k, knobCy * k).translated (ox, oy);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (cachedKnob, tf, false);
}

void ScopeView::resized()
{
    if (mode != Vector || getWidth() < 4 || getHeight() < 4)
        return;

    auto fr = juce::ImageCache::getFromMemory (BinaryData::scope_frame_png, BinaryData::scope_frame_pngSize);
    auto gr = juce::ImageCache::getFromMemory (BinaryData::scope_grid_png, BinaryData::scope_grid_pngSize);

    frameImg = fr.isValid() ? fr.rescaled (getWidth(), getHeight(), juce::Graphics::highResamplingQuality) : juce::Image();

    const int gs = juce::jmax (4, juce::roundToInt ((float) getHeight() * 0.86f));
    gridImg = gr.isValid() ? gr.rescaled (gs, gs, juce::Graphics::highResamplingQuality) : juce::Image();
}

void ScopeView::paintVector (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float cx = b.getCentreX();
    const float cy = b.getCentreY();

    if (frameImg.isValid())
        g.drawImageAt (frameImg, 0, 0);
    else
    {
        g.setColour (plotColour);
        g.fillRoundedRectangle (b, 8.0f);
    }

    if (gridImg.isValid())
        g.drawImageAt (gridImg, juce::roundToInt (cx - (float) gridImg.getWidth() * 0.5f),
                                juce::roundToInt (cy - (float) gridImg.getHeight() * 0.5f));

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (b.reduced (b.getWidth() * 0.045f, b.getHeight() * 0.05f).toNearestInt());

    constexpr int N = SatEqCompLAudioProcessor::scopeSize;
    constexpr int mask = N - 1;
    constexpr int n = 384;
    const int pos = proc.scopeWritePos.load();

    const float A = 0.5f * (float) getHeight() * 0.86f * 0.843f;
    const float k = 0.5f * A;
    const float lw = juce::jlimit (0.8f, 1.8f, (float) getHeight() / 132.0f);

    using Buf = std::array<std::atomic<float>, N>;
    auto drawTrace = [&] (const Buf& bl, const Buf& br, juce::Colour c)
    {
        juce::Path path;
        for (int i = 0; i < n; ++i)
        {
            const size_t idx = (size_t) ((pos - n + i) & mask);
            const float l = bl[idx].load (std::memory_order_relaxed);
            const float r = br[idx].load (std::memory_order_relaxed);
            const float px = cx + (r - l) * k;
            const float py = cy - (l + r) * k;
            if (i == 0) path.startNewSubPath (px, py);
            else        path.lineTo (px, py);
        }
        g.setColour (c.withAlpha (0.16f));
        g.strokePath (path, juce::PathStrokeType (3.6f * lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.withAlpha (0.85f));
        g.strokePath (path, juce::PathStrokeType (1.3f * lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    const juce::Colour inCol  (0xffff9a3c);
    const juce::Colour outCol (0xff49b4ff);
    drawTrace (proc.scopeInL, proc.scopeInR, inCol);
    drawTrace (proc.scopeL, proc.scopeR, outCol);

    const float fs = juce::jlimit (8.0f, 14.0f, 9.5f * (float) getHeight() / 100.0f);
    g.setFont (juce::FontOptions (fs, juce::Font::bold));
    const float tx = b.getX() + b.getWidth() * 0.075f;
    const float ty = b.getY() + b.getHeight() * 0.075f;
    g.setColour (inCol);
    g.drawText ("IN", juce::Rectangle<float> (tx, ty, fs * 2.4f, fs * 1.3f), juce::Justification::centredLeft);
    g.setColour (outCol);
    g.drawText ("OUT", juce::Rectangle<float> (tx + fs * 2.2f, ty, fs * 3.2f, fs * 1.3f), juce::Justification::centredLeft);
}

void ScopeView::paint (juce::Graphics& g)
{
    if (mode == Vector)
    {
        paintVector (g);
        return;
    }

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
        g.setFont (13.0f * juce::jlimit (0.6f, 1.6f, (float) getHeight() / 84.0f));
        g.drawText (mode == Left ? "L" : "R", b.reduced (6.0f), juce::Justification::bottomLeft);
    }
}

//==============================================================================
BandSlopeSelector::BandSlopeSelector (juce::ComboBox& typeBox, juce::ComboBox& slopeBox, juce::Colour c, int bandIndex)
    : typeCombo (typeBox), slopeCombo (slopeBox), colour (c), band (bandIndex)
{
    setRepaintsOnMouseActivity (true);
}

juce::Rectangle<float> BandSlopeSelector::iconArea() const
{
    return getLocalBounds().toFloat().removeFromTop ((float) getHeight() * 0.74f);
}

juce::Rectangle<float> BandSlopeSelector::dotsArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop ((float) getHeight() * 0.74f);
}

void BandSlopeSelector::paint (juce::Graphics& g)
{
    auto btn = iconArea().reduced (0.5f);
    const int type = juce::jlimit (0, 5, typeCombo.getSelectedItemIndex());
    const int slope = juce::jlimit (0, 4, slopeCombo.getSelectedItemIndex());
    const bool slopeActive = type >= 4;

    const auto frame = getSlopeFrame (band);
    if (frame.isValid())
    {
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (frame, btn, juce::RectanglePlacement::centred);
    }
    else
    {
        juce::ColourGradient bg (colour.darker (0.3f), btn.getX(), btn.getY(),
                                 colour.darker (0.8f), btn.getX(), btn.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (btn, 5.0f);
    }

    if (isMouseOver())
    {
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillRoundedRectangle (btn.reduced (btn.getWidth() * 0.08f), 4.0f);
    }

    auto ic = btn.reduced (btn.getWidth() * 0.25f, btn.getHeight() * 0.29f);
    const float x0 = ic.getX(), x1 = ic.getRight(), yt = ic.getY(), yb = ic.getBottom();
    const float ym = ic.getCentreY(), xm = ic.getCentreX();

    juce::Path p;
    switch (type)
    {
        case 1:  p.startNewSubPath (x0, yt); p.lineTo (xm - 2.0f, yt);
                 p.cubicTo (xm + 1.0f, yt, xm - 1.0f, yb, xm + 2.0f, yb); p.lineTo (x1, yb); break;
        case 2:  p.startNewSubPath (x0, yb); p.lineTo (xm - 2.0f, yb);
                 p.cubicTo (xm + 1.0f, yb, xm - 1.0f, yt, xm + 2.0f, yt); p.lineTo (x1, yt); break;
        case 3:  p.startNewSubPath (x0, ym); p.lineTo (xm - 3.0f, ym);
                 p.quadraticTo (xm - 1.0f, ym, xm, yb); p.quadraticTo (xm + 1.0f, ym, xm + 3.0f, ym); p.lineTo (x1, ym); break;
        case 4:  p.startNewSubPath (x0, yb); p.quadraticTo (xm - 2.0f, yb, xm + 1.0f, ym); p.quadraticTo (xm + 3.0f, yt, x1, yt); break;
        case 5:  p.startNewSubPath (x0, yt); p.quadraticTo (xm - 3.0f, yt, xm - 1.0f, ym); p.quadraticTo (xm + 2.0f, yb, x1, yb); break;
        default: p.startNewSubPath (x0, yb);
                 p.cubicTo (xm - (x1 - x0) * 0.12f, yb, xm - (x1 - x0) * 0.22f, yt, xm, yt);
                 p.cubicTo (xm + (x1 - x0) * 0.22f, yt, xm + (x1 - x0) * 0.12f, yb, x1, yb); break;
    }
    g.setColour (juce::Colour (0xfff4f6f8));
    g.strokePath (p, juce::PathStrokeType (juce::jmax (1.6f, btn.getWidth() * 0.085f),
                                           juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto da = dotsArea();
    const float dd = juce::jmax (2.2f, getWidth() * 0.125f);
    const float dg = dd * 0.6f;
    const float total = 5.0f * dd + 4.0f * dg;
    float dx = da.getCentreX() - total * 0.5f;
    for (int i = 0; i < 5; ++i)
    {
        const bool lit = i <= slope;
        const float a = slopeActive ? 1.0f : 0.55f;
        const float dy = da.getCentreY() - dd * 0.5f;
        if (lit)
        {
            g.setColour (colour.withAlpha (0.30f * a));
            g.fillEllipse (dx - dd * 0.3f, dy - dd * 0.3f, dd * 1.6f, dd * 1.6f);
            g.setColour (colour.withAlpha (a));
        }
        else
        {
            g.setColour (juce::Colour (0xff3d4046));
        }
        g.fillEllipse (dx, dy, dd, dd);
        dx += dd + dg;
    }
}

void BandSlopeSelector::stepSlope (int dir)
{
    const int cur = juce::jlimit (0, 4, slopeCombo.getSelectedItemIndex());
    const int next = juce::jlimit (0, 4, cur + dir);
    if (next != cur)
        slopeCombo.setSelectedItemIndex (next, juce::sendNotificationSync);
    repaint();
}

void BandSlopeSelector::stepType (int dir)
{
    const int n = juce::jmax (1, typeCombo.getNumItems());
    const int cur = juce::jmax (0, typeCombo.getSelectedItemIndex());
    typeCombo.setSelectedItemIndex (((cur + dir) % n + n) % n, juce::sendNotificationSync);
    repaint();
}

void BandSlopeSelector::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    float d = w.deltaY * (w.isReversed ? -1.0f : 1.0f);
    if (d == 0.0f)
        return;

    if ((d > 0.0f) != (accum > 0.0f))
        accum = 0.0f;
    accum += d;

    if (std::abs (accum) < 0.2f)
        return;

    const int dir = accum > 0.0f ? 1 : -1;
    accum = 0.0f;

    if (e.position.y >= (float) getHeight() * 0.74f)
        stepSlope (dir);
    else
        stepType (dir);
}

void BandSlopeSelector::mouseDown (const juce::MouseEvent& e)
{
    if (e.position.y >= (float) getHeight() * 0.74f)
    {
        const float t = (e.position.x / (float) getWidth());
        slopeCombo.setSelectedItemIndex (juce::jlimit (0, 4, (int) (t * 5.0f)), juce::sendNotificationSync);
        repaint();
        return;
    }

    juce::PopupMenu m;
    for (int i = 0; i < typeCombo.getNumItems(); ++i)
        m.addItem (i + 1, typeCombo.getItemText (i), true, i == typeCombo.getSelectedItemIndex());

    juce::Component::SafePointer<BandSlopeSelector> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                     [safe] (int r)
                     {
                         if (safe != nullptr && r > 0)
                             safe->typeCombo.setSelectedItemIndex (r - 1, juce::sendNotificationSync);
                     });
}

//==============================================================================
void ModeSelector::init (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                         const juce::String& first, const juce::String& secondName)
{
    a = first;
    b = secondName;

    if (auto* param = apvts.getParameter (paramId))
    {
        attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v)
        {
            second = v > 0.5f;
            repaint();
        });
        attachment->sendInitialUpdate();
    }
}

void ModeSelector::mouseDown (const juce::MouseEvent&)
{
    if (attachment != nullptr)
        attachment->setValueAsCompleteGesture (second ? 0.0f : 1.0f);
}

void ModeSelector::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    juce::ColourGradient bg (juce::Colour (0xff34343a), r.getX(), r.getY(),
                             juce::Colour (0xff1a1a1e), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 1.0f);
    g.setColour (borderColour);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);

    auto textWidth = [] (const juce::String& t, float size)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (juce::Font (juce::FontOptions (size, juce::Font::bold)), t, 0.0f, 0.0f);
        return ga.getBoundingBox (0, -1, true).getWidth();
    };

    float fs = juce::jlimit (7.0f, 14.0f, (float) getHeight() * 0.6f);
    while (fs > 6.0f && textWidth (a, fs) + textWidth (b, fs) + fs * 1.0f > r.getWidth() - 6.0f)
        fs -= 0.5f;

    g.setFont (juce::FontOptions (fs, juce::Font::bold));

    const float wa = textWidth (a, fs), wb = textWidth (b, fs), sepW = fs * 1.0f;
    const float x0 = r.getCentreX() - (wa + sepW + wb) * 0.5f;
    auto left  = juce::Rectangle<float> (x0, r.getY(), wa + 1.0f, r.getHeight());
    auto mid   = juce::Rectangle<float> (x0 + wa, r.getY(), sepW, r.getHeight());
    auto right = juce::Rectangle<float> (x0 + wa + sepW, r.getY(), wb + 1.0f, r.getHeight());

    const juce::Colour hot (0xffffb067), cold (0xff8e9096);
    g.setColour (second ? cold : hot);
    g.drawText (a, left, juce::Justification::centredLeft, false);
    g.setColour (cold);
    g.drawText ("/", mid, juce::Justification::centred, false);
    g.setColour (second ? hot : cold);
    g.drawText (b, right, juce::Justification::centredLeft, false);
}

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
    label.setMinimumHorizontalScale (0.65f);

    parent.addAndMakeVisible (slider);
    parent.addAndMakeVisible (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
}

void KnobControl::setBoundsTop (juce::Rectangle<int> r, float scale)
{
    label.setBounds (r.removeFromTop (juce::jmax (12, juce::roundToInt (18.0f * scale))));
    slider.setBounds (r);
}

//==============================================================================
SatEqCompLAudioProcessorEditor::SatEqCompLAudioProcessorEditor (SatEqCompLAudioProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      eqDisplay (p),
      inMeter ("Input"),
      outMeter ("Output"),
      vectorView (p, ScopeView::Vector)
{
    setLookAndFeel (&laf);

    addAndMakeVisible (eqDisplay);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (vectorView);

    auto& ap = proc.apvts;
    const auto vert = juce::Slider::LinearVertical;
    const auto rot  = juce::Slider::RotaryHorizontalVerticalDrag;

    limGain.setup (*this, ap, "lim_gain", "Gain", vert);
    limThr.setup  (*this, ap, "lim_threshold", "Threshold", vert);
    limCeil.setup (*this, ap, "lim_ceiling", "Ceiling", vert);
    limAtk.setup  (*this, ap, "lim_lookahead", "Lookahead", rot);
    limRel.setup  (*this, ap, "lim_release", "Release", rot);
    {
        static const char* bandId[3] = { "low", "mid", "high" };
        static const char* modeA[3]  = { "Tape", "Tube", "Clip" };
        static const char* modeB[3]  = { "Tube", "Sat", "Tape" };

        for (int b = 0; b < 3; ++b)
        {
            const juce::String id = juce::String ("ms_") + bandId[b] + "_";
            msDrive[b].setup (*this, ap, id + "drive", "Drive", rot);
            msLevel[b].setup (*this, ap, id + "level", "Level", rot);
            msMode[b].init (ap, id + "mode", modeA[b], modeB[b]);
            addAndMakeVisible (msMode[b]);
            msSolo[b].setButtonText ("Solo");
            addAndMakeVisible (msSolo[b]);
            aMsSolo[b] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (ap, id + "solo", msSolo[b]);
        }

        msMix.setup  (*this, ap, "ms_mix", "Master Mix", rot);
        msTrim.setup (*this, ap, "ms_trim", "Trim", rot);
        msMix.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        msTrim.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        msResetBtn.setButtonText ("Reset");
        msResetBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0x00000000));
        msResetBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0x00000000));
        msResetBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff8e9096));
        msResetBtn.setColour (juce::TextButton::textColourOnId, juce::Colour (0xffe3b25c));
        msResetBtn.onClick = [this]
        {
            static const char* bandId[3] = { "low", "mid", "high" };
            static const char* suffix[4] = { "drive", "level", "solo", "mode" };
            juce::StringArray ids { "ms_mix", "ms_trim" };
            for (auto* bn : bandId)
                for (auto* sf : suffix)
                    ids.add (juce::String ("ms_") + bn + "_" + sf);

            for (auto& id : ids)
                if (auto* prm = proc.apvts.getParameter (id))
                {
                    prm->beginChangeGesture();
                    prm->setValueNotifyingHost (prm->getDefaultValue());
                    prm->endChangeGesture();
                }
        };
        addAndMakeVisible (msResetBtn);
        msMix.slider.setPopupDisplayEnabled (true, true, this);
        msTrim.slider.setPopupDisplayEnabled (true, true, this);
    }
    widthCtl.setup (*this, ap, "stereo_width", "Stereo Width", rot);
    widthCtl.slider.setRotaryParameters (juce::MathConstants<float>::pi * (7.0f / 6.0f),
                                         juce::MathConstants<float>::pi * (17.0f / 6.0f), true);
    widthCtl.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    widthCtl.slider.setDoubleClickReturnValue (true, 1.0);
    widthCtl.slider.setLookAndFeel (&widthLaf);
    widthCtl.label.setVisible (false);

    for (auto* k : { &limGain, &limThr, &limCeil, &msDrive[0], &msDrive[1], &msDrive[2], &msTrim })
    {
        k->slider.setTextValueSuffix (" dB");
        k->slider.setNumDecimalPlacesToDisplay (2);
    }
    for (auto* k : { &limAtk, &limRel })
    {
        k->slider.setTextValueSuffix (" ms");
        k->slider.setNumDecimalPlacesToDisplay (k == &limAtk ? 2 : 1);
    }
    for (auto* k : { &msLevel[0], &msLevel[1], &msLevel[2], &msMix, &widthCtl })
    {
        k->slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
        k->slider.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
    }
    for (auto* k : { &limGain, &limThr, &limCeil, &limAtk, &limRel, &msDrive[0], &msDrive[1], &msDrive[2],
                     &msLevel[0], &msLevel[1], &msLevel[2], &msMix, &msTrim, &widthCtl })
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
    bypassAllBtn.getProperties().set ("onLight", true);
    setupToggle (widthBypassBtn, "", true);

    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    aEq   = std::make_unique<BA> (ap, "eq_bypass", eqBypassBtn);
    aSat  = std::make_unique<BA> (ap, "sat_bypass", satBypassBtn);
    aLim  = std::make_unique<BA> (ap, "lim_bypass", limBypassBtn);
    aSoft = std::make_unique<BA> (ap, "lim_softclip", softClipBtn);
    aAll  = std::make_unique<BA> (ap, "bypass_all", bypassAllBtn);
    aWidth = std::make_unique<BA> (ap, "width_bypass", widthBypassBtn);

    eqDisplay.onBypassToggle = [this] { eqBypassBtn.triggerClick(); };

    {
        const juce::StringArray types { "BELL", "LOW SHELF", "HIGH SHELF", "NOTCH", "HIGH PASS", "LOW PASS" };
        const juce::StringArray slopes { "0", "12", "24", "36", "48" };
        const juce::StringArray mods { "EQ", "Multiband Sat", "Limiter", "Width" };
        using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

        for (int b = 0; b < 4; ++b)
        {
            const juce::String n = juce::String (b + 1);

            bandLabel[b].setText (n, juce::dontSendNotification);
            bandLabel[b].setJustificationType (juce::Justification::centred);
            bandLabel[b].setColour (juce::Label::textColourId, SatLookAndFeel::accent());

            typeCombo[b].setComponentID ("eqtype");
            typeCombo[b].setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff101214).interpolatedWith (bandColours[b], 0.16f));
            typeCombo[b].setColour (juce::ComboBox::outlineColourId, bandColours[b].withAlpha (0.35f));
            typeCombo[b].setColour (juce::ComboBox::textColourId, bandColours[b]);
            typeCombo[b].setColour (juce::ComboBox::arrowColourId, bandColours[b]);
            typeCombo[b].addItemList (types, 1);
            slopeCombo[b].addItemList (slopes, 1);
            slotCombo[b].addItemList (mods, 1);
            addAndMakeVisible (typeCombo[b]);
            addChildComponent (slopeCombo[b]);
            addAndMakeVisible (slotCombo[b]);

            aType[b]  = std::make_unique<CA> (ap, "eq" + n + "_type", typeCombo[b]);
            aSlope[b] = std::make_unique<CA> (ap, "eq" + n + "_slope", slopeCombo[b]);
            aSlot[b]  = std::make_unique<CA> (ap, "slot" + n, slotCombo[b]);

            slotLed[b].setComponentID ("led");
            addAndMakeVisible (slotLed[b]);

            slotCombo[b].onChange = [this, b] { onSlotChanged (b); };
            lastSlot[b] = slotCombo[b].getSelectedItemIndex();
            slopeCombo[b].setVisible (false);

            bandSel[b] = std::make_unique<BandSlopeSelector> (typeCombo[b], slopeCombo[b], bandColours[b], b);
            addAndMakeVisible (*bandSel[b]);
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
    setResizeLimits (768, 432, 1344, 756);
    getConstrainer()->setFixedAspectRatio (16.0 / 9.0);
    setSize (1024, 576);

    startTimerHz (30);
}

SatEqCompLAudioProcessorEditor::~SatEqCompLAudioProcessorEditor()
{
    stopTimer();
    widthCtl.slider.setLookAndFeel (nullptr);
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
    auto* w = new juce::AlertWindow ("Save Preset", "Preset name:",
                                     juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", "", "");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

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
    g.setFont (juce::FontOptions (18.0f * (float) getWidth() / 1024.0f, juce::Font::bold));
    g.drawText (title, f.withTrimmedLeft (led ? 40.0f * (float) getWidth() / 1024.0f : 14.0f)
                       .withHeight (36.0f * (float) getWidth() / 1024.0f),
                juce::Justification::centredLeft);
}

void SatEqCompLAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float s = (float) getWidth() / 1024.0f;
    auto R = [s] (float x, float y, float w, float h)
    {
        return juce::Rectangle<int> (juce::roundToInt (x * s), juce::roundToInt (y * s),
                                     juce::roundToInt (w * s), juce::roundToInt (h * s));
    };

    {
        juce::ColourGradient bg (juce::Colour (0xff131615), 0.0f, 0.0f,
                                 juce::Colour (0xff080909), 0.0f, (float) getHeight(), false);
        g.setGradientFill (bg);
        g.fillAll();
    }

    const float k = (float) getWidth() / 1344.0f;
    auto putImage = [&g] (const void* data, int size, float x, float y, float w, float h)
    {
        auto img = juce::ImageCache::getFromMemory (data, size);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (img, juce::roundToInt (x), juce::roundToInt (y), juce::roundToInt (w), juce::roundToInt (h),
                     0, 0, img.getWidth(), img.getHeight());
    };

    const float hh = 88.0f * k;
    putImage (BinaryData::header_fill_png, BinaryData::header_fill_pngSize, 24.0f * k, 0.0f, 1296.0f * k, hh);
    {
        juce::ColourGradient hg (juce::Colours::black.withAlpha (0.0f), 430.0f * k, 0.0f,
                                 juce::Colours::black.withAlpha (0.165f), 1208.0f * k, 0.0f, false);
        g.setGradientFill (hg);
        g.fillRect (24.0f * k, 0.0f, 1296.0f * k, hh);
    }
    putImage (BinaryData::header_logo_png, BinaryData::header_logo_pngSize, 24.0f * k, 0.0f, 406.0f * k, hh);
    {
        const auto logoImg = juce::ImageCache::getFromMemory (BinaryData::header_diamond_png, BinaryData::header_diamond_pngSize);
        const float aspect = logoImg.isValid() ? (float) logoImg.getHeight() / (float) logoImg.getWidth() : 0.5646f;
        const float dw = 116.0f * k, dh = dw * aspect;
        putImage (BinaryData::header_diamond_png, BinaryData::header_diamond_pngSize,
                  1257.0f * k - dw * 0.5f, 44.0f * k - dh * 0.5f, dw, dh);
    }
    putImage (BinaryData::wood_left_png, BinaryData::wood_left_pngSize, 0.0f, 0.0f, 24.0f * k, (float) getHeight());
    putImage (BinaryData::wood_right_png, BinaryData::wood_right_pngSize, 1320.0f * k, 0.0f, 24.0f * k, (float) getHeight());



    drawPanel (g, R (27, 72, 175, 438), "LIMITER", true);
    drawPanel (g, R (502, 332, 495, 178), "MULTIBAND SATURATOR", true);

    {
        const juce::Colour gold (0xffe3b25c);
        static const char* titles[3] = { "LOW", "MID", "HIGH" };
        static const char* xo[3]     = { "Crossover: 150 Hz", "Crossover: 2.5 kHz", "" };

        for (int i = 0; i < 3; ++i)
        {
            const float left = 506.0f + (float) i * 132.0f;
            g.setColour (gold);
            g.setFont (juce::FontOptions (14.0f * s, juce::Font::bold));
            g.drawText (titles[i], R (left, 372, 131, 16), juce::Justification::centred);
            g.setColour (dimColour);
            g.setFont (juce::FontOptions (10.5f * s));
            g.drawText (xo[i], R (left, 388, 131, 14), juce::Justification::centred);

            g.setColour (borderColour);
            g.drawVerticalLine (juce::roundToInt ((left + 131.0f) * s), 374.0f * s, 506.0f * s);
        }

        g.setColour (dimColour);
        g.setFont (juce::FontOptions (10.5f * s));
        g.drawText ("Wet", R (908, 428, 40, 12), juce::Justification::centredLeft);
        g.drawText ("Dry", R (952, 428, 40, 12), juce::Justification::centredRight);
    }

    auto vp = R (224, 332, 270, 178);
    drawPanel (g, vp, "VECTORSCOPE / WIDTH", true);

    auto bar = R (27, 526, 970, 34).toFloat();
    if (bottomBarImg.isValid())
    {
        g.drawImageAt (bottomBarImg, juce::roundToInt (bar.getX()), juce::roundToInt (bar.getY()));
    }
    else
    {
        paintPanelBackground (g, bar);
        g.setColour (borderColour);
        g.drawRoundedRectangle (bar.reduced (0.5f), 8.0f, 1.5f);
    }


    {
        paintPanelBackground (g, R (330, 14, 580, 42).toFloat());
        g.setColour (borderColour);
        g.drawVerticalLine (juce::roundToInt (668.0f * s), 22.0f * s, 48.0f * s);
        g.drawVerticalLine (juce::roundToInt (816.0f * s), 22.0f * s, 48.0f * s);
    }

    g.setColour (juce::Colour (0xff1f2022));
    g.setFont (juce::FontOptions (14.5f * s));
    g.drawText ("Order:", R (196, 531, 76, 24), juce::Justification::centredRight);
    for (int i = 0; i < 3; ++i)
        g.drawText (">", R (288.0f + (float) i * 156.0f + 134.0f, 531, 22, 24), juce::Justification::centred);
}

void SatEqCompLAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / 1024.0f;
    auto R = [s] (float x, float y, float w, float h)
    {
        return juce::Rectangle<int> (juce::roundToInt (x * s), juce::roundToInt (y * s),
                                     juce::roundToInt (w * s), juce::roundToInt (h * s));
    };

    laf.setUiScale (s);
    widthLaf.setUiScale (s);

    {
        auto barImg = juce::ImageCache::getFromMemory (BinaryData::bottom_bar_png, BinaryData::bottom_bar_pngSize);
        const auto br = R (27, 526, 970, 34);
        bottomBarImg = (barImg.isValid() && br.getWidth() > 4 && br.getHeight() > 4)
                           ? barImg.rescaled (br.getWidth(), br.getHeight(), juce::Graphics::highResamplingQuality)
                           : juce::Image();
    }

    {
        const int tbH = juce::jmax (12, juce::roundToInt (18.0f * s));
        for (auto* k : { &limAtk, &limRel })
            k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (36, juce::roundToInt (70.0f * s)), tbH);
        for (int b = 0; b < 3; ++b)
        {
            msDrive[b].slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (34, juce::roundToInt (58.0f * s)), juce::jmax (11, juce::roundToInt (16.0f * s)));
            msLevel[b].slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (34, juce::roundToInt (58.0f * s)), juce::jmax (11, juce::roundToInt (16.0f * s)));
        }
        for (auto* k : { &limGain, &limThr, &limCeil })
            k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (34, juce::roundToInt (56.0f * s)), tbH);
        widthCtl.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (36, juce::roundToInt (60.0f * s)),
                                         juce::jmax (12, juce::roundToInt (20.0f * s)));
    }

    eqDisplay.setBounds (R (224, 72, 577, 242));
    eqBypassBtn.setBounds (R (230, 75, 24, 24));

    inMeter.setBounds (R (823, 72, 75, 240));
    outMeter.setBounds (R (921, 72, 76, 240));

    limBypassBtn.setBounds (R (37, 79, 24, 24));
    limGain.setBoundsTop (R (28, 112, 56, 232), s);
    limThr.setBoundsTop (R (86, 112, 56, 232), s);
    limCeil.setBoundsTop (R (144, 112, 56, 232), s);
    limAtk.setBoundsTop (R (33, 352, 72, 98), s);
    limRel.setBoundsTop (R (125, 352, 72, 98), s);
    softClipBtn.setBounds (R (60, 466, 110, 28));

    satBypassBtn.setBounds (R (512, 339, 24, 24));
    msResetBtn.setBounds (R (770, 341, 46, 20));
    for (int b = 0; b < 3; ++b)
    {
        const float left = 506.0f + (float) b * 132.0f;
        msDrive[b].setBoundsTop (R (left + 2.0f, 404, 62, 80), s);
        msLevel[b].setBoundsTop (R (left + 67.0f, 404, 62, 80), s);
        msSolo[b].setBounds (R (left + 3.0f, 486, 46, 20));
        msMode[b].setBounds (R (left + 53.0f, 486, 76, 20));
    }
    msMix.setBoundsTop (R (906, 372, 86, 56), s);
    msTrim.setBoundsTop (R (906, 446, 86, 60), s);

    vectorView.setBounds (R (231, 377, 124, 114));
    widthCtl.label.setBounds (R (360, 372, 130, 16));
    widthCtl.slider.setBounds (R (360, 372, 130, 134));

    bypassAllBtn.setBounds (R (40, 531, 140, 24));
    widthBypassBtn.setBounds (R (234, 339, 24, 24));

    for (int b = 0; b < 4; ++b)
    {
        const float gx = 224.0f + 6.0f + (float) b * ((577.0f - 12.0f) / 4.0f);
        typeCombo[b].setBounds (R (gx + 26.0f, 72.0f + 37.0f, 84, 22));
        bandSel[b]->setBounds (R (gx + 113.0f, 72.0f + 43.0f, 24, 40));
        slotLed[b].setBounds (R (288.0f + (float) b * 156.0f, 531, 24, 24));
        slotCombo[b].setBounds (R (288.0f + (float) b * 156.0f + 30.0f, 531, 104, 24));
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
        bandSel[b]->repaint();

    trackUndo();

    eqDisplay.repaint();
    vectorView.repaint();
    repaint (0, getHeight() - juce::roundToInt (50.0f * (float) getWidth() / 1024.0f), getWidth(),
             juce::roundToInt (50.0f * (float) getWidth() / 1024.0f));
}
