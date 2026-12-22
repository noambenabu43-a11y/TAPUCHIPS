#include "TapuchipsLookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

const juce::Colour kCrimsonBright { 0xffff4b45 };
const juce::Colour kCrimsonCore   { 0xffff2626 };
const juce::Colour kCrimsonDim    { 0xff7a1b1b };
const juce::Colour kSilverText    { 0xffd8dce2 };
const juce::Colour kMutedSilver   { 0xffaeb4bc };
} // namespace

TapuchipsLookAndFeel::TapuchipsLookAndFeel()
{
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxTextColourId, kSilverText);
}

juce::Font TapuchipsLookAndFeel::makeSerifFont(float height, bool bold)
{
    auto opts = juce::FontOptions()
                    .withName(juce::Font::getDefaultSerifFontName())
                    .withHeight(height);
    if (bold)
        opts = opts.withStyle("Bold");
    return juce::Font(opts);
}

juce::Font TapuchipsLookAndFeel::makeSansFont(float height, bool bold)
{
    auto opts = juce::FontOptions()
                    .withName(juce::Font::getDefaultSansSerifFontName())
                    .withHeight(height);
    if (bold)
        opts = opts.withStyle("Bold");
    return juce::Font(opts);
}

void TapuchipsLookAndFeel::drawGlowingRedLine(juce::Graphics& g, float x1, float y1, float x2, float y2, float thickness)
{
    g.setColour(kCrimsonCore.withAlpha(0.22f));
    g.drawLine(x1, y1, x2, y2, thickness * 4.2f);
    g.setColour(kCrimsonCore.withAlpha(0.45f));
    g.drawLine(x1, y1, x2, y2, thickness * 2.2f);
    g.setColour(kCrimsonBright);
    g.drawLine(x1, y1, x2, y2, thickness);
}

