#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <limits>

namespace {
constexpr int numEffects = 5;
constexpr int gridTargetCount = 21;
const juce::StringArray onIds { "warpOn", "stutterOn", "gateOn", "pitchOn", "glitchOn" };
const juce::StringArray effectNames { "Warp", "Stutter", "Gate", "Pitch", "Glitch" };
const juce::StringArray divisions { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64", "1/8T", "1/16T", "1/32T" };
const char* divisionIds[numEffects] { "warpDivision", "stutterDivision", "gateDivision", "pitchDivision", "glitchDivision" };
const char* controlIds[numEffects] { "warpSpeed", "stutterRepeats", "gateDuty", "pitchAmount", "glitchAmount" };
const char* controlNames[numEffects] { "Speed", "Repeats", "Open", "Shift", "Amount" };
const juce::StringArray gridTargetIds { "mix", "warpOn", "wet0", "warpSpeed", "warpDivision", "stutterOn", "wet1", "stutterRepeats", "stutterDivision", "gateOn", "wet2", "gateDuty", "gateDivision", "pitchOn", "wet3", "pitchAmount", "pitchDivision", "glitchOn", "wet4", "glitchAmount", "glitchDivision" };
const juce::StringArray gridTargetNames { "Output Mix", "Warp On", "Warp Mix", "Warp Speed", "Warp Division", "Stutter On", "Stutter Mix", "Stutter Repeats", "Stutter Division", "Gate On", "Gate Mix", "Gate Open", "Gate Division", "Pitch On", "Pitch Mix", "Pitch Shift", "Pitch Division", "Glitch On", "Glitch Mix", "Glitch Amount", "Glitch Division" };
}

BeatAudioProcessor::BeatAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "PARAMETERS", createParameterLayout()) {}

