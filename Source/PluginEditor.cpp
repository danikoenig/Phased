#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;
using namespace PhColours;

void FootSwitch::paintButton (Graphics& g, bool highlighted, bool down)
{
    const float d = (float) jmin (getWidth(), getHeight()) - 6.0f;
    auto r = Rectangle<float> (d, d).withCentre (getLocalBounds().toFloat().getCentre());
    const auto c = r.getCentre();

    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (r.translated (0.0f, 3.0f));
    g.setGradientFill (ColourGradient (Colour (0xffd7d9dc), r.getX(), r.getY(),
                                       Colour (0xff6c7076), r.getRight(), r.getBottom(), false));
    g.fillEllipse (r);
    auto cap = r.reduced (d * (down ? 0.22f : 0.19f));
    g.setGradientFill (ColourGradient (Colour (down ? 0xff9a9da2 : 0xfff2f3f4), cap.getX(), cap.getY(),
                                       Colour (0xff7d8187), cap.getRight(), cap.getBottom(), false));
    g.fillEllipse (cap);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawEllipse (cap, 1.5f);
    if (highlighted)
    {
        g.setColour (Colours::white.withAlpha (0.25f));
        g.drawEllipse (Rectangle<float> (d, d).withCentre (c), 1.5f);
    }
}

PhasedEditor::PhasedEditor (PhasedProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    auto& apvts = processor.apvts;
    themeIndex = roundToInt (apvts.getRawParameterValue (ParamID::theme)->load());
    th = &themeFor (themeIndex);
    tint = th->blue;
    lnf.setTheme (th);
    setLookAndFeel (&lnf);

    setupKnob (rateKnob,  ParamID::rate,  "RATE",  "Speed of the sweep. Double-click = default", false);
    setupKnob (widthKnob, ParamID::width, "WIDTH", "Stereo: offset between the left and right sweep (0 % = same on both)", true);
    setupKnob (echoKnob,  ParamID::echo,  "ECHO",  "Stereo echo (ping pong)", true);
    setupKnob (reverbKnob, ParamID::reverb, "REVERB", "Big hall: level and length of the tail", true);
    setupKnob (mixKnob,   ParamID::mix,   "MIX",   "Dry / wet", true);
    rateAtt  = std::make_unique<SA> (apvts, ParamID::rate, rateKnob);
    widthAtt = std::make_unique<SA> (apvts, ParamID::width, widthKnob);
    echoAtt  = std::make_unique<SA> (apvts, ParamID::echo, echoKnob);
    reverbAtt = std::make_unique<SA> (apvts, ParamID::reverb, reverbKnob);
    mixAtt   = std::make_unique<SA> (apvts, ParamID::mix, mixKnob);

    colorBtn.getProperties().set ("label", "COLOR");
    ensembleBtn.getProperties().set ("label", "ENSEMBLE");
    colorBtn.setTooltip ("More feedback: a deeper, slightly slower and more resonant sweep");
    ensembleBtn.setTooltip ("String machine chorus in front of the phaser, for plain synth pads");
    syncBtn.getProperties().set ("label", "ECHO SYNC");
    syncBtn.setTooltip ("Echo in the host tempo (dotted 8th left, quarter right). Off: 430 / 645 ms");
    presetBtn.setTooltip ("Presets");
    syncBtn.onClick = [this] { toggle (ParamID::sync); };
    presetBtn.onClick = [this] { showPresetMenu(); };
    addAndMakeVisible (presetBtn);
    footSwitch.setTooltip ("Effect on / off");
    colorBtn.onClick    = [this] { toggle (ParamID::color); };
    ensembleBtn.onClick = [this] { toggle (ParamID::ensemble); };
    footSwitch.onClick  = [this] { toggle (ParamID::bypass); };
    for (Button* b : std::initializer_list<Button*> { &colorBtn, &ensembleBtn, &syncBtn, &footSwitch }) addAndMakeVisible (b);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) designW / (double) designH);
    setResizeLimits (300, 480, 800, 1280);
    setSize ((int) designW, (int) designH);

    timerCallback();
    startTimerHz (30);
}