void TapuchipsLookAndFeel::drawHexScrew(juce::Graphics& g, float cx, float cy, float radius)
{
    // Recessed socket shadow
    g.setColour(juce::Colour(0xff060608));
    g.fillEllipse(cx - radius * 1.18f, cy - radius * 1.18f, radius * 2.36f, radius * 2.36f);

    // Metallic bevel ring
    juce::ColourGradient rimGrad(juce::Colour(0xff52555c), cx - radius, cy - radius,
                                 juce::Colour(0xff141518), cx + radius, cy + radius, false);
    g.setGradientFill(rimGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Inner dark cap
    juce::ColourGradient capGrad(juce::Colour(0xff2c2e33), cx - radius * 0.5f, cy - radius * 0.6f,
                                 juce::Colour(0xff101114), cx + radius * 0.6f, cy + radius * 0.6f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - radius * 0.80f, cy - radius * 0.80f, radius * 1.60f, radius * 1.60f);

    // Hex socket recess
    juce::Path hex;
    const float hr = radius * 0.44f;
    for (int i = 0; i < 6; ++i)
    {
        const float a = kPi / 6.0f + static_cast<float>(i) * (kPi / 3.0f);
        const float px = cx + std::cos(a) * hr;
        const float py = cy + std::sin(a) * hr;
        if (i == 0)
            hex.startNewSubPath(px, py);
        else
            hex.lineTo(px, py);
    }
    hex.closeSubPath();

    g.setColour(juce::Colour(0xff050507));
    g.fillPath(hex);
    g.setColour(juce::Colour(0xff464950).withAlpha(0.55f));
    g.strokePath(hex, juce::PathStrokeType(std::max(0.7f, radius * 0.08f)));
}

void TapuchipsLookAndFeel::drawFacetedPilotLamp(juce::Graphics& g, juce::Rectangle<float> bounds, bool isLit)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float r  = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;

    // Outer ambient red glow halo cast onto faceplate when lit
    if (isLit)
    {
        juce::ColourGradient halo(juce::Colour(0xffff261a).withAlpha(0.48f), cx, cy,
                                  juce::Colour(0xffff0000).withAlpha(0.0f), cx + r * 2.35f, cy, true);
        halo.addColour(0.35, juce::Colour(0xffe01515).withAlpha(0.26f));
        g.setGradientFill(halo);
        g.fillEllipse(cx - r * 2.35f, cy - r * 2.35f, r * 4.7f, r * 4.7f);
    }

    // Drop shadow under bezel
    g.setColour(juce::Colours::black.withAlpha(0.72f));
    g.fillEllipse(cx - r * 1.06f, cy - r * 0.98f, r * 2.12f, r * 2.12f);

    // Knurled dark-chrome outer bezel
    juce::ColourGradient bezelGrad(juce::Colour(0xff787d86), cx - r * 0.7f, cy - r * 0.8f,
                                   juce::Colour(0xff191b1f), cx + r * 0.7f, cy + r * 0.8f, false);
    g.setGradientFill(bezelGrad);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    // Fine radial knurling notches around rim
    const int knurls = 44;
    for (int i = 0; i < knurls; ++i)
    {
        const float a = static_cast<float>(i) * (kTwoPi / static_cast<float>(knurls));
        const float ca = std::cos(a);
        const float sa = std::sin(a);
        g.setColour((i & 1) == 0 ? juce::Colours::black.withAlpha(0.45f)
                                 : juce::Colours::white.withAlpha(0.18f));
        g.drawLine(cx + ca * r * 0.84f, cy + sa * r * 0.84f,
                   cx + ca * r * 0.99f, cy + sa * r * 0.99f,
                   std::max(0.8f, r * 0.045f));
    }

    // Inner metallic retaining ring
    const float innerR = r * 0.82f;
    juce::ColourGradient innerBezel(juce::Colour(0xff1e2025), cx - innerR, cy - innerR,
                                    juce::Colour(0xff6b7078), cx + innerR, cy + innerR, false);
    g.setGradientFill(innerBezel);
    g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

    // Ruby gemstone base
    const float gemR = r * 0.74f;
    if (isLit)
    {
        juce::ColourGradient gemBase(juce::Colour(0xffff9a5c), cx, cy,
                                     juce::Colour(0xff7a050b), cx + gemR, cy, true);
        gemBase.addColour(0.32, juce::Colour(0xffff2b1e));
        gemBase.addColour(0.72, juce::Colour(0xffc90a15));
        g.setGradientFill(gemBase);
    }
    else
    {
        juce::ColourGradient gemBase(juce::Colour(0xff521216), cx - gemR * 0.25f, cy - gemR * 0.25f,
                                     juce::Colour(0xff180406), cx + gemR, cy + gemR, true);
        g.setGradientFill(gemBase);
    }
    g.fillEllipse(cx - gemR, cy - gemR, gemR * 2.0f, gemR * 2.0f);

    // Multi-faceted diamond jewel polygons (8 outer facets + 8 inner crown facets + octagonal table)
    constexpr int kSides = 8;
    const float midR   = gemR * 0.62f;
    const float tableR = gemR * 0.30f;

    auto pt = [cx, cy](float rad, float ang) -> juce::Point<float>
    {
        return { cx + std::cos(ang) * rad, cy + std::sin(ang) * rad };
    };

    for (int i = 0; i < kSides; ++i)
    {
        const float a0 = static_cast<float>(i) * (kTwoPi / kSides) - kPi * 0.125f;
        const float a1 = static_cast<float>(i + 1) * (kTwoPi / kSides) - kPi * 0.125f;
        const float aMid = 0.5f * (a0 + a1);

        // Outer bezel facet
        juce::Path outerFacet;
        outerFacet.startNewSubPath(pt(gemR, a0));
        outerFacet.lineTo(pt(gemR, a1));
        outerFacet.lineTo(pt(midR, aMid));
        outerFacet.closeSubPath();

        const float shade = 0.5f + 0.5f * std::sin(aMid * 2.0f - 0.8f);
        if (isLit)
            g.setColour(juce::Colour(0xffff402e).interpolatedWith(juce::Colour(0xff6b0308), shade * 0.72f).withAlpha(0.72f));
        else
            g.setColour(juce::Colour(0xff4a1014).interpolatedWith(juce::Colour(0xff140305), shade * 0.75f).withAlpha(0.78f));
        g.fillPath(outerFacet);

        // Inner kite facet connecting mid-ring to octagonal table
        juce::Path innerFacet;
        innerFacet.startNewSubPath(pt(midR, aMid));
        innerFacet.lineTo(pt(gemR, a1));
        innerFacet.lineTo(pt(tableR, a1));
        innerFacet.lineTo(pt(tableR, a0));
        innerFacet.closeSubPath();

        if (isLit)
            g.setColour(juce::Colour(0xffff8a52).interpolatedWith(juce::Colour(0xffb80a12), (1.0f - shade) * 0.65f).withAlpha(0.58f));
        else
            g.setColour(juce::Colour(0xff5e181d).interpolatedWith(juce::Colour(0xff220608), (1.0f - shade) * 0.7f).withAlpha(0.60f));
        g.fillPath(innerFacet);

        // Crisp facet ridge highlights
        g.setColour((isLit ? juce::Colour(0xffffc8a0) : juce::Colour(0xff8c484e)).withAlpha(isLit ? 0.42f : 0.22f));
        g.drawLine(juce::Line<float>(pt(tableR, a0), pt(midR, aMid)), std::max(0.6f, r * 0.03f));
        g.drawLine(juce::Line<float>(pt(midR, aMid), pt(gemR, a0)), std::max(0.6f, r * 0.025f));
    }

    // Central table facet & incandescent hot-spot
    if (isLit)
    {
        juce::ColourGradient core(juce::Colour(0xfffff8dc), cx, cy,
                                  juce::Colour(0xffff3c22).withAlpha(0.0f), cx + gemR * 0.62f, cy, true);
        core.addColour(0.32, juce::Colour(0xffffb56b).withAlpha(0.92f));
        g.setGradientFill(core);
        g.fillEllipse(cx - gemR * 0.62f, cy - gemR * 0.62f, gemR * 1.24f, gemR * 1.24f);
    }

    // Subtle top-left glass specular crescent
    g.setColour(juce::Colours::white.withAlpha(isLit ? 0.34f : 0.16f));
    g.fillEllipse(cx - gemR * 0.56f, cy - gemR * 0.64f, gemR * 0.52f, gemR * 0.28f);
}