BeatAudioProcessor::APVTS::ParameterLayout BeatAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>("mix", "Mix", juce::NormalisableRange<float>(0.0f, 1.0f), 1.0f));
    for (int i=0;i<numEffects;++i) {
        layout.add(std::make_unique<juce::AudioParameterBool>(onIds[i], effectNames[i] + " On", false));
        layout.add(std::make_unique<juce::AudioParameterFloat>("wet"+juce::String(i), effectNames[i]+" Mix", juce::NormalisableRange<float>(0.0f,1.0f), 0.7f));
        layout.add(std::make_unique<juce::AudioParameterChoice>(divisionIds[i], effectNames[i]+" Division", divisions, 1));
    }
    layout.add(std::make_unique<juce::AudioParameterBool>("gridSnap", "Grid Snap + Quantize", true));
    layout.add(std::make_unique<juce::AudioParameterChoice>("gridDivision", "Grid Time Division", divisions, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("gridTarget", "Grid Edit Target", gridTargetNames, 0));
    for (int target=0; target<gridTargetCount; ++target) {
        layout.add(std::make_unique<juce::AudioParameterBool>("gridMap"+juce::String(target), gridTargetNames[target]+" Grid Map", false));
        for (int step=0; step<16; ++step)
            layout.add(std::make_unique<juce::AudioParameterFloat>("grid"+juce::String(target)+"_"+juce::String(step), gridTargetNames[target]+" Step "+juce::String(step+1), juce::NormalisableRange<float>(0.0f,1.0f,0.001f), 0.5f));
    }
    layout.add(std::make_unique<juce::AudioParameterFloat>("warpSpeed", "Warp Speed", juce::NormalisableRange<float>(0.25f,2.0f,0.001f), 1.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("stutterRepeats", "Stutter Repeats", juce::NormalisableRange<float>(2.0f,8.0f,1.0f), 4.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("gateDuty", "Gate Open", juce::NormalisableRange<float>(0.05f,0.95f,0.01f), 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("pitchAmount", "Pitch Shift", juce::NormalisableRange<float>(-12.0f,12.0f,0.01f), 7.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("glitchAmount", "Glitch Amount", juce::NormalisableRange<float>(0.0f,1.0f), 0.55f));
    return layout;
}

bool BeatAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input=layouts.getMainInputChannelSet();
    return (input==juce::AudioChannelSet::mono()||input==juce::AudioChannelSet::stereo())&&input==layouts.getMainOutputChannelSet();
}

void BeatAudioProcessor::prepareToPlay(double sampleRate, int)
{
    sampleRateHz=sampleRate;
    const auto size=static_cast<size_t>(std::max(4096.0,sampleRateHz*8.0));
    for(auto& fx:rings)for(auto& ch:fx)ch.assign(size,0.0f);
    write=0;freePpq=0.0;lastWarpStep=std::numeric_limits<int64_t>::min();warpReadReady.fill(false);warpReadPosition.fill(0.0f);warpLoopStart.fill(0.0f);warpLoopLength.fill(0.0f);
}

float BeatAudioProcessor::readAt(int effect,int channel,float position) const noexcept
{
    const auto& ring=rings[static_cast<size_t>(effect)][static_cast<size_t>(channel)];
    if(ring.empty())return 0.0f;
    const float size=static_cast<float>(ring.size());
    float wrapped=std::fmod(position,size);if(wrapped<0.0f)wrapped+=size;
    const int a=static_cast<int>(wrapped),b=(a+1)%static_cast<int>(ring.size());
    const float fraction=wrapped-static_cast<float>(a);
    return ring[static_cast<size_t>(a)]*(1.0f-fraction)+ring[static_cast<size_t>(b)]*fraction;
}

float BeatAudioProcessor::readDelay(int effect,int channel,float delaySamples) const noexcept
{
    return readAt(effect,channel,static_cast<float>(write)-juce::jlimit(1.0f,static_cast<float>(rings[static_cast<size_t>(effect)][static_cast<size_t>(channel)].size()-2),delaySamples));
}

void BeatAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels=std::min(2,buffer.getNumChannels()), numSamples=buffer.getNumSamples();
    auto value=[this](const juce::String& id){auto* raw=parameters.getRawParameterValue(id);return raw?raw->load():0.0f;};
    double bpm=120.0,ppqAtStart=freePpq;
    if(auto* hostTransport=getPlayHead()) if(const auto pos=hostTransport->getPosition()) {
        if(const auto hostBpm=pos->getBpm())bpm=juce::jlimit(20.0,400.0,*hostBpm);
        if(const auto ppq=pos->getPpqPosition())ppqAtStart=*ppq;
    }
    constexpr std::array<float,10> beatValues {4.0f,2.0f,1.0f,0.5f,0.25f,0.125f,0.0625f,1.0f/3.0f,1.0f/6.0f,1.0f/12.0f};
    std::array<float,gridTargetCount> baseValues{};
    std::array<bool,gridTargetCount> mapped{};
    std::array<juce::RangedAudioParameter*,gridTargetCount> targetParams{};
    std::array<std::array<float,16>,gridTargetCount> gridValues{};
    for(int target=0;target<gridTargetCount;++target) {
        baseValues[static_cast<size_t>(target)]=value(gridTargetIds[target]);
        mapped[static_cast<size_t>(target)]=value("gridMap"+juce::String(target))>0.5f;
        targetParams[static_cast<size_t>(target)]=dynamic_cast<juce::RangedAudioParameter*>(parameters.getParameter(gridTargetIds[target]));
        for(int point=0;point<16;++point)gridValues[static_cast<size_t>(target)][static_cast<size_t>(point)]=value("grid"+juce::String(target)+"_"+juce::String(point));
    }
    const int gridDivision=juce::jlimit(0,9,static_cast<int>(std::round(value("gridDivision"))));
    const double gridCycle=beatValues[static_cast<size_t>(gridDivision)];
    const double beatsPerSample=bpm/(60.0*sampleRateHz);
    const float grainLength=static_cast<float>(sampleRateHz*0.12);
    std::array<float,numEffects> wet{},divisionBeats{},controls{};
    std::array<bool,numEffects> enabled{};
    auto targetValue=[&](int target,double phase) {
        const auto index=static_cast<size_t>(target);
        if(!mapped[index])return baseValues[index];
        const float position=static_cast<float>(phase*16.0);
        const int point=juce::jlimit(0,15,static_cast<int>(position)),next=(point+1)%16;
        const float fraction=position-static_cast<float>(point);
        const float normalized=gridValues[index][static_cast<size_t>(point)]*(1.0f-fraction)+gridValues[index][static_cast<size_t>(next)]*fraction;
        return targetParams[index]?targetParams[index]->convertFrom0to1(normalized):baseValues[index];
    };
    for(int s=0;s<numSamples;++s) {
        const int w=write;
        const double beatPosition=ppqAtStart+static_cast<double>(s)*beatsPerSample;
        const double gridCycles=beatPosition/gridCycle;
        const double gridPhase=gridCycles-std::floor(gridCycles);
        const float masterMix=targetValue(0,gridPhase);
        std::array<double,numEffects> phase{};
        std::array<int64_t,numEffects> step{};
        for(int i=0;i<numEffects;++i) {
            const int targetBase=1+i*4;
            enabled[static_cast<size_t>(i)]=targetValue(targetBase,gridPhase)>0.5f;
            wet[static_cast<size_t>(i)]=targetValue(targetBase+1,gridPhase);
            controls[static_cast<size_t>(i)]=targetValue(targetBase+2,gridPhase);
            const int division=juce::jlimit(0,9,static_cast<int>(std::round(targetValue(targetBase+3,gridPhase))));
            divisionBeats[static_cast<size_t>(i)]=beatValues[static_cast<size_t>(division)];
            const double cycles=beatPosition/static_cast<double>(divisionBeats[static_cast<size_t>(i)]);
            step[static_cast<size_t>(i)]=static_cast<int64_t>(std::floor(cycles));
            phase[static_cast<size_t>(i)]=cycles-std::floor(cycles);
        }
        for(int ch=0;ch<channels;++ch) {
            const float input=buffer.getSample(ch,s);float y=input;
            auto blend=[](float dry,float fx,float amount){return dry+(fx-dry)*amount;};
            // Warp plays a tempo-synced audio window at a controllable rate.
            rings[0][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
            const float warpCycleSamples=juce::jlimit(64.0f,static_cast<float>(rings[0][static_cast<size_t>(ch)].size()-2),static_cast<float>(divisionBeats[0]*60.0*sampleRateHz/bpm));
            if(ch==0&&step[0]!=lastWarpStep) {
                for(int c=0;c<channels;++c) {
                    warpLoopLength[static_cast<size_t>(c)]=warpCycleSamples;
                    warpLoopStart[static_cast<size_t>(c)]=static_cast<float>(w)-warpCycleSamples;
                    warpReadPosition[static_cast<size_t>(c)]=warpLoopStart[static_cast<size_t>(c)];
                    warpReadReady[static_cast<size_t>(c)]=true;
                }
                lastWarpStep=step[0];
            }
            if(!warpReadReady[static_cast<size_t>(ch)]) {
                warpLoopLength[static_cast<size_t>(ch)]=warpCycleSamples;
                warpLoopStart[static_cast<size_t>(ch)]=static_cast<float>(w)-warpCycleSamples;
                warpReadPosition[static_cast<size_t>(ch)]=warpLoopStart[static_cast<size_t>(ch)];
                warpReadReady[static_cast<size_t>(ch)]=true;
            }
            if(enabled[0]) {
                const float warpLength=std::max(64.0f,warpLoopLength[static_cast<size_t>(ch)]);
                float offset=std::fmod(warpReadPosition[static_cast<size_t>(ch)]-warpLoopStart[static_cast<size_t>(ch)],warpLength);if(offset<0.0f)offset+=warpLength;
                const float warpRead=readAt(0,ch,warpLoopStart[static_cast<size_t>(ch)]+offset);
                const float speed=juce::jlimit(0.25f,2.0f,controls[0]);
                const float advanced=std::fmod(offset+speed,warpLength);
                warpReadPosition[static_cast<size_t>(ch)]=warpLoopStart[static_cast<size_t>(ch)]+advanced;
                y=blend(y,warpRead,wet[0]);
            } else { warpReadReady[static_cast<size_t>(ch)]=false; }
            if(enabled[1]) {
                rings[1][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
                const float cycleSamples=static_cast<float>(divisionBeats[1]*60.0*sampleRateHz/bpm);
                const float repeats=juce::jlimit(2.0f,8.0f,controls[1]);
                const float slice=cycleSamples/repeats;
                const float within=static_cast<float>(phase[1])*cycleSamples;
                const float delay=cycleSamples-slice+std::fmod(within,slice);
                y=blend(y,readDelay(1,ch,delay),wet[1]);
            } else rings[1][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
            if(enabled[2]) {
                const float gate=phase[2]<controls[2]?1.0f:0.0f;
                y=blend(y,y*gate,wet[2]);
            }
            if(enabled[3]) {
                auto& ring=rings[3][static_cast<size_t>(ch)];ring[static_cast<size_t>(w)]=y;
                const float signedShift=(step[3]%2==0)?controls[3]:-controls[3];
                const float pitchRatio=std::pow(2.0f,signedShift/12.0f);
                const float p=std::fmod(static_cast<float>(w),grainLength)/grainLength,p2=std::fmod(p+0.5f,1.0f);
                const float d1=std::max(4.0f,grainLength*(1.0f-p)),d2=std::max(4.0f,grainLength*(1.0f-p2));
                const float g1=0.5f-0.5f*std::cos(juce::MathConstants<float>::twoPi*p),g2=0.5f-0.5f*std::cos(juce::MathConstants<float>::twoPi*p2);
                const float shifted=std::abs(signedShift)<0.01f?y:(readDelay(3,ch,d1*pitchRatio)*g1+readDelay(3,ch,d2*pitchRatio)*g2)/std::max(0.25f,g1+g2);
                y=blend(y,shifted,wet[3]);
            } else rings[3][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
            if(enabled[4]) {
                auto& ring=rings[4][static_cast<size_t>(ch)];ring[static_cast<size_t>(w)]=y;
                const uint64_t seed=static_cast<uint64_t>(step[4])*0x9e3779b97f4a7c15ULL+static_cast<uint64_t>(ch)*0x85ebca6bULL;
                const uint32_t hash=static_cast<uint32_t>((seed^(seed>>30))*0xbf58476d1ce4e5b9ULL);
                const float randomStep=static_cast<float>(hash&0xffffU)/65535.0f;
                float glitch=y;
                if(randomStep<controls[4]) {
                    const float stepLength=static_cast<float>(divisionBeats[4]*60.0*sampleRateHz/bpm);
                    glitch=readDelay(4,ch,std::max(2.0f,stepLength*0.65f));
                }
                const float bits=16.0f-controls[4]*12.0f,levels=std::pow(2.0f,bits);
                glitch=std::round(glitch*levels)/levels;
                y=blend(y,glitch,wet[4]);
            } else rings[4][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
            buffer.setSample(ch,s,input+(y-input)*masterMix);
        }
        write=(w+1)%static_cast<int>(rings[0][0].size());
    }
    freePpq=ppqAtStart+static_cast<double>(numSamples)*beatsPerSample;
}

void BeatAudioProcessor::randomizeAllParameters()
{
    auto& random=juce::Random::getSystemRandom();
    for(auto* parameter:getParameters()) {
        auto* ranged=dynamic_cast<juce::RangedAudioParameter*>(parameter);
        if(ranged==nullptr)continue;
        const float oldValue=ranged->getValue();
        const float candidateForBool=oldValue<0.5f?1.0f:0.0f;
        if(dynamic_cast<juce::AudioParameterBool*>(ranged)!=nullptr) {
            ranged->beginChangeGesture();ranged->setValueNotifyingHost(candidateForBool);ranged->endChangeGesture();
            continue;
        }
        for(int attempt=0;attempt<12;++attempt) {
            ranged->beginChangeGesture();ranged->setValueNotifyingHost(random.nextFloat());ranged->endChangeGesture();
            if(std::abs(ranged->getValue()-oldValue)>0.0001f)break;
        }
    }
}

juce::AudioProcessorEditor* BeatAudioProcessor::createEditor(){return new BeatAudioProcessorEditor(*this);}
void BeatAudioProcessor::getStateInformation(juce::MemoryBlock& dest){auto state=parameters.copyState();std::unique_ptr<juce::XmlElement> xml(state.createXml());copyXmlToBinary(*xml,dest);}
void BeatAudioProcessor::setStateInformation(const void* data,int size){std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));if(xml&&xml->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*xml));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new BeatAudioProcessor();}