PhasedEditor::~PhasedEditor()
{
    setLookAndFeel (nullptr);
}

void PhasedEditor::setupKnob (Slider& s, const char* paramId, const char* label, const String& tip, bool small)
{
    s.getProperties().set ("label", label);
    s.getProperties().set ("small", small);
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::TextBoxBelow, false, 100, 20);
    s.setRotaryParameters (-0.75f * MathConstants<float>::pi, 0.75f * MathConstants<float>::pi, true);
    s.setMouseDragSensitivity (260);
    s.setTooltip (tip);
    if (auto* par = processor.apvts.getParameter (paramId))
        s.setDoubleClickReturnValue (true, (double) par->convertFrom0to1 (par->getDefaultValue()));
    addAndMakeVisible (s);
}

void PhasedEditor::setParam (const char* id, float plainValue)
{
    if (auto* par = processor.apvts.getParameter (id))
    {
        par->beginChangeGesture();
        par->setValueNotifyingHost (par->convertTo0to1 (plainValue));
        par->endChangeGesture();
    }
}

bool PhasedEditor::isOn (const char* id) const { return processor.apvts.getRawParameterValue (id)->load() > 0.5f; }
void PhasedEditor::toggle (const char* id) { setParam (id, isOn (id) ? 0.0f : 1.0f); }

void PhasedEditor::applyTheme (int index)
{
    themeIndex = index;
    th = &themeFor (index);
    lnf.setTheme (th);
    tint = th->blue;
    slowDb = -200.0f;
    sendLookAndFeelChange();
    resized();
    repaint();
}

void PhasedEditor::showThemeMenu()
{
    PopupMenu m;
    m.addSectionHeader ("Theme");
    const auto names = themeNames();
    for (int i = 0; i < names.size(); ++i)
        m.addItem (i + 1, names[i], true, i == themeIndex);

    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (R (110, 10, 180, 76))).withMinimumWidth (180),
                     [safe = Component::SafePointer<PhasedEditor> (this)] (int result)
    {
        if (safe == nullptr || result <= 0) return;
        safe->setParam (ParamID::theme, (float) (result - 1));
    });
}

void PhasedEditor::applyPreset (int index)
{
    const auto& p = phasedPresets[index];
    setParam (ParamID::rate, p.rate);
    setParam (ParamID::color, p.color ? 1.0f : 0.0f);
    setParam (ParamID::ensemble, p.ensemble ? 1.0f : 0.0f);
    setParam (ParamID::width, p.width);
    setParam (ParamID::echo, p.echo);
    setParam (ParamID::reverb, p.reverb);
    setParam (ParamID::mix, p.mix);
    setParam (ParamID::sync, p.sync ? 1.0f : 0.0f);
}

// Name des Presets, solange alle Werte noch stimmen (sonst -1)
int PhasedEditor::currentPreset() const
{
    auto v = [this] (const char* id) { return processor.apvts.getRawParameterValue (id)->load(); };
    auto near = [] (float a, float b) { return std::abs (a - b) < 0.06f; };
    int i = 0;
    for (const auto& p : phasedPresets)
    {
        if (near (v (ParamID::rate), p.rate) && isOn (ParamID::color) == p.color && isOn (ParamID::ensemble) == p.ensemble
            && near (v (ParamID::width), p.width) && near (v (ParamID::echo), p.echo) && near (v (ParamID::reverb), p.reverb)
            && near (v (ParamID::mix), p.mix) && isOn (ParamID::sync) == p.sync)
            return i;
        ++i;
    }
    return -1;
}

void PhasedEditor::showPresetMenu()
{
    PopupMenu m;
    int i = 0;
    const int now = currentPreset();
    for (const auto& p : phasedPresets) { m.addItem (i + 1, p.name, true, i == now); ++i; }
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&presetBtn).withMinimumWidth (presetBtn.getWidth()),
                     [safe = Component::SafePointer<PhasedEditor> (this)] (int result)
    {
        if (safe != nullptr && result > 0) safe->applyPreset (result - 1);
    });
}

