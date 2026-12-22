#include "PluginEditor.h"
#include <cmath>

namespace
{
constexpr float kBaseWidth  = 800.0f;
constexpr float kBaseHeight = 450.0f;
constexpr float kPi         = 3.14159265358979323846f;
} // namespace

TapuchipsDelayAudioProcessorEditor::TapuchipsDelayAudioProcessorEditor(TapuchipsDelayAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);

    // ------------------------------------------------------------------------
    // Central Large EFFECT Rotary Knob (0.0 to 10.0, Default 0.0)
    // ------------------------------------------------------------------------
    effectSlider.setName("EFFECT");
    effectSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    effectSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    effectSlider.setRotaryParameters(kPi * 1.25f, kPi * 2.75f, true);
    effectSlider.setDoubleClickReturnValue(true, 0.0);
    effectSlider.setScrollWheelEnabled(true);
    effectSlider.setMouseDragSensitivity(180);
    effectSlider.setPopupDisplayEnabled(true, false, this);
    addAndMakeVisible(effectSlider);

    // ------------------------------------------------------------------------
    // Right DRY / WET Rotary Knob (0% to 100%, Default 50%)
    // ------------------------------------------------------------------------
    dryWetSlider.setName("DRY_WET");
    dryWetSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    dryWetSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    dryWetSlider.setRotaryParameters(kPi * 1.25f, kPi * 2.75f, true);
    dryWetSlider.setDoubleClickReturnValue(true, 50.0);
    dryWetSlider.setScrollWheelEnabled(true);
    dryWetSlider.setMouseDragSensitivity(165);
    dryWetSlider.setPopupDisplayEnabled(true, false, this);
    addAndMakeVisible(dryWetSlider);

    // ------------------------------------------------------------------------
    // Upper-Left BYPASS Toggle Switch (Default OFF / Active)
    // ------------------------------------------------------------------------
    bypassButton.setName("BYPASS");
    bypassButton.setClickingTogglesState(true);
    bypassButton.onClick = [this] { repaint(); };
    addAndMakeVisible(bypassButton);

    // ------------------------------------------------------------------------
    // Lower-Left DELAY CHAIN Toggle Switch (Default ON)
    // ------------------------------------------------------------------------
    delayChainButton.setName("DELAY_CHAIN");
    delayChainButton.setClickingTogglesState(true);
    delayChainButton.onClick = [this] { repaint(); };
    addAndMakeVisible(delayChainButton);

    // ------------------------------------------------------------------------
    // Right Column AUTO GAIN Toggle Switch (Volume Leveling on Dry/Wet, Default ON)
    // ------------------------------------------------------------------------
    autoGainButton.setName("AUTO_GAIN");
    autoGainButton.setClickingTogglesState(true);
    autoGainButton.onClick = [this] { repaint(); };
    addAndMakeVisible(autoGainButton);

    // ------------------------------------------------------------------------
    // Right Column Horizontal Sliders: PAN RATE (Hz) & REVERB IN (%)
    // ------------------------------------------------------------------------
    panRateSlider.setName("PAN RATE");
    panRateSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    panRateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    panRateSlider.setDoubleClickReturnValue(true, 2.314);
    panRateSlider.setScrollWheelEnabled(true);
    addAndMakeVisible(panRateSlider);

    reverbInSlider.setName("REVERB IN");
    reverbInSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    reverbInSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    reverbInSlider.setDoubleClickReturnValue(true, 100.0);
    reverbInSlider.setScrollWheelEnabled(true);
    addAndMakeVisible(reverbInSlider);

    // APVTS Attachments
    auto& apvts = audioProcessor.getAPVTS();
    effectAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, TapuchipsDelayAudioProcessor::kParamEffect, effectSlider);
    dryWetAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, TapuchipsDelayAudioProcessor::kParamDryWet, dryWetSlider);
    panRateAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, TapuchipsDelayAudioProcessor::kParamPanRate, panRateSlider);
    reverbInAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, TapuchipsDelayAudioProcessor::kParamReverbIn, reverbInSlider);
    bypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, TapuchipsDelayAudioProcessor::kParamBypass, bypassButton);
    delayChainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, TapuchipsDelayAudioProcessor::kParamDelayChain, delayChainButton);
    autoGainAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, TapuchipsDelayAudioProcessor::kParamAutoGain, autoGainButton);

    lastBypassState     = bypassButton.getToggleState();
    lastDelayChainState = delayChainButton.getToggleState();
    lastAutoGainState   = autoGainButton.getToggleState();

    // FL Studio / VST3 Host Compatibility:
    // Configure resizability, 16:9 aspect ratio, and resize limits BEFORE setSize().
    // Never call these inside resized() or timer callbacks.
    setResizable(true, true);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio(16.0 / 9.0);
    setResizeLimits(640, 360, 1600, 900);
    setSize(800, 450);

    startTimerHz(30);
}

