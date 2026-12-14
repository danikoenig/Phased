#include "Look.h"

using namespace PhColours;
using namespace juce;

PhLookAndFeel::PhLookAndFeel()
{
    setTheme (theme);
}

void PhLookAndFeel::setTheme (const PhColours::Theme* t)
{
    theme = t;
    PH_LOCALS (*theme);
    setColour (Slider::textBoxTextColourId, text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, blue.withAlpha (0.4f));
    setColour (Label::textColourId, text);
    setColour (TextEditor::highlightColourId, blue.withAlpha (0.35f));
    setColour (CaretComponent::caretColourId, text);
    setColour (TooltipWindow::backgroundColourId, card);
    setColour (TooltipWindow::textColourId, text);
}

Label* PhLookAndFeel::createSliderTextBox (Slider& s)
{
    PH_LOCALS (*theme);
    const bool small = (bool) s.getProperties().getWithDefault ("small", false);
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (phFont (*theme, small ? 11.0f : 14.0f, true));
    l->setJustificationType (Justification::centred);
    l->setColour (Label::textColourId, text);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (TextEditor::backgroundColourId, inset);
    l->setColour (TextEditor::textColourId, text);
    l->setColour (TextEditor::outlineColourId, textDim);
    return l;
}

void PhLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, Slider& s)
{
    PH_LOCALS (*theme);
    const bool small = (bool) s.getProperties().getWithDefault ("small", false);
    const float glow = (float) (double) s.getProperties().getWithDefault ("glow", 0.2);
    const Colour col = Colour::fromString (s.getProperties().getWithDefault ("tint", blue.toString()).toString());
    const auto label = s.getProperties().getWithDefault ("label", "").toString();
    const bool hover = s.isMouseOverOrDragging();
    const bool dim = ! s.isEnabled();

    auto bounds = Rectangle<int> (x, y, w, h).toFloat();
    const float labelH = small ? 12.0f : 16.0f;
    g.setColour (dim ? textDim.withAlpha (0.45f) : textDim);
    g.setFont (phFont (*theme, small ? 9.0f : 10.5f, true));
    g.drawText (label, bounds.removeFromTop (labelH), Justification::centred);

    const float pad = small ? 5.0f : 16.0f;   // Rand fuers Leuchten
    const float size = jmin (bounds.getWidth(), bounds.getHeight()) - 2.0f * pad;
    auto r = Rectangle<float> (size, size).withCentre (bounds.getCentre());
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float lineW = jmax (small ? 2.5f : 4.0f, size * 0.07f);
    const float arcR = radius - lineW * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float gl = dim ? 0.0f : glow;

    // Halo
    for (int i = 0; i < 5; ++i)
    {
        g.setColour (col.withAlpha ((0.04f + 0.5f * gl) * (0.22f - (float) i * 0.04f)));
        g.drawEllipse (r.expanded ((float) i * size * 0.014f + 2.0f), lineW * 0.8f);
    }

    // Track und Wertring
    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (knobTrack);
    g.strokePath (track, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
    if (angle > startAngle + 0.01f)
    {
        Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        const Colour vc = dim ? textDim : col;
        g.setColour (vc.withAlpha (0.10f + 0.20f * gl));
        g.strokePath (val, PathStrokeType (lineW * 2.2f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (vc.withAlpha (0.20f + 0.25f * gl));
        g.strokePath (val, PathStrokeType (lineW * 1.5f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (vc);
        g.strokePath (val, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // feine Skala (Dark-Theme)
    if (theme->ticks && ! small)
    {
        const int n = 30;
        for (int i = 0; i <= n; ++i)
        {
            const float a = startAngle + (float) i / (float) n * (endAngle - startAngle);
            const bool major = (i % 5 == 0);
            const float r0 = radius + 4.0f, r1 = r0 + (major ? 6.0f : 3.0f);
            g.setColour (textDim.withAlpha (major ? 0.9f : 0.5f));
            g.drawLine (c.x + std::sin (a) * r0, c.y - std::cos (a) * r0,
                        c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, major ? 1.4f : 0.9f);
        }
    }

    // Koerper
    const float bodyR = arcR - lineW * 1.7f;
    auto body = Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (c);
    g.setGradientFill (ColourGradient (knobBody.brighter (hover ? 0.3f : 0.18f), body.getX(), body.getY(),
                                       knobBody.darker (0.45f), body.getRight(), body.getBottom(), false));
    g.fillEllipse (body);
    g.setGradientFill (ColourGradient (col.withAlpha (0.0f), c.x, c.y,
                                       col.withAlpha (jmin (0.8f, 0.03f + 0.55f * gl)), c.x + bodyR, c.y, true));
    g.fillEllipse (body);
    g.setColour (text.withAlpha (theme->ticks ? 0.30f : 0.07f));
    g.drawEllipse (body.reduced (0.5f), theme->ticks ? 1.6f : 1.0f);

    // Zeiger
    const float px = c.x + std::sin (angle) * bodyR * 0.80f, py = c.y - std::cos (angle) * bodyR * 0.80f;
    const float qx = c.x + std::sin (angle) * bodyR * 0.30f, qy = c.y - std::cos (angle) * bodyR * 0.30f;
    g.setColour (col.withAlpha (0.35f + 0.3f * gl));
    g.drawLine (qx, qy, px, py, small ? 4.5f : 8.0f);
    g.setColour (text);
    g.drawLine (qx, qy, px, py, small ? 2.2f : 3.6f);
}

void PhLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    PH_LOCALS (*theme);
    const float rad = theme->radius;
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool active = (bool) b.getProperties().getWithDefault ("active", false);
    const Colour col = Colour::fromString (b.getProperties().getWithDefault ("tint", blue.toString()).toString());

    g.setColour (down ? btnHover.brighter (0.15f) : highlighted ? btnHover : btn);
    g.fillRoundedRectangle (r, rad);
    if (active)
    {
        g.setColour (col.withAlpha (0.14f));
        g.fillRoundedRectangle (r, rad);
    }
    g.setColour (active ? col : cardBorder.brighter (0.15f));
    g.drawRoundedRectangle (r, rad, 1.2f);
}

void PhLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    PH_LOCALS (*theme);
    auto r = b.getLocalBounds().toFloat();
    const bool active = (bool) b.getProperties().getWithDefault ("active", false);
    const float s = (float) b.getHeight() / 44.0f;
    const auto label = b.getProperties().getWithDefault ("label", "").toString();
    const auto state = b.getProperties().getWithDefault ("state", "").toString();

    if (label.isEmpty())
    {
        g.setColour (btnText.withAlpha (0.92f));
        g.setFont (phFont (*theme, juce::jmax (11.0f * s, 0.5f * (float) b.getHeight()), true));
        g.drawText (b.getButtonText(), r, Justification::centred);
        return;
    }
    g.setColour (btnTextDim);
    g.setFont (phFont (*theme, 9.5f * s, true));
    g.drawText (label, r.withTrimmedTop (6.0f * s).withHeight (12.0f * s), Justification::centred);
    g.setColour (active ? btnText : btnTextDim.interpolatedWith (btnText, 0.2f));
    g.setFont (phFont (*theme, 14.0f * s, true));
    g.drawText (state, r.withTrimmedTop (19.0f * s).withHeight (19.0f * s), Justification::centred);
}
