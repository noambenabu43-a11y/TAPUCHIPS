#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "TapuchipsLookAndFeel.h"

class TapuchipsRotarySlider final : public juce::Slider
{
public:
    void mouseDown(const juce::MouseEvent& e) override
    {
        lastMousePos   = e.position;
        virtualDragPos = e.position;
        juce::Slider::mouseDown(e);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const auto delta = e.position - lastMousePos;
        lastMousePos = e.position;

        const bool isFine = e.mods.isShiftDown()
                         || juce::ModifierKeys::getCurrentModifiersRealtime().isShiftDown();
        const float scale = isFine ? 0.16f : 1.0f;

        virtualDragPos += delta * scale;
        juce::Slider::mouseDrag(e.withNewPosition(virtualDragPos));
    }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        auto adjusted = wheel;
        if (e.mods.isShiftDown() || juce::ModifierKeys::getCurrentModifiersRealtime().isShiftDown())
            adjusted.deltaY *= 0.2f;
        juce::Slider::mouseWheelMove(e, adjusted);
    }

private:
    juce::Point<float> lastMousePos;
    juce::Point<float> virtualDragPos;
};

class TapuchipsDelayAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                 private juce::Timer
{
public:
    explicit TapuchipsDelayAudioProcessorEditor(TapuchipsDelayAudioProcessor&);
    ~TapuchipsDelayAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildChassisCache();
    void drawPinstripeFrame(juce::Graphics& g,
                            juce::Rectangle<float> rect,
                            float cornerNotchRadius,
                            bool topCornersNotched,
                            bool bottomCornersNotched,
                            bool sideStepNotches) const;

    TapuchipsDelayAudioProcessor& audioProcessor;
    TapuchipsLookAndFeel lookAndFeel;

    TapuchipsRotarySlider effectSlider;
    TapuchipsRotarySlider dryWetSlider;
    TapuchipsRotarySlider panRateSlider;
    TapuchipsRotarySlider reverbInSlider;
    juce::ToggleButton    bypassButton;
    juce::ToggleButton    delayChainButton;
    juce::ToggleButton    autoGainButton;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> effectAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dryWetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panRateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbInAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> delayChainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAttachment;

    bool lastBypassState     = false;
    bool lastDelayChainState = true;
    bool lastAutoGainState   = true;

    juce::Image cachedChassisImage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapuchipsDelayAudioProcessorEditor)
};