void PhasedEditor::mouseDown (const MouseEvent& e)
{
    if (e.position.y < 92.0f * scale) showThemeMenu();   // Klick auf die Kopfzeile: Theme
}

Rectangle<int> PhasedEditor::R (float x, float y, float w, float h) const
{
    return { roundToInt (x * scale), roundToInt (y * scale), roundToInt (w * scale), roundToInt (h * scale) };
}

void PhasedEditor::resized()
{
    scale = (float) getWidth() / designW;

    presetBtn.setBounds (R (110, 98, 180, 24));
    rateKnob.setBounds (R (80, 126, 240, 214));
    rateKnob.setTextBoxStyle (Slider::TextBoxBelow, false, roundToInt (110 * scale), roundToInt (22 * scale));
    colorBtn.setBounds    (R (24, 348, 112, 46));
    ensembleBtn.setBounds (R (144, 348, 112, 46));
    syncBtn.setBounds     (R (264, 348, 112, 46));

    Slider* small[4] = { &widthKnob, &echoKnob, &reverbKnob, &mixKnob };
    for (int i = 0; i < 4; ++i)
    {
        small[i]->setBounds (R (24.0f + (float) i * 88.0f, 408, 88, 116));
        small[i]->setTextBoxStyle (Slider::TextBoxBelow, false, roundToInt (70 * scale), roundToInt (16 * scale));
    }
    footSwitch.setBounds (R (156, 536, 88, 88));
}

void PhasedEditor::timerCallback()
{
    const int wantTheme = roundToInt (processor.apvts.getRawParameterValue (ParamID::theme)->load());
    if (wantTheme != themeIndex) applyTheme (wantTheme);

    // Farbe und Leuchten folgen dem Ausgangspegel (langsam gemittelt), wie bei den anderen Plugins
    const float peak = processor.outPeak.load();
    const float db = peak < 1.0e-4f ? -100.0f : 20.0f * std::log10 (peak);
    const float in = db < -70.0f ? -38.0f : db;   // Stille = blau
    if (slowDb < -150.0f) slowDb = in;
    slowDb += (in - slowDb) * 0.05f;
    // Anzeige nach Spitzenpegel: gruen bis -6 dBFS, gelb darueber, rot kurz vor 0 dBFS
    const float level = db > -1.0f ? 0.0f : slowDb;
    const Colour wanted = level > -1.0f ? th->red : level > -6.0f ? th->yellow : level > -30.0f ? th->green : th->blue;
    tint = tint.interpolatedWith (wanted, 0.2f);
    const float wantGlow = slowDb > -4.0f ? 0.95f : slowDb > -12.0f ? 0.5f : slowDb > -28.0f ? 0.35f : 0.2f;
    glow += (wantGlow - glow) * 0.2f;

    for (auto* k : { &rateKnob, &widthKnob, &echoKnob, &reverbKnob, &mixKnob })
    {
        k->getProperties().set ("tint", tint.toString());
        k->getProperties().set ("glow", (double) (glow * th->glowScale));
        k->repaint();
    }
    auto setBtn = [&] (TextButton& b, bool active)
    {
        b.getProperties().set ("state", active ? "ON" : "OFF");
        b.getProperties().set ("active", active);
        b.getProperties().set ("tint", tint.toString());
        b.repaint();
    };
    setBtn (colorBtn, isOn (ParamID::color));
    setBtn (ensembleBtn, isOn (ParamID::ensemble));
    setBtn (syncBtn, isOn (ParamID::sync));
    const int preset = currentPreset();
    presetBtn.setButtonText (preset >= 0 ? phasedPresets[preset].name : "PRESETS");
    repaint();
}

