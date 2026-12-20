#include "PluginEditor.h"

LiminalAudioProcessorEditor::LiminalAudioProcessorEditor(LiminalAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(760, 500);

    title.setText("LIMINAL.exe", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(36.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xffe6e2a4));
    addAndMakeVisible(title);

    subtitle.setText("AMBIENCE SYNTH  //  EMPTY PLACES, DISTANT MEMORIES", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xff9caa82));
    addAndMakeVisible(subtitle);

    status.setText("SIGNAL: WAITING FOR INPUT", juce::dontSendNotification);
    status.setFont(juce::Font(juce::FontOptions(10.0f)));
    status.setColour(juce::Label::textColourId, juce::Colour(0xffc4c98a));
    addAndMakeVisible(status);

    presetLabel.setText("LOCATION", juce::dontSendNotification);
    presetLabel.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    presetLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc6c6a2));
    addAndMakeVisible(presetLabel);

    presets.addItem("Fluorescent Hum", 1);
    presets.addItem("Empty Corridor", 2);
    presets.addItem("Haunted Carpet", 3);
    presets.addItem("Poolroom", 4);
    presets.addItem("VHS Drift", 5);
    presets.setSelectedId(1, juce::dontSendNotification);
    presets.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff20251b));
    presets.setColour(juce::ComboBox::textColourId, juce::Colour(0xffe6e2a4));
    presets.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff777d45));
    presets.onChange = [this]
    {
        const int selected = presets.getSelectedId();
        if (selected > 0)
        {
            processor.loadPreset(selected - 1);
            status.setText("LOCATION: " + presets.getText().toUpperCase(), juce::dontSendNotification);
        }
    };
    addAndMakeVisible(presets);

    generate.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff626b36));
    generate.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff858d4b));
    generate.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfffff8cf));
    generate.onClick = [this]
    {
        processor.generateScene();
        status.setText("LOCATION: UNKNOWN / SIGNAL UNSTABLE", juce::dontSendNotification);
    };
    addAndMakeVisible(generate);

    juce::Slider* sliders[] { &level, &hum, &air, &reverb, &detune, &vhsNoise, &tone };
    const char* ids[] { "level", "hum", "air", "space", "detune", "texture", "tone" };
    const juce::String names[] {
        "OUTPUT", "FLUORESCENT HUM", "AIR", "REVERB", "DETUNE", "VHS NOISE", "TONE"
    };
    for (int i = 0; i < 7; ++i)
        setupSlider(*sliders[i], labels[i], names[i], ids[i]);
}

void LiminalAudioProcessorEditor::setupSlider(juce::Slider& slider, juce::Label& label,
                                               const juce::String& name, const char* parameterId)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 18);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffb6bd65));
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3d4530));
    slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe6e2a4));
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffc6c6a2));
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff20251b));
    addAndMakeVisible(slider);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colour(0xffc6c6a2));
    label.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    addAndMakeVisible(label);

    juce::Slider* sliders[] { &level, &hum, &air, &reverb, &detune, &vhsNoise, &tone };
    const char* ids[] { "level", "hum", "air", "space", "detune", "texture", "tone" };
    for (int i = 0; i < 7; ++i)
        if (juce::String(parameterId) == ids[i])
            attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                processor.state, parameterId, *sliders[i]);
}

void LiminalAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff11140f));
    const auto panel = getLocalBounds().toFloat().reduced(18.0f);
    g.setColour(juce::Colour(0xff1a1f17));
    g.fillRoundedRectangle(panel, 8.0f);
    g.setColour(juce::Colour(0xff777d45));
    g.drawRoundedRectangle(panel, 8.0f, 1.2f);

    g.setColour(juce::Colour(0x227e8750));
    for (int y = 164; y < 448; y += 5)
        g.drawHorizontalLine(y, 30.0f, static_cast<float>(getWidth() - 30));

    g.setColour(juce::Colour(0xffa6ad69));
    g.drawRect(32, 158, getWidth() - 64, 290, 1);
    g.setColour(juce::Colour(0xff343b2b));
    g.drawHorizontalLine(125, 32.0f, static_cast<float>(getWidth() - 32));
}

void LiminalAudioProcessorEditor::resized()
{
    title.setBounds(34, 24, 330, 48);
    subtitle.setBounds(37, 73, 480, 20);
    status.setBounds(36, 112, 370, 22);
    presetLabel.setBounds(420, 104, 78, 20);
    presets.setBounds(496, 101, 225, 28);
    generate.setBounds(576, 132, 145, 24);

    juce::Slider* sliders[] { &level, &hum, &air, &reverb, &detune, &vhsNoise, &tone };
    constexpr int start = 32;
    constexpr int width = 94;
    constexpr int gap = 4;
    for (int i = 0; i < 7; ++i)
    {
        const int x = start + i * (width + gap);
        labels[i].setBounds(x, 185, width, 32);
        sliders[i]->setBounds(x, 220, width, 160);
    }
}
