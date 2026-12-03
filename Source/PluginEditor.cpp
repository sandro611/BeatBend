#include "PluginEditor.h"

namespace {
const juce::StringArray namesList { "TAPE STOP", "STUTTER", "GATE", "PITCH", "GLITCH" };
const juce::StringArray onIds { "tapeOn", "stutterOn", "gateOn", "pitchOn", "glitchOn" };
const juce::StringArray wetIds { "wet0", "wet1", "wet2", "wet3", "wet4" };
const juce::StringArray controlIds { "tapeAmount", "stutterRepeats", "gateDuty", "pitchAmount", "glitchAmount" };
const juce::StringArray controlNames { "BRAKE", "REPEATS", "OPEN", "SHIFT", "AMOUNT" };
const juce::StringArray divisionIds { "tapeDivision", "stutterDivision", "gateDivision", "pitchDivision", "glitchDivision" };
}

BeatAudioProcessorEditor::BeatAudioProcessorEditor(BeatAudioProcessor& p):AudioProcessorEditor(&p),processor(p),gridEditor(p)
{
    setSize(980,760);
    gridEditor.setOpaque(false); addAndMakeVisible(gridEditor);
    gridTitle.setText("SHAPE GRID",juce::dontSendNotification);gridTitle.setFont(juce::Font(juce::FontOptions(12.0f,juce::Font::bold)));gridTitle.setColour(juce::Label::textColourId,juce::Colour(0xffdce3eb));addAndMakeVisible(gridTitle);
    laneLabel.setText("LANE",juce::dontSendNotification);laneLabel.setFont(juce::Font(juce::FontOptions(9.0f)));laneLabel.setColour(juce::Label::textColourId,juce::Colour(0xff778493));addAndMakeVisible(laneLabel);
    for(int i=0;i<5;++i) gridLane.addItem(namesList[i],i+1); gridLane.setSelectedId(1); gridLane.onChange=[this]{gridEditor.setLane(gridLane.getSelectedId()-1);}; gridLane.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff1a222c));gridLane.setColour(juce::ComboBox::textColourId,juce::Colour(0xffdce3eb));gridLane.setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff303b48));addAndMakeVisible(gridLane);
    gridSnap.setButtonText("SNAP + QUANTIZE"); gridSnap.setColour(juce::ToggleButton::textColourId,juce::Colour(0xff9eabb8));gridSnap.setColour(juce::ToggleButton::tickColourId,juce::Colour(0xffd2ef42));addAndMakeVisible(gridSnap);snapAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"gridSnap",gridSnap);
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
        auto& cb=division[static_cast<size_t>(i)];cb.addItem("1/1",1);cb.addItem("1/2",2);cb.addItem("1/4",3);cb.addItem("1/8",4);cb.addItem("1/16",5);cb.addItem("1/32",6);cb.addItem("1/64",7);cb.addItem("1/8T",8);cb.addItem("1/16T",9);cb.addItem("1/32T",10);cb.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff1a222c));cb.setColour(juce::ComboBox::textColourId,juce::Colour(0xffdce3eb));cb.setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff303b48));addAndMakeVisible(cb);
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
    g.setColour(juce::Colour(0xff151c24));g.fillRoundedRectangle(20.0f,516.0f,940.0f,220.0f,9.0f);g.setColour(juce::Colour(0xff26313d));g.drawRoundedRectangle(20.0f,516.0f,940.0f,220.0f,9.0f,1.0f);
    g.setColour(juce::Colour(0xff778493));g.setFont(10.0f);g.drawText("SYNCED TO HOST TEMPO",36,464,180,18,juce::Justification::centredLeft);
}

