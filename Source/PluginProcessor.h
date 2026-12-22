#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "TapuchipsDsp.h"
#include <atomic>

class TapuchipsDelayAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr const char* kParamEffect     = "effect";
    static constexpr const char* kParamDryWet     = "dryWet";
    static constexpr const char* kParamBypass     = "bypass";
    static constexpr const char* kParamDelayChain = "delayChain";
    static constexpr const char* kParamAutoGain   = "autoGain";
    static constexpr const char* kParamPanRate    = "panRate";
    static constexpr const char* kParamReverbIn   = "reverbIn";

    TapuchipsDelayAudioProcessor();
    ~TapuchipsDelayAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override    { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    double fetchHostBpm() const noexcept;

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float>* effectParam     = nullptr;
    std::atomic<float>* dryWetParam     = nullptr;
    std::atomic<float>* bypassParam     = nullptr;
    std::atomic<float>* delayChainParam = nullptr;
    std::atomic<float>* autoGainParam   = nullptr;
    std::atomic<float>* panRateParam    = nullptr;
    std::atomic<float>* reverbInParam   = nullptr;

    tapuchips::TapuchipsDspEngine dspEngine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapuchipsDelayAudioProcessor)
};
