#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeParams()
{
    using APF = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<APF>("level", "LEVEL", 0.0f, 1.0f, 0.42f));
    p.add(std::make_unique<APF>("hum", "HUM", 0.0f, 1.0f, 0.88f));
    p.add(std::make_unique<APF>("air", "AIR", 0.0f, 1.0f, 0.12f));
    p.add(std::make_unique<APF>("space", "REVERB", 0.0f, 1.0f, 0.28f));
    p.add(std::make_unique<APF>("detune", "DETUNE", 0.0f, 30.0f, 2.0f));
    p.add(std::make_unique<APF>("texture", "VHS NOISE", 0.0f, 1.0f, 0.08f));
    p.add(std::make_unique<APF>("tone", "TONE", 0.0f, 1.0f, 0.28f));
    return p;
}

LiminalAudioProcessor::LiminalAudioProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   state(*this, nullptr, "LIMINAL_STATE", makeParams()) {}

void LiminalAudioProcessor::prepareToPlay(double sr, int)
{
    reverb.reset();
    reverb.setSampleRate(sr);
}

bool LiminalAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LiminalAudioProcessor::generateScene()
{
    auto& sceneRandom = juce::Random::getSystemRandom();
    auto set = [this](const char* id, float v) {
        if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    set("hum", sceneRandom.nextFloat() * 0.75f + 0.15f);
    set("air", sceneRandom.nextFloat() * 0.85f + 0.10f);
    set("space", sceneRandom.nextFloat() * 0.55f + 0.40f);
    set("detune", sceneRandom.nextFloat() * 22.0f);
    set("texture", sceneRandom.nextFloat() * 0.8f);
    set("tone", sceneRandom.nextFloat());
    set("level", 0.42f);
}

void LiminalAudioProcessor::loadPreset(int presetIndex)
{
    struct Preset
    {
        float level, hum, air, reverb, detune, noise, tone;
    };

    static constexpr Preset presets[] {
        { 0.42f, 0.88f, 0.12f, 0.28f, 2.0f, 0.08f, 0.28f },
        { 0.46f, 0.48f, 0.62f, 0.84f, 7.0f, 0.12f, 0.42f },
        { 0.40f, 0.30f, 0.84f, 0.92f, 13.0f, 0.18f, 0.70f },
        { 0.38f, 0.16f, 0.74f, 0.96f, 18.0f, 0.36f, 0.56f },
        { 0.43f, 0.62f, 0.38f, 0.68f, 25.0f, 0.72f, 0.34f }
    };

    if (! juce::isPositiveAndBelow(presetIndex, 5))
        return;

    const auto& preset = presets[presetIndex];
    const float values[] { preset.level, preset.hum, preset.air, preset.reverb,
                           preset.detune, preset.noise, preset.tone };
    const char* ids[] { "level", "hum", "air", "space", "detune", "texture", "tone" };
    for (int i = 0; i < 7; ++i)
        if (auto* parameter = state.getParameter(ids[i]))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(values[i]));
}

void LiminalAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int n = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();
    const double sr = getSampleRate();
    if (sr <= 0.0)
        return;
    const float level = state.getRawParameterValue("level")->load();
    const float hum = state.getRawParameterValue("hum")->load();
    const float air = state.getRawParameterValue("air")->load();
    const float space = state.getRawParameterValue("space")->load();
    const float detune = state.getRawParameterValue("detune")->load();
    const float texture = state.getRawParameterValue("texture")->load();
    const float tone = state.getRawParameterValue("tone")->load();

    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        if (message.isNoteOn())
        {
            midiFrequency = static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(message.getNoteNumber()));
            midiActive = true;
        }
        else if (message.isNoteOff() || message.isAllNotesOff() || message.isAllSoundOff())
        {
            midiActive = false;
        }
    }

    const float f1 = 34.0f + hum * 95.0f;
    const float f2 = (midiActive ? midiFrequency : 55.0f + tone * 55.0f) * (0.48f + air * 0.04f);
    const float detuneRatio = std::pow(2.0f, detune / 1200.0f);
    const float noiseAmt = texture * 0.025f;
    for (int i = 0; i < n; ++i)
    {
        const float drift = 1.0f + 0.002f * std::sin((float)(phase2 * 0.013));
        phase1 += juce::MathConstants<float>::twoPi * f1 * drift / (float)sr;
        phase2 += juce::MathConstants<float>::twoPi * f2 / (float)sr;
        phase3 += juce::MathConstants<float>::twoPi * f2 * detuneRatio / (float)sr;
        if (phase1 > juce::MathConstants<float>::twoPi) phase1 -= juce::MathConstants<float>::twoPi;
        if (phase2 > juce::MathConstants<float>::twoPi) phase2 -= juce::MathConstants<float>::twoPi;
        if (phase3 > juce::MathConstants<float>::twoPi) phase3 -= juce::MathConstants<float>::twoPi;
        const float slowPulse = 0.72f + 0.28f * std::sin((float)(phase2 * 0.17));
        const float noise = (random.nextFloat() * 2.0f - 1.0f) * noiseAmt;
        const float voice = air * (0.045f * std::sin(phase2) + 0.035f * std::sin(phase3));
        const float sample = std::tanh(level * slowPulse *
            (hum * 0.11f * std::sin(phase1) + voice +
             space * 0.035f * std::sin(phase1 * 0.503f) + noise));
        for (int ch = 0; ch < channels; ++ch)
            buffer.setSample(ch, i, sample * (ch == 0 ? 1.0f : 0.97f));
    }

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.35f + space * 0.64f;
    rp.damping = 0.25f + tone * 0.55f;
    rp.wetLevel = space * 0.72f;
    rp.dryLevel = 0.8f - space * 0.25f;
    rp.width = 1.0f; rp.freezeMode = 0.0f;
    reverb.setParameters(rp);
    reverb.process(context);
}

juce::AudioProcessorEditor* LiminalAudioProcessor::createEditor() { return new LiminalAudioProcessorEditor(*this); }
void LiminalAudioProcessor::getStateInformation(juce::MemoryBlock& dest) { auto copy = state.copyState(); std::unique_ptr<juce::XmlElement> xml(copy.createXml()); copyXmlToBinary(*xml, dest); }
void LiminalAudioProcessor::setStateInformation(const void* data, int size) { std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size)); if (xml && xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml)); }
juce::AudioProcessorValueTreeState::ParameterLayout LiminalAudioProcessor::createParameters() { return makeParams(); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LiminalAudioProcessor(); }