void TapuchipsLookAndFeel::drawSmallStatusLed(juce::Graphics& g, juce::Rectangle<float> bounds, bool isLit)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float r  = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;

    if (isLit)
    {
        juce::ColourGradient halo(juce::Colour(0xffff2d24).withAlpha(0.60f), cx, cy,
                                  juce::Colour(0xffff0000).withAlpha(0.0f), cx + r * 2.6f, cy, true);
        g.setGradientFill(halo);
        g.fillEllipse(cx - r * 2.6f, cy - r * 2.6f, r * 5.2f, r * 5.2f);
    }

    // Machined metallic bezel
    juce::ColourGradient bezel(juce::Colour(0xff6b7078), cx - r, cy - r,
                               juce::Colour(0xff141619), cx + r, cy + r, false);
    g.setGradientFill(bezel);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    const float lensR = r * 0.72f;
    if (isLit)
    {
        juce::ColourGradient ledGrad(juce::Colour(0xffffefe0), cx - lensR * 0.18f, cy - lensR * 0.18f,
                                     juce::Colour(0xffc90910), cx + lensR, cy + lensR, true);
        ledGrad.addColour(0.35, juce::Colour(0xffff3b2f));
        g.setGradientFill(ledGrad);
    }
    else
    {
        juce::ColourGradient ledGrad(juce::Colour(0xff4a1216), cx - lensR * 0.2f, cy - lensR * 0.2f,
                                     juce::Colour(0xff180507), cx + lensR, cy + lensR, true);
        g.setGradientFill(ledGrad);
    }
    g.fillEllipse(cx - lensR, cy - lensR, lensR * 2.0f, lensR * 2.0f);
}

