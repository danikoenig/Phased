#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout PhasedProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto id = [] (const char* s) { return ParameterID { s, 1 }; };
    auto percent = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (v, 0) + " %"; })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); });
    auto hertz = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (v, 2) + " Hz"; })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); });

    p.push_back (std::make_unique<AudioParameterFloat> (id (ParamID::rate), "Rate", NormalisableRange<float> (0.05f, 8.0f, 0.01f, 0.35f), 0.4f, hertz));
    p.push_back (std::make_unique<AudioParameterBool> (id (ParamID::color), "Color", true));
    p.push_back (std::make_unique<AudioParameterBool> (id (ParamID::ensemble), "Ensemble", false));
    p.push_back (std::make_unique<AudioParameterFloat> (id (ParamID::width), "Width", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, percent));
    p.push_back (std::make_unique<AudioParameterFloat> (id (ParamID::echo), "Echo", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, percent));
    p.push_back (std::make_unique<AudioParameterFloat> (id (ParamID::reverb), "Reverb", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, percent));
    p.push_back (std::make_unique<AudioParameterBool> (id (ParamID::sync), "Echo Sync", true));
    p.push_back (std::make_unique<AudioParameterFloat> (id (ParamID::mix), "Mix", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, percent));
    p.push_back (std::make_unique<AudioParameterBool> (id (ParamID::bypass), "Bypass", false));
    // Aussehen: 0 Init, 1 Light Gray, 2 Dark, 3 Colorblind
    p.push_back (std::make_unique<AudioParameterChoice> (id (ParamID::theme), "Theme", StringArray { "Init", "Light Gray", "Dark", "Colorblind" }, 0));

    return { p.begin(), p.end() };
}

PhasedProcessor::PhasedProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PHASED", createLayout())
{
}

bool PhasedProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo()
        && (in == AudioChannelSet::stereo() || in == AudioChannelSet::mono());
}

void PhasedProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    setLatencySamples (PhasedEngine::latency);
}

void PhasedProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2) return;
    if (getMainBusNumInputChannels() == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());   // Mono rein, Stereo raus

    PhasedParams p;
    p.rate = val (ParamID::rate);
    p.color = val (ParamID::color) > 0.5f;
    p.ensemble = val (ParamID::ensemble) > 0.5f;
    p.width = val (ParamID::width) * 0.01f;
    p.echo = val (ParamID::echo) * 0.01f;
    p.reverb = val (ParamID::reverb) * 0.01f;
    p.mix = val (ParamID::mix) * 0.01f;
    if (val (ParamID::sync) > 0.5f)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm())
                    p.bpm = (float) *b;
    p.on = val (ParamID::bypass) < 0.5f;

    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples(), p);
    lfoLeft = engine.lfoValue (0);
    lfoRight = engine.lfoValue (1);
    outPeak = engine.peak();
}

AudioProcessorEditor* PhasedProcessor::createEditor() { return new PhasedEditor (*this); }

void PhasedProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void PhasedProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PhasedProcessor(); }