TapuchipsDelayAudioProcessorEditor::~TapuchipsDelayAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void TapuchipsDelayAudioProcessorEditor::timerCallback()
{
    const bool currentBypass   = bypassButton.getToggleState();
    const bool currentChain    = delayChainButton.getToggleState();
    const bool currentAutoGain = autoGainButton.getToggleState();

    if (currentBypass != lastBypassState
        || currentChain != lastDelayChainState
        || currentAutoGain != lastAutoGainState)
    {
        lastBypassState     = currentBypass;
        lastDelayChainState = currentChain;
        lastAutoGainState   = currentAutoGain;
        repaint();
    }
}

void TapuchipsDelayAudioProcessorEditor::drawPinstripeFrame(juce::Graphics& g,
                                                            juce::Rectangle<float> rect,
                                                            float cornerNotchRadius,
                                                            bool topCornersNotched,
                                                            bool bottomCornersNotched,
                                                            bool sideStepNotches) const
{
    const float l = rect.getX();
    const float r = rect.getRight();
    const float t = rect.getY();
    const float b = rect.getBottom();
    const float nr = cornerNotchRadius;

    juce::Path path;

    // Top edge
    if (topCornersNotched)
    {
        path.startNewSubPath(l + nr, t);
        path.lineTo(r - nr, t);
        // Concave top-right curve around screw
        path.quadraticTo(r - nr, t + nr, r, t + nr);
    }
    else
    {
        path.startNewSubPath(l, t);
        path.lineTo(r, t);
    }

    // Right edge (with subtle technical inward notch if requested)
    if (sideStepNotches)
    {
        const float midTop = t + (b - t) * 0.24f;
        const float midBot = t + (b - t) * 0.74f;
        path.lineTo(r, midTop);
        path.lineTo(r - nr * 0.28f, midTop + nr * 0.28f);
        path.lineTo(r - nr * 0.28f, midBot - nr * 0.28f);
        path.lineTo(r, midBot);
    }

    if (bottomCornersNotched)
    {
        path.lineTo(r, b - nr);
        path.quadraticTo(r - nr, b - nr, r - nr, b);
        path.lineTo(l + nr, b);
        path.quadraticTo(l + nr, b - nr, l, b - nr);
    }
    else
    {
        path.lineTo(r, b);
        path.lineTo(l, b);
    }

    // Left edge
    if (sideStepNotches)
    {
        const float midTop = t + (b - t) * 0.24f;
        const float midBot = t + (b - t) * 0.74f;
        path.lineTo(l, midBot);
        path.lineTo(l + nr * 0.28f, midBot - nr * 0.28f);
        path.lineTo(l + nr * 0.28f, midTop + nr * 0.28f);
        path.lineTo(l, midTop);
    }

    if (topCornersNotched)
    {
        path.lineTo(l, t + nr);
        path.quadraticTo(l + nr, t + nr, l + nr, t);
    }
    path.closeSubPath();

    // Multi-pass crimson neon pinstripe glow
    g.setColour(juce::Colour(0xffff1a1a).withAlpha(0.18f));
    g.strokePath(path, juce::PathStrokeType(5.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0xffff2b2b).withAlpha(0.38f));
    g.strokePath(path, juce::PathStrokeType(2.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0xffff524a));
    g.strokePath(path, juce::PathStrokeType(1.35f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

void TapuchipsDelayAudioProcessorEditor::rebuildChassisCache()
{
    const int w = std::max(1, getWidth());
    const int h = std::max(1, getHeight());
    cachedChassisImage = juce::Image(juce::Image::ARGB, w, h, true);

    juce::Graphics g(cachedChassisImage);
    const float sx = static_cast<float>(w) / kBaseWidth;
    const float sy = static_cast<float>(h) / kBaseHeight;
    g.addTransform(juce::AffineTransform::scale(sx, sy));

    // ------------------------------------------------------------------------
    // 1. Main Dark Brushed Anodized Aluminum Background
    // ------------------------------------------------------------------------
    {
        juce::ColourGradient baseGrad(juce::Colour(0xff27282d), 400.0f, 155.0f,
                                      juce::Colour(0xff0d0e10), 400.0f, 520.0f, true);
        baseGrad.addColour(0.55, juce::Colour(0xff191a1e));
        g.setGradientFill(baseGrad);
        g.fillRect(0.0f, 0.0f, kBaseWidth, kBaseHeight);
    }

    // Subtle deterministic horizontal brushed aluminum micro-grain
    for (int y = 0; y < static_cast<int>(kBaseHeight); y += 2)
    {
        const uint32_t hash = static_cast<uint32_t>(y * 2654435761u);
        const float alpha = 0.012f + static_cast<float>((hash >> 24) & 0x1F) * 0.0012f;
        const bool bright = ((hash >> 16) & 1u) != 0u;
        g.setColour((bright ? juce::Colours::white : juce::Colours::black).withAlpha(alpha));
        g.fillRect(38.0f, static_cast<float>(y), kBaseWidth - 76.0f, 1.0f);
    }

    // ------------------------------------------------------------------------
    // 2. Left & Right Gunmetal Rack Side Rails + Hex Mounting Screws
    // ------------------------------------------------------------------------
    auto drawSideRail = [&g](float x, bool isLeft)
    {
        const float rw = 38.0f;
        juce::ColourGradient railGrad(juce::Colour(0xff2a2c31), x, 0.0f,
                                      juce::Colour(0xff17181c), x + rw, 0.0f, false);
        if (!isLeft)
            railGrad = juce::ColourGradient(juce::Colour(0xff17181c), x, 0.0f,
                                            juce::Colour(0xff2a2c31), x + rw, 0.0f, false);
        g.setGradientFill(railGrad);
        g.fillRect(x, 0.0f, rw, kBaseHeight);

        // Recessed channel groove on outer side
        const float notchX = isLeft ? (x + 2.0f) : (x + rw - 11.0f);
        g.setColour(juce::Colour(0xff111215));
        g.fillRoundedRectangle(notchX, 118.0f, 9.0f, 214.0f, 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.drawRoundedRectangle(notchX, 118.0f, 9.0f, 214.0f, 2.0f, 0.8f);

        // Inner vertical seam bevel
        const float seamX = isLeft ? (x + rw - 1.5f) : (x + 0.5f);
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.fillRect(seamX, 0.0f, 2.0f, kBaseHeight);
        g.setColour(juce::Colours::white.withAlpha(0.09f));
        g.fillRect(isLeft ? seamX - 1.0f : seamX + 2.0f, 0.0f, 1.0f, kBaseHeight);

        // Two recessed rack mounting screws per rail
        const float screwX = x + rw * 0.50f;
        TapuchipsLookAndFeel::drawHexScrew(g, screwX, 62.0f, 10.5f);
        TapuchipsLookAndFeel::drawHexScrew(g, screwX, 388.0f, 10.5f);
    };

    drawSideRail(0.0f, true);
    drawSideRail(kBaseWidth - 38.0f, false);

    // ------------------------------------------------------------------------
    // 3. Top Header Faceplate & Recessed Seam
    // ------------------------------------------------------------------------
    const juce::Rectangle<float> headerOuter(48.0f, 10.0f, 704.0f, 92.0f);
    g.setColour(juce::Colour(0xff0b0c0e));
    g.fillRoundedRectangle(headerOuter.expanded(2.0f), 8.0f);
    {
        juce::ColourGradient hdrGrad(juce::Colour(0xff232428), 400.0f, 12.0f,
                                     juce::Colour(0xff131417), 400.0f, 102.0f, false);
        g.setGradientFill(hdrGrad);
        g.fillRoundedRectangle(headerOuter, 6.0f);
    }
    g.setColour(juce::Colours::white.withAlpha(0.09f));
    g.drawRoundedRectangle(headerOuter, 6.0f, 1.0f);

    // Crimson pinstripe border inside header with concave corner arcs around header screws
    drawPinstripeFrame(g, headerOuter.reduced(9.0f, 8.0f), 22.0f, true, false, false);

    // Subtle red accent dashes near top header edge
    TapuchipsLookAndFeel::drawGlowingRedLine(g, 71.0f, 92.0f, 83.0f, 92.0f, 2.2f);
    TapuchipsLookAndFeel::drawGlowingRedLine(g, 717.0f, 92.0f, 729.0f, 92.0f, 2.2f);

    // Header corner hex screws
    TapuchipsLookAndFeel::drawHexScrew(g, 65.0f, 25.0f, 7.2f);
    TapuchipsLookAndFeel::drawHexScrew(g, 735.0f, 25.0f, 7.2f);

    // Header Typography: TAPUCHIPS DELAY EFFECT (bold serif + crimson outer glow)
    {
        const auto titleBounds = juce::Rectangle<int>(100, 22, 600, 42);
        const auto titleFont   = TapuchipsLookAndFeel::makeSerifFont(35.0f, true);
        g.setFont(titleFont);

        // Multi-offset subtle crimson-red outer bloom
        const float offsets[][2] = {
            {-2.0f, 0.0f}, {2.0f, 0.0f}, {0.0f, -2.0f}, {0.0f, 2.0f},
            {-1.5f, -1.5f}, {1.5f, -1.5f}, {-1.5f, 1.5f}, {1.5f, 1.5f}
        };
        g.setColour(juce::Colour(0xffff2222).withAlpha(0.18f));
        for (const auto& off : offsets)
            g.drawText("TAPUCHIPS DELAY EFFECT",
                       titleBounds.translated(static_cast<int>(off[0]), static_cast<int>(off[1])),
                       juce::Justification::centred, false);

        g.setColour(juce::Colour(0xffff3b35).withAlpha(0.32f));
        g.drawText("TAPUCHIPS DELAY EFFECT", titleBounds.translated(0, 1), juce::Justification::centred, false);

        g.setColour(juce::Colour(0xfff7f4f2));
        g.drawText("TAPUCHIPS DELAY EFFECT", titleBounds, juce::Justification::centred, false);
    }

    // Subtitle: MULTI-STAGE ANALOG DELAY PROCESSOR • MODEL TC-70
    g.setFont(TapuchipsLookAndFeel::makeSansFont(13.2f, false));
    g.setColour(juce::Colour(0xffc9cdd3));
    g.drawText(juce::String::fromUTF8("MULTI-STAGE ANALOG DELAY PROCESSOR \xE2\x80\xA2 MODEL TC-70"),
               juce::Rectangle<int>(110, 64, 580, 22),
               juce::Justification::centred, false);

    // Corner tags: STUDIO SERIES (left) & STEREO VST3 (right)
    g.setFont(TapuchipsLookAndFeel::makeSansFont(10.0f, false));
    g.setColour(juce::Colour(0xffb4b8bf));
    g.drawText("STUDIO SERIES", juce::Rectangle<int>(69, 76, 130, 16), juce::Justification::centredLeft, false);
    g.drawText("STEREO VST3",   juce::Rectangle<int>(601, 76, 130, 16), juce::Justification::centredRight, false);

    // ------------------------------------------------------------------------
    // 4. Lower Main Control Faceplate
    // ------------------------------------------------------------------------
    const juce::Rectangle<float> mainOuter(48.0f, 110.0f, 704.0f, 329.0f);
    g.setColour(juce::Colour(0xff0b0c0e));
    g.fillRoundedRectangle(mainOuter.expanded(2.0f), 8.0f);
    {
        juce::ColourGradient bodyGrad(juce::Colour(0xff23252a), 400.0f, 240.0f,
                                      juce::Colour(0xff101114), 400.0f, 445.0f, true);
        bodyGrad.addColour(0.55, juce::Colour(0xff18191d));
        g.setGradientFill(bodyGrad);
        g.fillRoundedRectangle(mainOuter, 6.0f);
    }

    // Re-apply subtle brushed metal streaks inside lower plate
    for (int y = 114; y < 436; y += 2)
    {
        const uint32_t hash = static_cast<uint32_t>((y + 37) * 2654435761u);
        const float alpha = 0.012f + static_cast<float>((hash >> 24) & 0x1F) * 0.0010f;
        const bool bright = ((hash >> 15) & 1u) != 0u;
        g.setColour((bright ? juce::Colours::white : juce::Colours::black).withAlpha(alpha));
        g.fillRect(52.0f, static_cast<float>(y), 696.0f, 1.0f);
    }

    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawRoundedRectangle(mainOuter, 6.0f, 1.0f);

    // Lower panel glowing crimson pinstripe border with bottom corner cutouts
    drawPinstripeFrame(g, mainOuter.reduced(9.0f, 8.0f), 22.0f, false, true, true);

    // Bottom panel corner hex screws
    TapuchipsLookAndFeel::drawHexScrew(g, 65.0f, 424.0f, 7.2f);
    TapuchipsLookAndFeel::drawHexScrew(g, 735.0f, 424.0f, 7.2f);

    // ------------------------------------------------------------------------
    // 5. Static Control Legends & Labels
    // ------------------------------------------------------------------------
    // Left BYPASS legends
    g.setFont(TapuchipsLookAndFeel::makeSansFont(12.5f, false));
    g.setColour(juce::Colour(0xffcfd4db));
    g.drawText("ON",  juce::Rectangle<int>(126, 214, 64, 16), juce::Justification::centred, false);
    g.drawText("OFF", juce::Rectangle<int>(126, 286, 64, 16), juce::Justification::centred, false);

    g.setFont(TapuchipsLookAndFeel::makeSansFont(16.0f, true));
    g.setColour(juce::Colour(0xffe6eaef));
    g.drawText("BYPASS", juce::Rectangle<int>(108, 304, 100, 22), juce::Justification::centred, false);

    // Lower-left DELAY CHAIN label
    g.setFont(TapuchipsLookAndFeel::makeSansFont(15.5f, true));
    g.setColour(juce::Colour(0xffe6eaef));
    g.drawText("DELAY CHAIN", juce::Rectangle<int>(94, 388, 136, 22), juce::Justification::centred, false);

    // Center EFFECT label with crimson underline bar
    g.setFont(TapuchipsLookAndFeel::makeSansFont(23.0f, true));
    g.setColour(juce::Colour(0xfff0f2f5));
    g.drawText("EFFECT", juce::Rectangle<int>(330, 380, 140, 26), juce::Justification::centred, false);
    TapuchipsLookAndFeel::drawGlowingRedLine(g, 358.0f, 408.0f, 442.0f, 408.0f, 2.5f);

    // Right DRY / WET & AUTO GAIN labels
    g.setFont(TapuchipsLookAndFeel::makeSansFont(14.5f, true));
    g.setColour(juce::Colour(0xffe6eaef));
    g.drawText("DRY / WET", juce::Rectangle<int>(566, 266, 140, 20), juce::Justification::centred, false);

    g.setFont(TapuchipsLookAndFeel::makeSansFont(12.5f, true));
    g.setColour(juce::Colour(0xffdde1e8));
    g.drawText("AUTO GAIN", juce::Rectangle<int>(618, 298, 100, 20), juce::Justification::centredLeft, false);
}

void TapuchipsDelayAudioProcessorEditor::paint(juce::Graphics& g)
{
    if (cachedChassisImage.isNull()
        || cachedChassisImage.getWidth() != getWidth()
        || cachedChassisImage.getHeight() != getHeight())
    {
        rebuildChassisCache();
    }

    g.drawImageAt(cachedChassisImage, 0, 0);

    // Draw dynamic glowing indicators (Pilot Lamp, Delay Chain LED, Auto Gain LED) in 800x450 coordinates
    const float sx = static_cast<float>(getWidth()) / kBaseWidth;
    const float sy = static_cast<float>(getHeight()) / kBaseHeight;
    g.addTransform(juce::AffineTransform::scale(sx, sy));

    // Upper-left faceted ruby pilot lamp: glows brightly when BYPASS is OFF (active)
    const bool effectActive = !bypassButton.getToggleState();
    TapuchipsLookAndFeel::drawFacetedPilotLamp(g, juce::Rectangle<float>(128.0f, 134.0f, 60.0f, 60.0f), effectActive);

    // Lower-left DELAY CHAIN red LED: lit bright crimson when DELAY CHAIN is ON
    const bool delayChainLit = delayChainButton.getToggleState();
    TapuchipsLookAndFeel::drawSmallStatusLed(g, juce::Rectangle<float>(187.0f, 355.0f, 18.0f, 18.0f), delayChainLit);

    // Right column AUTO GAIN red LED: lit bright crimson when AUTO GAIN volume leveling is ON
    const bool autoGainLit = autoGainButton.getToggleState();
    TapuchipsLookAndFeel::drawSmallStatusLed(g, juce::Rectangle<float>(595.0f, 301.0f, 14.0f, 14.0f), autoGainLit);
}

void TapuchipsDelayAudioProcessorEditor::resized()
{
    const float sx = static_cast<float>(getWidth()) / kBaseWidth;
    const float sy = static_cast<float>(getHeight()) / kBaseHeight;

    auto scaledRect = [sx, sy](float x, float y, float w, float h) -> juce::Rectangle<int>
    {
        return juce::Rectangle<float>(x * sx, y * sy, w * sx, h * sy).toNearestInt();
    };

    // Center Extra-Large EFFECT Rotary Knob + Calibrated Dial
    effectSlider.setBounds(scaledRect(262.0f, 128.0f, 276.0f, 276.0f));

    // Right Upper DRY / WET Rotary Knob + Calibrated Scale
    dryWetSlider.setBounds(scaledRect(560.0f, 120.0f, 152.0f, 152.0f));

    // Right Mid AUTO GAIN Toggle Switch
    autoGainButton.setBounds(scaledRect(558.0f, 292.0f, 34.0f, 32.0f));

    // Right Lower Precision Sliders: PAN RATE & REVERB IN
    panRateSlider.setBounds(scaledRect(554.0f, 330.0f, 162.0f, 42.0f));
    reverbInSlider.setBounds(scaledRect(554.0f, 376.0f, 162.0f, 42.0f));

    // Upper-Left BYPASS Toggle Switch
    bypassButton.setBounds(scaledRect(130.0f, 229.0f, 56.0f, 58.0f));

    // Lower-Left DELAY CHAIN Toggle Switch
    delayChainButton.setBounds(scaledRect(135.0f, 342.0f, 46.0f, 44.0f));

    rebuildChassisCache();
}
