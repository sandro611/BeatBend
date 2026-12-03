#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>
#include <limits>

class BeatAudioProcessor final : public juce::AudioProcessor
{
public:
    BeatAudioProcessor();
    ~BeatAudioProcessor() override = default;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Beat"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS parameters;
    static APVTS::ParameterLayout createParameterLayout();
    void randomizeAllParameters();
private:
    static constexpr int effectCount = 5;
    std::array<std::array<std::vector<float>, 2>, effectCount> rings;
    int write = 0;
    double sampleRateHz = 44100.0;
    double freePpq = 0.0;
    std::array<float, 2> warpReadPosition{};
    std::array<float, 2> warpLoopStart{};
    std::array<float, 2> warpLoopLength{};
    std::array<bool, 2> warpReadReady{};
    int64_t lastWarpStep = std::numeric_limits<int64_t>::min();
    float readDelay(int effect, int channel, float delaySamples) const noexcept;
    float readAt(int effect, int channel, float position) const noexcept;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BeatAudioProcessor)
};
