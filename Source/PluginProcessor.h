#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

namespace ParamID
{
    inline constexpr const char* rate     = "rate";
    inline constexpr const char* color    = "color";
    inline constexpr const char* ensemble = "ensemble";
    inline constexpr const char* width    = "width";
    inline constexpr const char* echo     = "echo";
    inline constexpr const char* reverb   = "reverb";
    inline constexpr const char* sync     = "sync";
    inline constexpr const char* mix      = "mix";
    inline constexpr const char* bypass   = "bypass";
    inline constexpr const char* theme    = "theme";
}

class PhasedProcessor : public juce::AudioProcessor
{
public:
    PhasedProcessor();
    ~PhasedProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Phased"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter (ParamID::bypass); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // fuer die Anzeige
    std::atomic<float> lfoLeft { 0.0f }, lfoRight { 0.0f }, outPeak { 0.0f };
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float val (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    PhasedEngine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhasedProcessor)
};
