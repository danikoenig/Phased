#pragma once

#include "PluginProcessor.h"
#include "Look.h"

// Fussschalter wie bei einem Bodenpedal
class FootSwitch : public juce::Button
{
public:
    FootSwitch() : juce::Button ("Bypass") {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class PhasedEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PhasedEditor (PhasedProcessor&);
    ~PhasedEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void resized() override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;

    void timerCallback() override;
    juce::Rectangle<int> R (float x, float y, float w, float h) const;
    void setupKnob (juce::Slider&, const char* paramId, const char* label, const juce::String& tip, bool small);
    void setParam (const char* id, float plainValue);
    void toggle (const char* id);
    bool isOn (const char* id) const;
    void applyTheme (int index);
    void showThemeMenu();
    void showPresetMenu();
    void applyPreset (int index);
    int currentPreset() const;

    static constexpr float designW = 400.0f, designH = 640.0f;

    PhasedProcessor& processor;
    PhLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    juce::Slider rateKnob, widthKnob, echoKnob, reverbKnob, mixKnob;
    juce::TextButton colorBtn, ensembleBtn, syncBtn, presetBtn;
    FootSwitch footSwitch;
    std::unique_ptr<SA> rateAtt, widthAtt, echoAtt, reverbAtt, mixAtt;

    int themeIndex = 0;
    const PhColours::Theme* th = &PhColours::themeFor (0);
    juce::Colour tint = PhColours::themeFor (0).blue;
    float slowDb = -200.0f, glow = 0.2f, scale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhasedEditor)
};
