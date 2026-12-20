#include "PluginEditor.h"

LiminalAudioProcessorEditor::LiminalAudioProcessorEditor(LiminalAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p)
{
    setSize(660, 440);
    title.setText("LIMINAL.exe", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(34.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xffe6e2a4));
    addAndMakeVisible(title);
    subtitle.setText("AMBIENCE GENERATOR  //  EMPTY PLACES, DISTANT MEMORIES", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xff9caa82));
    addAndMakeVisible(subtitle);
    status.setText("SCENE: THE ENDLESS OFFICE", juce::dontSendNotification);
    status.setColour(juce::Label::textColourId, juce::Colour(0xffc4c98a));
    addAndMakeVisible(status);
    generate.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff626b36));
    generate.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfffff8cf));
    generate.onClick = [this] { processor.generateScene(); status.setText("SCENE: RANDOM LIMINAL SPACE GENERATED", juce::dontSendNotification); };
    addAndMakeVisible(generate);

    juce::Slider* sliders[] = { &level, &hum, &air, &space, &echo, &texture, &tone };
    const char* ids[] = { "level", "hum", "air", "space", "echo", "texture", "tone" };
    const juce::String names[] = { "OUTPUT", "ELECTRIC HUM", "AIR", "SPACE", "ECHO", "TEXTURE", "TONE" };
    for (int i=0;i<7;++i) setupSlider(*sliders[i], labels[i], names[i], ids[i]);
}
void LiminalAudioProcessorEditor::setupSlider(juce::Slider& s, juce::Label& l, const juce::String& name, const char* id)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffb6bd65));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe6e2a4));
    addAndMakeVisible(s);
    l.setText(name, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setColour(juce::Label::textColourId, juce::Colour(0xffc6c6a2));
    l.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    addAndMakeVisible(l);
    const char* ids[] = {"level","hum","air","space","echo","texture","tone"};
    for (int i=0;i<7;++i) if (id == juce::String(ids[i])) {
        juce::Slider* sliders[] = {&level,&hum,&air,&space,&echo,&texture,&tone};
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.state, id, *sliders[i]);
    }
}
void LiminalAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171b12));
    g.setColour(juce::Colour(0xff333b25)); g.fillRoundedRectangle(18,18,getWidth()-36,getHeight()-36,8);
    g.setColour(juce::Colour(0xff777d45)); g.drawRoundedRectangle(18,18,getWidth()-36,getHeight()-36,8,1.2f);
    g.setColour(juce::Colour(0x227e8750));
    for (int y=155;y<390;y+=24) g.drawHorizontalLine(y, 32.0f, (float)getWidth()-32.0f);
    g.setColour(juce::Colour(0xffa6ad69)); g.drawRect(32,145,getWidth()-64,240,1);
}
void LiminalAudioProcessorEditor::resized()
{
    title.setBounds(34,25,300,45); subtitle.setBounds(36,72,500,20);
    status.setBounds(36,112,400,22); generate.setBounds(450,105,174,34);
    juce::Slider* sliders[] = {&level,&hum,&air,&space,&echo,&texture,&tone};
    const int start=34, w=84, gap=5;
    for (int i=0;i<7;++i) { const int x=start+i*(w+gap); labels[i].setBounds(x,165,w,25); sliders[i]->setBounds(x,190,w,145); }
}