void PhasedEditor::paint (Graphics& g)
{
    PH_LOCALS (*th);
    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (bgTop, 0.0f, 0.0f, bgBottom, 0.0f, bounds.getBottom(), false));
    g.fillAll();

    const auto c = Point<float> (200.0f * scale, 225.0f * scale);
    const float rad = (150.0f + 200.0f * glow) * scale;
    g.setGradientFill (ColourGradient (tint.withAlpha ((0.03f + 0.30f * glow) * th->glowScale), c.x, c.y,
                                       tint.withAlpha (0.0f), c.x + rad, c.y, true));
    g.fillAll();

    // Kopfzeile: Titel gross, darunter klein "by Dani Koenig . Version"
    {
        const String title = "PHASED";
        const float spacing = th->titleSpacing * 0.55f * scale;
        Font big (phFont (*th, 46.0f * scale, true));
        float titleW = -spacing;
        for (int i = 0; i < title.length(); ++i)
            titleW += big.getStringWidthFloat (String::charToString (title[i])) + spacing;
        float x = ((float) getWidth() - titleW) * 0.5f;
        g.setColour (text);
        g.setFont (big);
        for (int i = 0; i < title.length(); ++i)
        {
            const auto ch = String::charToString (title[i]);
            const float gw = big.getStringWidthFloat (ch);
            g.drawText (ch, Rectangle<float> (x, 12.0f * scale, gw + 4.0f, 50.0f * scale), Justification::centredLeft);
            x += gw + spacing;
        }
        g.setColour (textDim);
        g.setFont (phFont (*th, 11.0f * scale));
        g.drawText (String::fromUTF8 ("by Dani Koenig  \xc2\xb7  v") + JucePlugin_VersionString,
                    R (0, 62, designW, 16).toFloat(), Justification::centred);
        g.setFont (phFont (*th, 10.0f * scale, true));
        g.drawText ("STEREO PHASER", R (0, 79, designW, 14).toFloat(), Justification::centred);
    }

    // zwei LEDs: zeigen den Sweep links und rechts (dunkel bei Bypass)
    const bool on = ! isOn (ParamID::bypass);
    const float lfo[2] = { processor.lfoLeft.load(), processor.lfoRight.load() };
    for (int i = 0; i < 2; ++i)
    {
        const Point<float> p ((i == 0 ? 112.0f : 288.0f) * scale, 580.0f * scale);
        const float a = on ? 0.25f + 0.75f * lfo[i] : 0.0f;
        const float r = 7.0f * scale;
        g.setColour (red.withAlpha (0.28f * a));
        g.fillEllipse (Rectangle<float> (r * 4.0f, r * 4.0f).withCentre (p));
        g.setColour (inset.interpolatedWith (red, a));
        g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (p));
        g.setColour (cardBorder.brighter (0.3f));
        g.drawEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (p), 1.2f);
        g.setColour (textDim);
        g.setFont (phFont (*th, 10.0f * scale, true));
        g.drawText (i == 0 ? "L" : "R", Rectangle<float> (30.0f * scale, 14.0f * scale).withCentre (p.translated (0.0f, 22.0f * scale)),
                    Justification::centred);
    }

    // Fester Rahmen wie bei den anderen Plugins. Oben eckig (Titelleiste des Hosts), unten gerundet
    if (th->frame.getAlpha() > 0)
    {
        const float fw = 4.0f * scale, cr = 10.0f * scale;
        Path ring;
        ring.addRoundedRectangle (0.0f, 0.0f, bounds.getWidth(), bounds.getHeight(), cr, cr, false, false, true, true);
        ring.addRoundedRectangle (fw, fw, bounds.getWidth() - 2 * fw, bounds.getHeight() - 2 * fw,
                                  jmax (2.0f, cr - fw), jmax (2.0f, cr - fw), false, false, true, true);
        ring.setUsingNonZeroWinding (false);
        g.setColour (th->frame);
        g.fillPath (ring);
    }

    g.setColour (cardBorder);
    g.drawHorizontalLine (roundToInt (531.0f * scale), 24.0f * scale, (designW - 24.0f) * scale);
}

void PhasedEditor::paintOverChildren (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (th->frame.getAlpha() > 0 ? 6.0f * scale : 1.0f);
    g.setColour (tint.withAlpha ((0.08f + 0.6f * glow * glow) * jmax (th->glowScale, 0.5f)));
    g.drawRoundedRectangle (r, th->radius * scale, 1.5f);
}
