#include "PluginProcessor.h"
#include "PluginEditor.h"

TapuchipsDelayAudioProcessor::TapuchipsDelayAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    effectParam     = apvts.getRawParameterValue(kParamEffect);
    dryWetParam     = apvts.getRawParameterValue(kParamDryWet);
    bypassParam     = apvts.getRawParameterValue(kParamBypass);
    delayChainParam = apvts.getRawParameterValue(kParamDelayChain);
    autoGainParam   = apvts.getRawParameterValue(kParamAutoGain);
    panRateParam    = apvts.getRawParameterValue(kParamPanRate);
    reverbInParam   = apvts.getRawParameterValue(kParamReverbIn);
}

juce::AudioProcessorValueTreeState::ParameterLayout TapuchipsDelayAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve(7);

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kParamEffect, 1 },
        "Effect",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.01f),
        0.0f,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int)
            {
                return juce::String(v, 2);
            })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kParamDryWet, 1 },
        "Dry / Wet",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        50.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel("%")
            .withStringFromValueFunction([](float v, int)
            {
                return juce::String(v, 1) + "%";
            })));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { kParamBypass, 1 },
        "Bypass",
        false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { kParamDelayChain, 1 },
        "Delay Chain",
        true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { kParamAutoGain, 1 },
        "Auto Gain",
        true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kParamPanRate, 1 },
        "Auto-Pan Rate",
        juce::NormalisableRange<float>(0.10f, 10.00f, 0.001f, 0.48f),
        2.314f,
        juce::AudioParameterFloatAttributes()
            .withLabel("Hz")
            .withStringFromValueFunction([](float v, int)
            {
                return juce::String(v, 2) + " Hz";
            })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kParamReverbIn, 1 },
        "Reverb Input",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        100.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel("%")
            .withStringFromValueFunction([](float v, int)
            {
                return juce::String(v, 0) + "%";
            })));

    return { params.begin(), params.end() };
}

juce::AudioProcessorParameter* TapuchipsDelayAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter(kParamBypass);
}

void TapuchipsDelayAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dspEngine.prepare(sampleRate, samplesPerBlock);
}

void TapuchipsDelayAudioProcessor::releaseResources()
{
    dspEngine.reset();
}

bool TapuchipsDelayAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::stereo() && mainOut != juce::AudioChannelSet::mono())
        return false;

    if (mainIn != mainOut)
        return false;

    return true;
}

double TapuchipsDelayAudioProcessor::fetchHostBpm() const noexcept
{
    if (auto* playHead = getPlayHead())
    {
        if (const auto pos = playHead->getPosition())
        {
            if (const auto bpmOpt = pos->getBpm())
            {
                const double bpm = *bpmOpt;
                if (std::isfinite(bpm) && bpm >= 20.0 && bpm <= 300.0)
                    return bpm;
            }
        }
    }
    return 120.0;
}

void TapuchipsDelayAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const float effectVal    = effectParam     != nullptr ? effectParam->load(std::memory_order_relaxed) : 0.0f;
    const float dryWetPct    = dryWetParam     != nullptr ? dryWetParam->load(std::memory_order_relaxed) : 50.0f;
    const bool  isBypassed   = bypassParam     != nullptr && bypassParam->load(std::memory_order_relaxed) >= 0.5f;
    const bool  delayChainOn = delayChainParam == nullptr || delayChainParam->load(std::memory_order_relaxed) >= 0.5f;
    const bool  autoGainOn   = autoGainParam   == nullptr || autoGainParam->load(std::memory_order_relaxed) >= 0.5f;
    const float panRateHz    = panRateParam    != nullptr ? panRateParam->load(std::memory_order_relaxed) : 2.314f;
    const float reverbInPct  = reverbInParam   != nullptr ? reverbInParam->load(std::memory_order_relaxed) : 100.0f;

    const double bpm = fetchHostBpm();

    dspEngine.setParameters(effectVal,
                            dryWetPct * 0.01f,
                            isBypassed,
                            delayChainOn,
                            autoGainOn,
                            panRateHz,
                            reverbInPct * 0.01f,
                            bpm);
    dspEngine.processBlock(buffer);
}

void TapuchipsDelayAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const float effectVal    = effectParam     != nullptr ? effectParam->load(std::memory_order_relaxed) : 0.0f;
    const float dryWetPct    = dryWetParam     != nullptr ? dryWetParam->load(std::memory_order_relaxed) : 50.0f;
    const bool  delayChainOn = delayChainParam == nullptr || delayChainParam->load(std::memory_order_relaxed) >= 0.5f;
    const bool  autoGainOn   = autoGainParam   == nullptr || autoGainParam->load(std::memory_order_relaxed) >= 0.5f;
    const float panRateHz    = panRateParam    != nullptr ? panRateParam->load(std::memory_order_relaxed) : 2.314f;
    const float reverbInPct  = reverbInParam   != nullptr ? reverbInParam->load(std::memory_order_relaxed) : 100.0f;

    // Keep DSP smoothers synchronized to bypassed state so re-enabling is click-free
    dspEngine.setParameters(effectVal,
                            dryWetPct * 0.01f,
                            true,
                            delayChainOn,
                            autoGainOn,
                            panRateHz,
                            reverbInPct * 0.01f,
                            fetchHostBpm());
    dspEngine.processBlock(buffer);
}

juce::AudioProcessorEditor* TapuchipsDelayAudioProcessor::createEditor()
{
    return new TapuchipsDelayAudioProcessorEditor(*this);
}

void TapuchipsDelayAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void TapuchipsDelayAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xmlState = getXmlFromBinary(data, sizeInBytes))
    {
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TapuchipsDelayAudioProcessor();
}
