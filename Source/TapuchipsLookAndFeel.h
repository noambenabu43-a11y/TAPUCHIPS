#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class TapuchipsLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TapuchipsLookAndFeel();
    ~TapuchipsLookAndFeel() override = default;

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          float minSliderPos,
                          float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    int getSliderThumbRadius(juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g,
                          juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    static void drawHexScrew(juce::Graphics& g, float cx, float cy, float radius);
    static void drawFacetedPilotLamp(juce::Graphics& g, juce::Rectangle<float> bounds, bool isLit);
    static void drawSmallStatusLed(juce::Graphics& g, juce::Rectangle<float> bounds, bool isLit);
    static void drawHardwareToggle(juce::Graphics& g, juce::Rectangle<float> bounds, bool isUp, bool isLarge, bool isHovered);
    static void drawGlowingRedLine(juce::Graphics& g, float x1, float y1, float x2, float y2, float thickness);

    static juce::Font makeSerifFont(float height, bool bold = true);
    static juce::Font makeSansFont(float height, bool bold = false);

private:
    void drawMachinedKnobBody(juce::Graphics& g,
                              float cx, float cy,
                              float radius,
                              float angle,
                              bool isLarge) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapuchipsLookAndFeel)
};
