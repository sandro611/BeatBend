#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class BeatAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit BeatAudioProcessorEditor(BeatAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    BeatAudioProcessor& processor;
    juce::Label title,subtitle,mixLabel;
    juce::Slider masterMix;
    std::array<juce::Label,5> names,wetLabels,controlLabels,divisionLabels;
    std::array<juce::ToggleButton,5> on;
    std::array<juce::Slider,5> wet,control;
    std::array<juce::ComboBox,5> division;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>,5> onAttachment;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,5> wetAttachment,controlAttachment;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>,5> divisionAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BeatAudioProcessorEditor)
};
