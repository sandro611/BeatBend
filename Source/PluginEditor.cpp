#include "PluginEditor.h"

namespace {
const juce::StringArray namesList { "TAPE STOP", "STUTTER", "GATE", "PITCH", "GLITCH" };
const juce::StringArray onIds { "tapeOn", "stutterOn", "gateOn", "pitchOn", "glitchOn" };
const juce::StringArray wetIds { "wet0", "wet1", "wet2", "wet3", "wet4" };
const juce::StringArray controlIds { "tapeAmount", "stutterRepeats", "gateDuty", "pitchAmount", "glitchAmount" };
const juce::StringArray controlNames { "BRAKE", "REPEATS", "OPEN", "SHIFT", "AMOUNT" };
const juce::StringArray divisionIds { "tapeDivision", "stutterDivision", "gateDivision", "pitchDivision", "glitchDivision" };
}

BeatAudioProcessorEditor::BeatAudioProcessorEditor(BeatAudioProcessor& p):AudioProcessorEditor(&p),processor(p)
{
    setSize(980,520);
    title.setText("BEAT",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(30.0f,juce::Font::bold)));title.setColour(juce::Label::textColourId,juce::Colour(0xffe9edf2));addAndMakeVisible(title);
    subtitle.setText("RHYTHMIC TIME / PITCH / GLITCH",juce::dontSendNotification);subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));subtitle.setColour(juce::Label::textColourId,juce::Colour(0xff778493));addAndMakeVisible(subtitle);
    for(int i=0;i<5;++i) {
        auto& name=names[static_cast<size_t>(i)];name.setText(namesList[i],juce::dontSendNotification);name.setFont(juce::Font(juce::FontOptions(13.0f,juce::Font::bold)));name.setJustificationType(juce::Justification::centredLeft);name.setColour(juce::Label::textColourId,juce::Colour(0xffdce3eb));addAndMakeVisible(name);
        auto& button=on[static_cast<size_t>(i)];button.setButtonText("ON");button.setColour(juce::ToggleButton::textColourId,juce::Colour(0xff9eabb8));button.setColour(juce::ToggleButton::tickColourId,juce::Colour(0xffd2ef42));addAndMakeVisible(button);
        onAttachment[static_cast<size_t>(i)]=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,onIds[i],button);
        auto& wl=wetLabels[static_cast<size_t>(i)];wl.setText("MIX",juce::dontSendNotification);wl.setFont(juce::Font(juce::FontOptions(9.0f)));wl.setJustificationType(juce::Justification::centred);wl.setColour(juce::Label::textColourId,juce::Colour(0xff778493));addAndMakeVisible(wl);
        auto& ws=wet[static_cast<size_t>(i)];ws.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);ws.setTextBoxStyle(juce::Slider::TextBoxBelow,false,62,17);ws.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xffd2ef42));addAndMakeVisible(ws);
        wetAttachment[static_cast<size_t>(i)]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,wetIds[i],ws);
        auto& cl=controlLabels[static_cast<size_t>(i)];cl.setText(controlNames[i],juce::dontSendNotification);cl.setFont(juce::Font(juce::FontOptions(9.0f)));cl.setJustificationType(juce::Justification::centred);cl.setColour(juce::Label::textColourId,juce::Colour(0xff778493));addAndMakeVisible(cl);
        auto& cs=control[static_cast<size_t>(i)];cs.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);cs.setTextBoxStyle(juce::Slider::TextBoxBelow,false,70,17);cs.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff8f9baa));addAndMakeVisible(cs);
        controlAttachment[static_cast<size_t>(i)]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,controlIds[i],cs);
        auto& dl=divisionLabels[static_cast<size_t>(i)];dl.setText("DIVISION",juce::dontSendNotification);dl.setFont(juce::Font(juce::FontOptions(9.0f)));dl.setJustificationType(juce::Justification::centred);dl.setColour(juce::Label::textColourId,juce::Colour(0xff778493));addAndMakeVisible(dl);
        auto& cb=division[static_cast<size_t>(i)];cb.addItem("1/2",1);cb.addItem("1/4",2);cb.addItem("1/8",3);cb.addItem("1/16",4);cb.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff1a222c));cb.setColour(juce::ComboBox::textColourId,juce::Colour(0xffdce3eb));cb.setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff303b48));addAndMakeVisible(cb);
        divisionAttachment[static_cast<size_t>(i)]=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,divisionIds[i],cb);
    }
    mixLabel.setText("OUTPUT",juce::dontSendNotification);mixLabel.setFont(juce::Font(juce::FontOptions(9.0f)));mixLabel.setColour(juce::Label::textColourId,juce::Colour(0xff778493));addAndMakeVisible(mixLabel);
    masterMix.setSliderStyle(juce::Slider::LinearHorizontal);masterMix.setTextBoxStyle(juce::Slider::TextBoxRight,false,60,20);masterMix.setColour(juce::Slider::trackColourId,juce::Colour(0xff303b48));masterMix.setColour(juce::Slider::thumbColourId,juce::Colour(0xffd2ef42));addAndMakeVisible(masterMix);
    masterAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,"mix",masterMix);
}

void BeatAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090c10));g.setColour(juce::Colour(0xff10151b));g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(14.0f),12.0f);
    g.setColour(juce::Colour(0xffd2ef42));g.fillRoundedRectangle(27.0f,26.0f,4.0f,46.0f,2.0f);
    for(int i=0;i<5;++i){const int x=20+i*190;g.setColour(juce::Colour(0xff151c24));g.fillRoundedRectangle(static_cast<float>(x),104.0f,180.0f,330.0f,9.0f);g.setColour(juce::Colour(0xff26313d));g.drawRoundedRectangle(static_cast<float>(x),104.0f,180.0f,330.0f,9.0f,1.0f);}
    g.setColour(juce::Colour(0xff26313d));g.drawRoundedRectangle(20.0f,451.0f,940.0f,48.0f,8.0f,1.0f);
    g.setColour(juce::Colour(0xff778493));g.setFont(10.0f);g.drawText("SYNCED TO HOST TEMPO",36,464,180,18,juce::Justification::centredLeft);
}

void BeatAudioProcessorEditor::resized()
{
    title.setBounds(42,23,180,38);subtitle.setBounds(44,61,280,20);
    for(int i=0;i<5;++i){const int x=20+i*190;names[static_cast<size_t>(i)].setBounds(x+16,121,148,22);on[static_cast<size_t>(i)].setBounds(x+16,151,150,22);wetLabels[static_cast<size_t>(i)].setBounds(x+48,188,84,16);wet[static_cast<size_t>(i)].setBounds(x+46,204,88,96);controlLabels[static_cast<size_t>(i)].setBounds(x+42,306,96,16);control[static_cast<size_t>(i)].setBounds(x+39,322,102,82);divisionLabels[static_cast<size_t>(i)].setBounds(x+28,405,124,14);division[static_cast<size_t>(i)].setBounds(x+26,419,128,24);}
    mixLabel.setBounds(236,463,65,20);masterMix.setBounds(302,458,250,28);
}