void TapuchipsLookAndFeel::drawHardwareToggle(juce::Graphics& g,
                                              juce::Rectangle<float> bounds,
                                              bool isUp,
                                              bool isLarge,
                                              bool isHovered)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float r  = std::min(bounds.getWidth(), bounds.getHeight()) * (isLarge ? 0.36f : 0.38f);

    // Shadow on faceplate
    g.setColour(juce::Colours::black.withAlpha(0.68f));
    g.fillEllipse(cx - r * 1.18f, cy - r * 1.05f, r * 2.36f, r * 2.36f);

    // Outer hexagonal mounting nut
    juce::Path hexNut;
    const float hexR = r * 1.15f;
    for (int i = 0; i < 6; ++i)
    {
        const float a = static_cast<float>(i) * (kPi / 3.0f);
        const float px = cx + std::cos(a) * hexR;
        const float py = cy + std::sin(a) * hexR;
        if (i == 0)
            hexNut.startNewSubPath(px, py);
        else
            hexNut.lineTo(px, py);
    }
    hexNut.closeSubPath();

    juce::ColourGradient nutGrad(juce::Colour(isHovered ? 0xff7f858f : 0xff6e737d), cx - hexR, cy - hexR,
                                 juce::Colour(0xff191b1f), cx + hexR, cy + hexR, false);
    g.setGradientFill(nutGrad);
    g.fillPath(hexNut);
    g.setColour(juce::Colours::white.withAlpha(0.22f));
    g.strokePath(hexNut, juce::PathStrokeType(std::max(0.8f, r * 0.06f)));

    // Threaded inner washer & bushing
    const float washR = r * 0.80f;
    juce::ColourGradient washGrad(juce::Colour(0xff23252a), cx - washR, cy - washR,
                                  juce::Colour(0xff636870), cx + washR, cy + washR, false);
    g.setGradientFill(washGrad);
    g.fillEllipse(cx - washR, cy - washR, washR * 2.0f, washR * 2.0f);

    const float recessR = r * 0.56f;
    g.setColour(juce::Colour(0xff08090b));
    g.fillEllipse(cx - recessR, cy - recessR, recessR * 2.0f, recessR * 2.0f);

    // Metallic toggle bat pointing UP or DOWN
    const float batLen = r * (isLarge ? 1.12f : 1.05f);
    const float tipY   = isUp ? (cy - batLen) : (cy + batLen);
    const float baseW  = r * 0.32f;
    const float tipR   = r * 0.36f;

    // Cast shadow from bat
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawLine(cx + r * 0.14f, cy + r * 0.12f,
               cx + r * 0.22f, tipY + (isUp ? r * 0.16f : r * 0.22f),
               baseW * 1.4f);

    // Tapered chrome shaft
    juce::Path shaft;
    shaft.startNewSubPath(cx - baseW * 0.72f, cy);
    shaft.lineTo(cx + baseW * 0.72f, cy);
    shaft.lineTo(cx + tipR * 0.92f, tipY);
    shaft.lineTo(cx - tipR * 0.92f, tipY);
    shaft.closeSubPath();

    juce::ColourGradient chromeGrad(juce::Colour(0xff26292e), cx - tipR, cy,
                                    juce::Colour(0xff14161a), cx + tipR, cy, false);
    chromeGrad.addColour(0.32, juce::Colour(0xffd2d7df));
    chromeGrad.addColour(0.52, juce::Colour(0xffffffff));
    chromeGrad.addColour(0.75, juce::Colour(0xff5a5f68));
    g.setGradientFill(chromeGrad);
    g.fillPath(shaft);

    // Rounded chrome ball tip
    juce::ColourGradient tipGrad(juce::Colour(0xfff4f7fb), cx - tipR * 0.32f, tipY - tipR * 0.34f,
                                 juce::Colour(0xff1b1d22), cx + tipR * 0.75f, tipY + tipR * 0.75f, true);
    tipGrad.addColour(0.45, juce::Colour(0xff8e949e));
    g.setGradientFill(tipGrad);
    g.fillEllipse(cx - tipR, tipY - tipR, tipR * 2.0f, tipR * 2.0f);
}

void TapuchipsLookAndFeel::drawToggleButton(juce::Graphics& g,
                                            juce::ToggleButton& button,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool /*shouldDrawButtonAsDown*/)
{
    const bool isBypassSwitch = button.getName() == "BYPASS";
    // BYPASS: toggleState==false means effect ACTIVE (bat UP toward ON, pilot lamp LIT);
    //         toggleState==true means BYPASSED (bat DOWN toward OFF, pilot lamp DIM).
    // DELAY CHAIN: toggleState==true means CHAIN ON (bat UP, LED LIT); false means OFF (bat DOWN, LED DIM).
    const bool batUp = isBypassSwitch ? !button.getToggleState() : button.getToggleState();
    drawHardwareToggle(g, button.getLocalBounds().toFloat(), batUp, isBypassSwitch, shouldDrawButtonAsHighlighted);
}