void BeatAudioProcessorEditor::resized()
{
    title.setBounds(42,23,180,38);subtitle.setBounds(44,61,280,20);
    for(int i=0;i<5;++i){const int x=20+i*190;names[static_cast<size_t>(i)].setBounds(x+16,121,148,22);on[static_cast<size_t>(i)].setBounds(x+16,151,150,22);wetLabels[static_cast<size_t>(i)].setBounds(x+48,188,84,16);wet[static_cast<size_t>(i)].setBounds(x+46,204,88,96);controlLabels[static_cast<size_t>(i)].setBounds(x+42,306,96,16);control[static_cast<size_t>(i)].setBounds(x+39,322,102,82);divisionLabels[static_cast<size_t>(i)].setBounds(x+28,405,124,14);division[static_cast<size_t>(i)].setBounds(x+26,419,128,24);}
    mixLabel.setBounds(236,463,65,20);masterMix.setBounds(302,458,250,28);
    gridTitle.setBounds(38,527,150,20);laneLabel.setBounds(620,527,45,18);gridLane.setBounds(665,524,140,26);gridSnap.setBounds(820,524,130,26);gridEditor.setBounds(38,555,904,162);
}

void BeatGridEditor::paint(juce::Graphics& g)
{
    auto area=getLocalBounds().toFloat(); g.setColour(juce::Colour(0xff0b1015));g.fillRoundedRectangle(area,6.0f);
    for(int i=0;i<=16;++i){const float x=area.getX()+area.getWidth()*static_cast<float>(i)/16.0f;g.setColour(i%4==0?juce::Colour(0xff344250):juce::Colour(0xff202a34));g.drawVerticalLine(static_cast<int>(x),area.getY(),area.getBottom());}
    for(int i=0;i<=4;++i){const float y=area.getY()+area.getHeight()*static_cast<float>(i)/4.0f;g.setColour(i==2?juce::Colour(0xff344250):juce::Colour(0xff202a34));g.drawHorizontalLine(static_cast<int>(y),area.getX(),area.getRight());}
    auto valueAt=[this](int i){auto* p=processor.parameters.getRawParameterValue("grid"+juce::String(lane)+"_"+juce::String(i));return p?p->load():1.0f;};juce::Path shape;
    for(int i=0;i<=128;++i){const float pos=static_cast<float>(i)/8.0f;const int a=juce::jlimit(0,15,static_cast<int>(pos)),b=(a+1)%16;const float t=pos-static_cast<float>(a);const float v=valueAt(a)*(1.0f-t)+valueAt(b)*t;juce::Point<float> pt(area.getX()+area.getWidth()*static_cast<float>(i)/128.0f,area.getBottom()-v*area.getHeight());if(i==0)shape.startNewSubPath(pt);else shape.lineTo(pt);}
    g.setColour(juce::Colour(0x55d2ef42));auto fill=shape;fill.lineTo(area.getRight(),area.getBottom());fill.lineTo(area.getX(),area.getBottom());fill.closeSubPath();g.fillPath(fill);g.setColour(juce::Colour(0xffd2ef42));g.strokePath(shape,juce::PathStrokeType(2.0f));
    for(int i=0;i<16;++i){const float v=valueAt(i);const float x=area.getX()+area.getWidth()*(static_cast<float>(i)+0.5f)/16.0f;const float y=area.getBottom()-v*area.getHeight();g.fillEllipse(x-3.0f,y-3.0f,6.0f,6.0f);}
}
void BeatGridEditor::editAt(juce::Point<float> point)
{
    auto area=getLocalBounds().toFloat();if(!area.contains(point))return;const int index=juce::jlimit(0,15,static_cast<int>((point.x-area.getX())/area.getWidth()*16.0f));float value=juce::jlimit(0.0f,1.0f,1.0f-(point.y-area.getY())/area.getHeight());
    if(auto* snap=processor.parameters.getRawParameterValue("gridSnap");snap&&snap->load()>0.5f)value=std::round(value*16.0f)/16.0f;const auto id="grid"+juce::String(lane)+"_"+juce::String(index);if(auto* parameter=processor.parameters.getParameter(id)){parameter->beginChangeGesture();parameter->setValueNotifyingHost(parameter->convertTo0to1(value));parameter->endChangeGesture();}repaint();
}
void BeatGridEditor::mouseDown(const juce::MouseEvent& e){editAt(e.position);}
void BeatGridEditor::mouseDrag(const juce::MouseEvent& e){editAt(e.position);}
