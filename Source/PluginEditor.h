#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class BeatGridEditor final : public juce::Component
{
public:
    explicit BeatGridEditor(BeatAudioProcessor& p) : processor(p) {}
    void setLane(int value) { lane=juce::jlimit(0,4,value); repaint(); }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
private:
    void editAt(juce::Point<float>);
    BeatAudioProcessor& processor; int lane=0;
};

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
    juce::Label gridTitle, laneLabel;
    juce::ComboBox gridLane;
    juce::ToggleButton gridSnap;
    BeatGridEditor gridEditor;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> snapAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BeatAudioProcessorEditor)
};