void TapuchipsLookAndFeel::drawMachinedKnobBody(juce::Graphics& g,
                                                float cx, float cy,
                                                float radius,
                                                float angle,
                                                bool isLarge) const
{
    // Subtle red underglow shadow beneath the machined knob
    {
        juce::ColourGradient glow(juce::Colour(0xffff2626).withAlpha(isLarge ? 0.24f : 0.18f),
                                  cx, cy + radius * 0.15f,
                                  juce::Colour(0xffff0000).withAlpha(0.0f),
                                  cx + radius * 1.32f, cy + radius * 0.15f, true);
        g.setGradientFill(glow);
        g.fillEllipse(cx - radius * 1.32f, cy - radius * 1.20f, radius * 2.64f, radius * 2.64f);
    }

    // Grounded contact drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.82f));
    g.fillEllipse(cx - radius * 1.04f, cy - radius * 0.94f, radius * 2.08f, radius * 2.08f);

    // Outer knurled dark-anodized skirt
    juce::ColourGradient outerBevel(juce::Colour(0xff52555d), cx - radius * 0.7f, cy - radius * 0.85f,
                                    juce::Colour(0xff0b0c0e), cx + radius * 0.7f, cy + radius * 0.85f, false);
    g.setGradientFill(outerBevel);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    const int knurlCount = isLarge ? 72 : 40;
    for (int i = 0; i < knurlCount; ++i)
    {
        const float a = static_cast<float>(i) * (kTwoPi / static_cast<float>(knurlCount));
        const float ca = std::cos(a);
        const float sa = std::sin(a);
        g.setColour((i & 1) == 0 ? juce::Colours::black.withAlpha(0.45f)
                                 : juce::Colours::white.withAlpha(0.11f));
        g.drawLine(cx + ca * radius * 0.88f, cy + sa * radius * 0.88f,
                   cx + ca * radius * 0.99f, cy + sa * radius * 0.99f,
                   std::max(0.8f, radius * 0.022f));
    }

    // Recessed glossy metallic collar ring
    const float collarR = radius * 0.88f;
    juce::ColourGradient collarGrad(juce::Colour(0xff101114), cx - collarR, cy - collarR,
                                    juce::Colour(0xff5e626b), cx + collarR, cy + collarR, false);
    g.setGradientFill(collarGrad);
    g.fillEllipse(cx - collarR, cy - collarR, collarR * 2.0f, collarR * 2.0f);

    // Raised beveled aluminum top cap
    const float capR = radius * 0.79f;
    g.setColour(juce::Colour(0xff090a0c));
    g.fillEllipse(cx - capR * 1.03f, cy - capR * 1.03f, capR * 2.06f, capR * 2.06f);

    // Simulate conical turned-metal anisotropic sheen via layered radial wedges
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clipCircle;
        clipCircle.addEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.reduceClipRegion(clipCircle);

        g.setColour(juce::Colour(0xff1c1e22));
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        constexpr int kWedges = 48;
        for (int i = 0; i < kWedges; ++i)
        {
            const float a0 = static_cast<float>(i) * (kTwoPi / kWedges);
            const float a1 = static_cast<float>(i + 1) * (kTwoPi / kWedges) + 0.015f;
            const float midA = 0.5f * (a0 + a1);
            // Two bright diagonal specular lobes at ~135 deg and ~315 deg like brushed turned aluminum
            const float lobe = 0.5f + 0.5f * std::cos(2.0f * (midA - 0.72f));
            const float lum  = 0.09f + 0.24f * std::pow(lobe, 1.8f);

            juce::Path wedge;
            wedge.startNewSubPath(cx, cy);
            wedge.lineTo(cx + std::cos(a0) * capR * 1.05f, cy + std::sin(a0) * capR * 1.05f);
            wedge.lineTo(cx + std::cos(a1) * capR * 1.05f, cy + std::sin(a1) * capR * 1.05f);
            wedge.closeSubPath();

            g.setColour(juce::Colour::fromFloatRGBA(lum, lum * 1.02f, lum * 1.06f, 1.0f));
            g.fillPath(wedge);
        }

        // Subtle concentric lathe micro-grooves
        for (int ring = 1; ring <= 14; ++ring)
        {
            const float rr = capR * (static_cast<float>(ring) / 14.5f);
            g.setColour(((ring & 1) == 0 ? juce::Colours::white : juce::Colours::black)
                            .withAlpha(isLarge ? 0.045f : 0.035f));
            g.drawEllipse(cx - rr, cy - rr, rr * 2.0f, rr * 2.0f, 0.75f);
        }
    }

    // Crisp specular edge ring around top cap
    juce::ColourGradient capRim(juce::Colour(0xff8e949f).withAlpha(0.65f), cx - capR, cy - capR,
                                juce::Colour(0xff0b0c0e).withAlpha(0.85f), cx + capR, cy + capR, false);
    g.setGradientFill(capRim);
    g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, std::max(1.2f, radius * 0.025f));

    // Glowing crimson-red indicator line (JUCE angle 0 = 12 o'clock clockwise)
    const float dx = std::sin(angle);
    const float dy = -std::cos(angle);
    const float innerStart = capR * (isLarge ? 0.44f : 0.34f);
    const float outerEnd   = radius * 0.96f;

    const float ix1 = cx + dx * innerStart;
    const float iy1 = cy + dy * innerStart;
    const float ix2 = cx + dx * outerEnd;
    const float iy2 = cy + dy * outerEnd;

    const float indWidth = std::max(2.2f, radius * (isLarge ? 0.048f : 0.065f));
    g.setColour(kCrimsonCore.withAlpha(0.28f));
    g.drawLine(ix1, iy1, ix2, iy2, indWidth * 3.2f);
    g.setColour(kCrimsonCore.withAlpha(0.58f));
    g.drawLine(ix1, iy1, ix2, iy2, indWidth * 1.75f);
    g.setColour(juce::Colour(0xffff6458));
    g.drawLine(ix1, iy1, ix2, iy2, indWidth);
    g.setColour(juce::Colour(0xffffded8).withAlpha(0.85f));
    g.drawLine(ix1, iy1, ix2, iy2, indWidth * 0.36f);
}

void TapuchipsLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                            int x, int y, int width, int height,
                                            float sliderPosProportional,
                                            float rotaryStartAngle,
                                            float rotaryEndAngle,
                                            juce::Slider& slider)
{
    const bool isEffectKnob = slider.getName() == "EFFECT";
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height));
    const float cx   = bounds.getCentreX();
    const float cy   = bounds.getCentreY();
    const float size = std::min(bounds.getWidth(), bounds.getHeight());

    const float valueAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    if (isEffectKnob)
    {
        const float knobR    = size * 0.305f;
        const float tickInR  = size * 0.345f;
        const float tickOutR = size * 0.388f;
        const float arcR     = size * 0.390f;
        const float labelR   = size * 0.456f;

        // Background full scale crimson arc (dim)
        {
            juce::Path bgArc;
            bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
            g.setColour(kCrimsonCore.withAlpha(0.22f));
            g.strokePath(bgArc, juce::PathStrokeType(size * 0.018f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(kCrimsonBright.withAlpha(0.62f));
            g.strokePath(bgArc, juce::PathStrokeType(size * 0.0075f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Active glowing crimson arc from 0 up to current value
        if (sliderPosProportional > 0.002f)
        {
            juce::Path activeArc;
            activeArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, valueAngle, true);
            g.setColour(kCrimsonCore.withAlpha(0.32f));
            g.strokePath(activeArc, juce::PathStrokeType(size * 0.032f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xffff6e64));
            g.strokePath(activeArc, juce::PathStrokeType(size * 0.011f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Calibrated ticks: 11 major (0..10) + 5 minor per interval (50 steps)
        constexpr int kTotalTicks = 50;
        for (int i = 0; i <= kTotalTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(kTotalTicks);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const bool isMajor  = (i % 5) == 0;
            const bool isActive = t <= sliderPosProportional + 0.005f;

            const float sx = std::sin(a);
            const float sy = -std::cos(a);
            const float r0 = tickInR;
            const float r1 = isMajor ? (tickOutR + size * 0.018f) : tickOutR;

            g.setColour(isActive ? juce::Colour(0xffff6a60) : kCrimsonBright.withAlpha(isMajor ? 0.85f : 0.55f));
            g.drawLine(cx + sx * r0, cy + sy * r0,
                       cx + sx * r1, cy + sy * r1,
                       isMajor ? std::max(1.6f, size * 0.0072f) : std::max(0.9f, size * 0.0038f));
        }

        // Numerals 0..10
        g.setFont(makeSansFont(size * 0.056f, true));
        for (int n = 0; n <= 10; ++n)
        {
            const float t = static_cast<float>(n) / 10.0f;
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float lx = cx + std::sin(a) * labelR;
            const float ly = cy - std::cos(a) * labelR;
            const bool isLit = t <= sliderPosProportional + 0.01f;

            g.setColour(kCrimsonCore.withAlpha(isLit ? 0.42f : 0.18f));
            g.drawText(juce::String(n),
                       juce::Rectangle<float>(lx - size * 0.07f, ly - size * 0.04f, size * 0.14f, size * 0.08f).toNearestInt(),
                       juce::Justification::centred, false);

            g.setColour(isLit ? juce::Colour(0xffff8a80) : juce::Colour(0xffe0605a));
            g.drawText(juce::String(n),
                       juce::Rectangle<float>(lx - size * 0.07f, ly - size * 0.04f, size * 0.14f, size * 0.08f).toNearestInt(),
                       juce::Justification::centred, false);
        }

        // (MIN) and (MAX) captions beneath 0 and 10
        g.setFont(makeSansFont(size * 0.038f, false));
        g.setColour(kMutedSilver);
        const float minX = cx + std::sin(rotaryStartAngle) * labelR;
        const float minY = cy - std::cos(rotaryStartAngle) * labelR + size * 0.052f;
        const float maxX = cx + std::sin(rotaryEndAngle) * labelR;
        const float maxY = cy - std::cos(rotaryEndAngle) * labelR + size * 0.052f;

        g.drawText("(MIN)", juce::Rectangle<float>(minX - size * 0.10f, minY - size * 0.028f, size * 0.20f, size * 0.056f).toNearestInt(),
                   juce::Justification::centred, false);
        g.drawText("(MAX)", juce::Rectangle<float>(maxX - size * 0.10f, maxY - size * 0.028f, size * 0.20f, size * 0.056f).toNearestInt(),
                   juce::Justification::centred, false);

        drawMachinedKnobBody(g, cx, cy, knobR, valueAngle, true);
    }
    else
    {
        // DRY / WET smaller rotary knob
        const float knobR    = size * 0.255f;
        const float arcR     = size * 0.340f;
        const float tickOutR = size * 0.370f;
        const float labelR   = size * 0.448f;

        // Dim full arc
        {
            juce::Path bgArc;
            bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
            g.setColour(kCrimsonCore.withAlpha(0.24f));
            g.strokePath(bgArc, juce::PathStrokeType(size * 0.026f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(kCrimsonBright.withAlpha(0.70f));
            g.strokePath(bgArc, juce::PathStrokeType(size * 0.011f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Active glowing progress arc
        if (sliderPosProportional > 0.002f)
        {
            juce::Path activeArc;
            activeArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, valueAngle, true);
            g.setColour(kCrimsonCore.withAlpha(0.36f));
            g.strokePath(activeArc, juce::PathStrokeType(size * 0.042f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xffff786e));
            g.strokePath(activeArc, juce::PathStrokeType(size * 0.015f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 20 calibrated ticks around DRY / WET arc
        constexpr int kMixTicks = 20;
        for (int i = 0; i <= kMixTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(kMixTicks);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const bool isMajor = (i % 5) == 0;
            const float sx = std::sin(a);
            const float sy = -std::cos(a);

            const float r0 = arcR;
            const float r1 = isMajor ? (tickOutR + size * 0.018f) : (arcR + size * 0.022f);
            g.setColour(kCrimsonBright.withAlpha(isMajor ? 0.92f : 0.58f));
            g.drawLine(cx + sx * r0, cy + sy * r0,
                       cx + sx * r1, cy + sy * r1,
                       isMajor ? std::max(1.5f, size * 0.010f) : std::max(0.9f, size * 0.0055f));
        }

        // 0%, 25, 50, 75, 100% labels
        g.setFont(makeSansFont(size * 0.068f, false));
        g.setColour(kSilverText);

        struct MixMark { float norm; const char* text; float xOff; float yOff; };
        const MixMark marks[] = {
            { 0.00f, "0%",   -size * 0.065f,  size * 0.00f },
            { 0.25f, "25",   -size * 0.032f,  size * 0.00f },
            { 0.50f, "50",    0.0f,          -size * 0.01f },
            { 0.75f, "75",    size * 0.032f,  size * 0.00f },
            { 1.00f, "100%",  size * 0.088f,  size * 0.00f }
        };

        for (const auto& m : marks)
        {
            const float a  = rotaryStartAngle + m.norm * (rotaryEndAngle - rotaryStartAngle);
            const float lx = cx + std::sin(a) * labelR + m.xOff;
            const float ly = cy - std::cos(a) * labelR + m.yOff;
            g.drawText(m.text,
                       juce::Rectangle<float>(lx - size * 0.14f, ly - size * 0.045f, size * 0.28f, size * 0.09f).toNearestInt(),
                       juce::Justification::centred, false);
        }

        // DRY / WET sub-labels beneath 0% and 100%
        g.setFont(makeSansFont(size * 0.064f, false));
        g.setColour(kMutedSilver);
        const float dryX = cx + std::sin(rotaryStartAngle) * (arcR + size * 0.06f);
        const float dryY = cy - std::cos(rotaryStartAngle) * (arcR + size * 0.06f) + size * 0.072f;
        const float wetX = cx + std::sin(rotaryEndAngle) * (arcR + size * 0.06f);
        const float wetY = cy - std::cos(rotaryEndAngle) * (arcR + size * 0.06f) + size * 0.072f;

        g.drawText("DRY", juce::Rectangle<float>(dryX - size * 0.12f, dryY - size * 0.04f, size * 0.24f, size * 0.08f).toNearestInt(),
                   juce::Justification::centred, false);
        g.drawText("WET", juce::Rectangle<float>(wetX - size * 0.12f, wetY - size * 0.04f, size * 0.24f, size * 0.08f).toNearestInt(),
                   juce::Justification::centred, false);

        drawMachinedKnobBody(g, cx, cy, knobR, valueAngle, false);
    }
}

int TapuchipsLookAndFeel::getSliderThumbRadius(juce::Slider& slider)
{
    return std::max(6, juce::roundToInt(static_cast<float>(slider.getHeight()) * 0.19f));
}

void TapuchipsLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                            int x, int y, int width, int height,
                                            float /*sliderPos*/,
                                            float /*minSliderPos*/,
                                            float /*maxSliderPos*/,
                                            juce::Slider::SliderStyle /*style*/,
                                            juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height));
    const float h = bounds.getHeight();
    const float w = bounds.getWidth();
    if (w <= 4.0f || h <= 4.0f)
        return;

    // Note: minSliderPos/maxSliderPos are 0 for single-thumb LinearHorizontal sliders in JUCE.
    // Derive exact track endpoints from component bounds + thumb radius and compute thumb position
    // from valueToProportionOfLength so skew, DAW automation, drag, wheel, and reset stay pixel-locked.
    const float padX   = static_cast<float>(getSliderThumbRadius(slider));
    const float trackL = bounds.getX() + padX;
    const float trackR = bounds.getRight() - padX;
    const float trackW = std::max(1.0f, trackR - trackL);
    const float trackY = bounds.getY() + h * 0.67f;
    const float trackH = std::max(4.0f, h * 0.14f);

    const float norm = std::clamp(
        static_cast<float>(slider.valueToProportionOfLength(slider.getValue())),
        0.0f, 1.0f);
    const float thumbX = trackL + norm * trackW;

    // Top row: Parameter label (left) and formatted live value (right)
    const auto headerRect = juce::Rectangle<float>(bounds.getX() + 2.0f, bounds.getY(), w - 4.0f, h * 0.42f);
    g.setFont(makeSansFont(std::max(9.0f, h * 0.29f), true));
    g.setColour(kSilverText);
    g.drawText(slider.getName(), headerRect.toNearestInt(), juce::Justification::centredLeft, false);

    juce::String valText;
    if (slider.getName() == "PAN RATE")
        valText = juce::String(slider.getValue(), 2) + " Hz";
    else
        valText = juce::String(juce::roundToInt(slider.getValue())) + "%";

    g.setFont(makeSansFont(std::max(9.0f, h * 0.28f), true));
    g.setColour(juce::Colour(0xffff7c74));
    g.drawText(valText, headerRect.toNearestInt(), juce::Justification::centredRight, false);

    // Subtle calibrated tick marks underneath the recessed track
    for (int i = 0; i <= 10; ++i)
    {
        const float tx = trackL + (static_cast<float>(i) / 10.0f) * trackW;
        const bool major = (i % 5) == 0;
        g.setColour(kCrimsonBright.withAlpha(major ? 0.55f : 0.26f));
        g.drawLine(tx, trackY + trackH * 0.72f, tx, trackY + trackH * 0.72f + (major ? h * 0.12f : h * 0.07f),
                   major ? 1.1f : 0.8f);
    }

    // Recessed machined track slot
    const juce::Rectangle<float> trackRect(trackL, trackY - trackH * 0.5f, trackW, trackH);
    g.setColour(juce::Colour(0xff060709));
    g.fillRoundedRectangle(trackRect, trackH * 0.5f);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawRoundedRectangle(trackRect, trackH * 0.5f, 0.8f);

    // Active glowing crimson fill bar
    const float fillW = std::max(0.0f, thumbX - trackL);
    if (fillW > 1.0f)
    {
        const juce::Rectangle<float> fillRect(trackL, trackY - trackH * 0.38f, fillW, trackH * 0.76f);
        g.setColour(kCrimsonCore.withAlpha(0.32f));
        g.fillRoundedRectangle(fillRect.expanded(0.0f, trackH * 0.45f), trackH * 0.7f);
        juce::ColourGradient fillGrad(juce::Colour(0xffb51919), trackL, trackY,
                                      juce::Colour(0xffff6359), thumbX, trackY, false);
        g.setGradientFill(fillGrad);
        g.fillRoundedRectangle(fillRect, trackH * 0.38f);
    }

    // Machined dark-chrome fader thumb cap with glowing crimson centerline
    const float thumbW = std::max(10.0f, h * 0.34f);
    const float thumbH = std::max(12.0f, h * 0.42f);
    const juce::Rectangle<float> thumbRect(thumbX - thumbW * 0.5f, trackY - thumbH * 0.5f, thumbW, thumbH);

    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.fillRoundedRectangle(thumbRect.translated(0.0f, 1.5f), 2.5f);

    juce::ColourGradient capGrad(juce::Colour(0xff5a5e67), thumbRect.getX(), thumbRect.getY(),
                                 juce::Colour(0xff14161a), thumbRect.getX(), thumbRect.getBottom(), false);
    capGrad.addColour(0.48, juce::Colour(0xff2c2f36));
    g.setGradientFill(capGrad);
    g.fillRoundedRectangle(thumbRect, 2.5f);
    g.setColour(juce::Colours::white.withAlpha(0.24f));
    g.drawRoundedRectangle(thumbRect, 2.5f, 0.85f);

    // Glowing crimson centerline on fader cap
    drawGlowingRedLine(g, thumbX, thumbRect.getY() + 2.5f, thumbX, thumbRect.getBottom() - 2.5f, 1.6f);
}
