#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <limits>

namespace {
constexpr int numEffects = 5;
const juce::StringArray onIds { "tapeOn", "stutterOn", "gateOn", "pitchOn", "glitchOn" };
const juce::StringArray effectNames { "Tape Stop", "Stutter", "Gate", "Pitch", "Glitch" };
const juce::StringArray divisions { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64", "1/8T", "1/16T", "1/32T" };
const char* divisionIds[numEffects] { "tapeDivision", "stutterDivision", "gateDivision", "pitchDivision", "glitchDivision" };
const char* controlIds[numEffects] { "tapeAmount", "stutterRepeats", "gateDuty", "pitchAmount", "glitchAmount" };
const char* controlNames[numEffects] { "Brake", "Repeats", "Open", "Shift", "Amount" };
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
    layout.add(std::make_unique<juce::AudioParameterBool>("gridSnap", "Grid Snap", true));
    for (int lane=0; lane<numEffects; ++lane)
        for (int step=0; step<16; ++step)
            layout.add(std::make_unique<juce::AudioParameterFloat>("grid"+juce::String(lane)+"_"+juce::String(step), effectNames[lane]+" Grid "+juce::String(step+1), juce::NormalisableRange<float>(0.0f,1.0f,0.001f), 1.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("tapeAmount", "Tape Stop Amount", juce::NormalisableRange<float>(0.0f,1.0f), 0.9f));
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
    write=0;freePpq=0.0;lastTapeStep=std::numeric_limits<int64_t>::min();tapeReadReady.fill(false);tapeReadPosition.fill(0.0f);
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

void BeatAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels=std::min(2,buffer.getNumChannels()), numSamples=buffer.getNumSamples();
    auto value=[this](const char* id){return parameters.getRawParameterValue(id)->load();};
    const float masterMix=value("mix");
    double bpm=120.0,ppqAtStart=freePpq;
    if(auto* hostTransport=getPlayHead()) {
        if(const auto pos=hostTransport->getPosition()) {
            if(const auto hostBpm=pos->getBpm())bpm=juce::jlimit(20.0,400.0,*hostBpm);
            if(const auto ppq=pos->getPpqPosition())ppqAtStart=*ppq;
        }
    }
    std::array<float,numEffects> wet{},divisionBeats{},controls{};
    std::array<bool,numEffects> enabled{};
    constexpr std::array<float,10> beatValues {4.0f,2.0f,1.0f,0.5f,0.25f,0.125f,0.0625f,1.0f/3.0f,1.0f/6.0f,1.0f/12.0f};
    for(int i=0;i<numEffects;++i) {
        wet[static_cast<size_t>(i)]=value(("wet"+juce::String(i)).toRawUTF8());
        enabled[static_cast<size_t>(i)]=value(onIds[i].toRawUTF8())>0.5f;
        const int division=juce::jlimit(0,9,static_cast<int>(std::round(value(divisionIds[i]))));
        divisionBeats[static_cast<size_t>(i)]=beatValues[static_cast<size_t>(division)];
        controls[static_cast<size_t>(i)]=value(controlIds[i]);
    }
    std::array<std::array<float,16>,numEffects> gridValues{};
    for(int lane=0;lane<numEffects;++lane) for(int point=0;point<16;++point) gridValues[static_cast<size_t>(lane)][static_cast<size_t>(point)]=value(("grid"+juce::String(lane)+"_"+juce::String(point)).toRawUTF8());
    const double beatsPerSample=bpm/(60.0*sampleRateHz);
    const float grainLength=static_cast<float>(sampleRateHz*0.12);
    for(int s=0;s<numSamples;++s) {
        const int w=write;
        const double beatPosition=ppqAtStart+static_cast<double>(s)*beatsPerSample;
        std::array<double,numEffects> phase{};
        std::array<int64_t,numEffects> step{};
        for(int i=0;i<numEffects;++i) {
            const double cycle=static_cast<double>(divisionBeats[static_cast<size_t>(i)]);
            const double cycles=beatPosition/cycle;
            step[static_cast<size_t>(i)]=static_cast<int64_t>(std::floor(cycles));
            phase[static_cast<size_t>(i)]=cycles-std::floor(cycles);
        }
        std::array<float,numEffects> shape{};
        for(int lane=0;lane<numEffects;++lane) { const float position=static_cast<float>(phase[static_cast<size_t>(lane)]*16.0); const int point=juce::jlimit(0,15,static_cast<int>(position)); const int next=(point+1)%16; const float fraction=position-static_cast<float>(point); shape[static_cast<size_t>(lane)]=gridValues[static_cast<size_t>(lane)][static_cast<size_t>(point)]*(1.0f-fraction)+gridValues[static_cast<size_t>(lane)][static_cast<size_t>(next)]*fraction; }
        for(int ch=0;ch<channels;++ch) {
            const float input=buffer.getSample(ch,s);float y=input;
            auto blend=[](float dry,float fx,float amount){return dry+(fx-dry)*amount;};
            // Tape Stop: slow the read head over the final half of each selected beat interval.
            rings[0][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
            if(ch==0&&step[0]!=lastTapeStep) {
                for(int c=0;c<channels;++c){tapeReadPosition[static_cast<size_t>(c)]=static_cast<float>(w)-1.0f;if(tapeReadPosition[static_cast<size_t>(c)]<0.0f)tapeReadPosition[static_cast<size_t>(c)]+=static_cast<float>(rings[0][static_cast<size_t>(c)].size());tapeReadReady[static_cast<size_t>(c)]=true;}
                lastTapeStep=step[0];
            }
            if(!tapeReadReady[static_cast<size_t>(ch)]){tapeReadPosition[static_cast<size_t>(ch)]=static_cast<float>(w)-1.0f;tapeReadReady[static_cast<size_t>(ch)]=true;}
            if(enabled[0]) {
                const float brake=static_cast<float>(juce::jlimit(0.0,1.0,(phase[0]-0.5)*2.0));
                const float speed=1.0f-controls[0]*shape[0]*brake*brake;
                const float tape=readAt(0,ch,tapeReadPosition[static_cast<size_t>(ch)]);
                tapeReadPosition[static_cast<size_t>(ch)]+=speed;
                if(tapeReadPosition[static_cast<size_t>(ch)]>=static_cast<float>(rings[0][static_cast<size_t>(ch)].size()))tapeReadPosition[static_cast<size_t>(ch)]-=static_cast<float>(rings[0][static_cast<size_t>(ch)].size());
                y=blend(y,tape,wet[0]);
            } else { tapeReadPosition[static_cast<size_t>(ch)]=static_cast<float>(w); }
            if(enabled[1]) {
                rings[1][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
                const float cycleSamples=static_cast<float>(divisionBeats[1]*60.0*sampleRateHz/bpm);
                const float repeats=juce::jlimit(2.0f,8.0f,controls[1]);
                const float slice=cycleSamples/repeats;
                const float within=static_cast<float>(phase[1])*cycleSamples;
                const float delay=cycleSamples-slice+std::fmod(within,slice);
                y=blend(y,readDelay(1,ch,delay),wet[1]*shape[1]);
            } else rings[1][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
            if(enabled[2]) {
                const float gate=phase[2]<controls[2]*shape[2]?1.0f:0.0f;
                y=blend(y,y*gate,wet[2]);
            }
            if(enabled[3]) {
                auto& ring=rings[3][static_cast<size_t>(ch)];ring[static_cast<size_t>(w)]=y;
                const float signedShift=(step[3]%2==0)?controls[3]*shape[3]:-controls[3]*shape[3];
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
                if(randomStep<controls[4]*shape[4]) {
                    const float stepLength=static_cast<float>(divisionBeats[4]*60.0*sampleRateHz/bpm);
                    glitch=readDelay(4,ch,std::max(2.0f,stepLength*0.65f));
                }
                const float bits=16.0f-controls[4]*shape[4]*12.0f,levels=std::pow(2.0f,bits);
                glitch=std::round(glitch*levels)/levels;
                y=blend(y,glitch,wet[4]);
            } else rings[4][static_cast<size_t>(ch)][static_cast<size_t>(w)]=y;
            buffer.setSample(ch,s,input+(y-input)*masterMix);
        }
        write=(w+1)%static_cast<int>(rings[0][0].size());
    }
    freePpq=ppqAtStart+static_cast<double>(numSamples)*beatsPerSample;
}

juce::AudioProcessorEditor* BeatAudioProcessor::createEditor(){return new BeatAudioProcessorEditor(*this);}
void BeatAudioProcessor::getStateInformation(juce::MemoryBlock& dest){auto state=parameters.copyState();std::unique_ptr<juce::XmlElement> xml(state.createXml());copyXmlToBinary(*xml,dest);}
void BeatAudioProcessor::setStateInformation(const void* data,int size){std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));if(xml&&xml->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*xml));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new BeatAudioProcessor();}
