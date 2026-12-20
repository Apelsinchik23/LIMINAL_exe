#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeParams()
{
    using APF = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<APF>("level", "LEVEL", 0.0f, 1.0f, 0.48f));
    p.add(std::make_unique<APF>("hum", "HUM", 0.0f, 1.0f, 0.35f));
    p.add(std::make_unique<APF>("air", "AIR", 0.0f, 1.0f, 0.42f));
    p.add(std::make_unique<APF>("space", "SPACE", 0.0f, 1.0f, 0.72f));
    p.add(std::make_unique<APF>("echo", "ECHO", 0.0f, 1.0f, 0.28f));
    p.add(std::make_unique<APF>("texture", "TEXTURE", 0.0f, 1.0f, 0.30f));
    p.add(std::make_unique<APF>("tone", "TONE", 0.0f, 1.0f, 0.50f));
    return p;
}

LiminalAudioProcessor::LiminalAudioProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   state(*this, nullptr, "LIMINAL_STATE", makeParams()) {}

void LiminalAudioProcessor::prepareToPlay(double sr, int)
{
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.82f; rp.damping = 0.45f; rp.wetLevel = 0.35f; rp.dryLevel = 0.75f;
    rp.width = 1.0f; rp.freezeMode = 0.0f;
    reverb.setParameters(rp);
    juce::ignoreUnused(sr);
}

bool LiminalAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LiminalAudioProcessor::generateScene()
{
    auto set = [this](const char* id, float v) {
        if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    set("hum", random.nextFloat() * 0.75f + 0.15f);
    set("air", random.nextFloat() * 0.85f + 0.10f);
    set("space", random.nextFloat() * 0.55f + 0.40f);
    set("echo", random.nextFloat() * 0.65f + 0.10f);
    set("texture", random.nextFloat() * 0.8f);
    set("tone", random.nextFloat());
    set("level", 0.42f);
}

void LiminalAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int n = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();
    const double sr = getSampleRate();
    const float level = state.getRawParameterValue("level")->load();
    const float hum = state.getRawParameterValue("hum")->load();
    const float air = state.getRawParameterValue("air")->load();
    const float space = state.getRawParameterValue("space")->load();
    const float echo = state.getRawParameterValue("echo")->load();
    const float texture = state.getRawParameterValue("texture")->load();
    const float tone = state.getRawParameterValue("tone")->load();

    // MIDI notes control the drone's pitch; without MIDI it slowly drifts.
    float midiHz = 55.0f + tone * 55.0f;
    for (const auto metadata : midi)
        if (metadata.getMessage().isNoteOn())
            midiHz = (float)juce::MidiMessage::getMidiNoteInHertz(metadata.getMessage().getNoteNumber());

    const float f1 = 34.0f + hum * 95.0f;
    const float f2 = midiHz * (0.48f + air * 0.04f);
    const float noiseAmt = texture * 0.025f;
    for (int i = 0; i < n; ++i)
    {
        const float drift = 1.0f + 0.002f * std::sin((float)(phase2 * 0.013));
        phase1 += juce::MathConstants<float>::twoPi * f1 * drift / (float)sr;
        phase2 += juce::MathConstants<float>::twoPi * f2 / (float)sr;
        if (phase1 > juce::MathConstants<float>::twoPi) phase1 -= juce::MathConstants<float>::twoPi;
        if (phase2 > juce::MathConstants<float>::twoPi) phase2 -= juce::MathConstants<float>::twoPi;
        const float slowPulse = 0.72f + 0.28f * std::sin((float)(phase2 * 0.17));
        const float noise = (random.nextFloat() * 2.0f - 1.0f) * noiseAmt;
        const float sample = level * slowPulse *
            (hum * 0.11f * std::sin(phase1) +
             air * 0.065f * std::sin(phase2) +
             space * 0.035f * std::sin(phase1 * 0.503f) + noise);
        for (int ch = 0; ch < channels; ++ch)
            buffer.setSample(ch, i, sample * (ch == 0 ? 1.0f : 0.97f));
    }

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.35f + space * 0.64f;
    rp.damping = 0.25f + tone * 0.55f;
    rp.wetLevel = echo * 0.62f + space * 0.18f;
    rp.dryLevel = 0.8f;
    rp.width = 1.0f; rp.freezeMode = 0.0f;
    reverb.setParameters(rp);
    reverb.process(context);
}

juce::AudioProcessorEditor* LiminalAudioProcessor::createEditor() { return new LiminalAudioProcessorEditor(*this); }
void LiminalAudioProcessor::getStateInformation(juce::MemoryBlock& dest) { auto copy = state.copyState(); std::unique_ptr<juce::XmlElement> xml(copy.createXml()); copyXmlToBinary(*xml, dest); }
void LiminalAudioProcessor::setStateInformation(const void* data, int size) { std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size)); if (xml && xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml)); }
juce::AudioProcessorValueTreeState::ParameterLayout LiminalAudioProcessor::createParameters() { return makeParams(); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LiminalAudioProcessor(); }
