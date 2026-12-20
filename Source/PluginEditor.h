#pragma once
#include "PluginProcessor.h"

class LiminalAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LiminalAudioProcessorEditor(LiminalAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    LiminalAudioProcessor& processor;
    juce::Label title, subtitle, status, presetLabel;
    juce::TextButton generate { "GENERATE SCENE" };
    juce::ComboBox presets;
    juce::Slider level, hum, air, reverb, detune, vhsNoise, tone;
    juce::Label labels[7];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachments[7];
    void setupSlider(juce::Slider&, juce::Label&, const juce::String&, const char*);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiminalAudioProcessorEditor)
};
