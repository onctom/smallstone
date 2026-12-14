#include "gui/PedalPanel.h"
#include "gui/PedalLook.h"

namespace onctom
{
namespace
{
    constexpr float artScale = 2.0f;

    juce::Rectangle<float> bandBounds()
    {
        return { onctom::look::faceX, onctom::look::bandTop,
                 onctom::look::faceW, onctom::look::bandBottom - onctom::look::bandTop };
    }

    juce::Font regularFont (float height, float kerning = 0.0f)
    {
        return juce::Font (juce::FontOptions (onctom::look::regularTypeface())
                               .withHeight (height))
                   .withExtraKerningFactor (kerning);
    }

    void drawRadialDirt (juce::Graphics& g,
                         juce::Point<float> centre,
                         float radius,
                         juce::Colour colour)
    {
        juce::ColourGradient gradient (colour,
                                       centre.x, centre.y,
                                       colour.withAlpha (0.0f),
                                       centre.x + radius, centre.y,
                                       true);
        g.setGradientFill (gradient);
        g.fillEllipse (centre.x - radius, centre.y - radius,
                       radius * 2.0f, radius * 2.0f);
    }
}

PedalPanel::PedalPanel (SmallStoneAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    setOpaque (false);

    addAndMakeVisible (rateKnob);
    addAndMakeVisible (colourSwitch);
    addAndMakeVisible (footSwitch);

    juce::NormalisableRange<double> rateRange (SmallStonePhaser::minRateHz,
                                               SmallStonePhaser::maxRateHz);
    rateRange.setSkewForCentre (0.75);
    rateKnob.setNormalisableRange (rateRange);
    rateKnob.setValue (processor.apvts.getRawParameterValue (ParamIDs::rate)->load(),
                       juce::dontSendNotification);

    rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, ParamIDs::rate, rateKnob);
    colourAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, ParamIDs::colour, colourSwitch);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, ParamIDs::bypass, footSwitch);

    addAndMakeVisible (wearOverlay);

    setSize ((int) onctom::look::designWidth, (int) onctom::look::designHeight);
}

PedalPanel::~PedalPanel() = default;

void PedalPanel::resized()
{
    rateKnob.setBounds (310, 70, 240, 240);
    colourSwitch.setBounds (216, 118, 72, 156);
    footSwitch.setBounds (290, 572, 140, 160);
    wearOverlay.setBounds (getLocalBounds());

    if (! background.isValid())
        buildArtwork();
}

void PedalPanel::paint (juce::Graphics& g)
{
    if (! background.isValid())
        return;

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat(),
                 juce::RectanglePlacement::stretchToFit);
}

void PedalPanel::buildArtwork()
{
    background = juce::Image (juce::Image::ARGB,
                              (int) std::round (onctom::look::designWidth * artScale),
                              (int) std::round (onctom::look::designHeight * artScale),
                              true);

    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (artScale));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    juce::Random rng (0x51a1101);
    drawStaticArtwork (g, rng);

    juce::Random overlayRng (0x0badc0de);
    wearOverlay.setOverlay (buildWearOverlay (overlayRng));
}

void PedalPanel::drawStaticArtwork (juce::Graphics& g, juce::Random& rng)
{
    using namespace onctom::look;

    drawPedalBody (g);

    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (makePedalFacePath());

    // ------------------------------------------------------------------
    // Aged paint base
    // ------------------------------------------------------------------
    {
        juce::ColourGradient base (panelLight(), faceX + 100.0f, faceY + 30.0f,
                                   panelDark(), faceX + faceW - 25.0f, faceY + faceH - 20.0f,
                                   false);
        base.addColour (0.48, panelMid());
        base.addColour (0.78, juce::Colour (0xffcbc4b0));
        g.setGradientFill (base);
        g.fillRect (juce::Rectangle<float> (faceX, faceY, faceW, faceH));
    }

    // Fine vertical brushing, like rolled aluminium.
    for (int i = 0; i < 120; ++i)
    {
        const auto x = faceX + rng.nextFloat() * faceW;
        const auto y = faceY + rng.nextFloat() * faceH;
        const auto len = 20.0f + rng.nextFloat() * 240.0f;
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                         .withAlpha (0.010f + rng.nextFloat() * 0.016f));
        g.drawLine (x, y, x + rng.nextFloat() * 1.5f - 0.75f, y + len, 0.6f);
    }

    // Mottled ageing.
    for (int i = 0; i < 50; ++i)
    {
        const juce::Point<float> p (faceX + rng.nextFloat() * faceW,
                                    faceY + rng.nextFloat() * faceH);
        const auto radius = 12.0f + rng.nextFloat() * 75.0f;
        drawRadialDirt (g, p, radius,
                        rng.nextBool() ? juce::Colour (0x0f4a3b24)
                                       : juce::Colour (0x0ce9e2cd));
    }

    // Grain.
    for (int i = 0; i < 1700; ++i)
    {
        const auto x = faceX + rng.nextFloat() * faceW;
        const auto y = faceY + rng.nextFloat() * faceH;
        g.setColour ((rng.nextBool() ? juce::Colours::black : juce::Colours::white)
                         .withAlpha (0.020f + rng.nextFloat() * 0.055f));
        g.fillRect (x, y, 0.4f + rng.nextFloat() * 1.3f, 0.4f + rng.nextFloat() * 1.3f);
    }

    // A couple of broad, faded handling marks.
    for (int i = 0; i < 7; ++i)
    {
        const juce::Point<float> start (faceX + rng.nextFloat() * faceW,
                                        faceY + rng.nextFloat() * faceH);
        const auto angle = rng.nextFloat() * juce::MathConstants<float>::pi;
        const auto length = 80.0f + rng.nextFloat() * 250.0f;

        g.setColour (juce::Colour (0x0ae8e0c8));
        g.drawLine (start.x, start.y,
                    start.x + std::cos (angle) * length,
                    start.y + std::sin (angle) * length,
                    8.0f + rng.nextFloat() * 14.0f);
    }

    drawScreenPrint (g, rng);

    // ------------------------------------------------------------------
    // Mounting screws
    // ------------------------------------------------------------------
    drawScrew (g, 92.0f, 88.0f, 0.5f);
    drawScrew (g, 628.0f, 88.0f, -0.35f);
    drawScrew (g, 92.0f, 330.0f, 0.9f);
    drawScrew (g, 92.0f, 712.0f, -0.2f);
    drawScrew (g, 628.0f, 712.0f, 1.3f);

    // Slight edge darkening so the panel sits inside the 3D shell.
    {
        juce::ColourGradient topShade (juce::Colours::black.withAlpha (0.20f),
                                       faceX, faceY,
                                       juce::Colours::transparentBlack,
                                       faceX, faceY + 25.0f,
                                       false);
        g.setGradientFill (topShade);
        g.fillRect (faceX, faceY, faceW, 25.0f);

        juce::ColourGradient leftShade (juce::Colours::black.withAlpha (0.20f),
                                        faceX, faceY,
                                        juce::Colours::transparentBlack,
                                        faceX + 22.0f, faceY,
                                        false);
        g.setGradientFill (leftShade);
        g.fillRect (faceX, faceY, 22.0f, faceH);

        juce::ColourGradient rightShade (juce::Colours::transparentBlack,
                                         faceX + faceW - 22.0f, faceY,
                                         juce::Colours::black.withAlpha (0.26f),
                                         faceX + faceW, faceY,
                                         false);
        g.setGradientFill (rightShade);
        g.fillRect (faceX + faceW - 22.0f, faceY, 22.0f, faceH);
    }
}

void PedalPanel::drawPedalBody (juce::Graphics& g)
{
    using namespace onctom::look;

    const auto face = makePedalFacePath();

    // Wide ambient shadow plus a tighter contact shadow.
    {
        auto wideShadow = face;
        wideShadow.applyTransform (juce::AffineTransform::translation (18.0f, 26.0f));
        juce::DropShadow (juce::Colour (0x76000000), 46, { 0, 8 }).drawForPath (g, wideShadow);

        auto tightShadow = face;
        tightShadow.applyTransform (juce::AffineTransform::translation (10.0f, 12.0f));
        juce::DropShadow (juce::Colour (0x9e000000), 14, { 0, 3 }).drawForPath (g, tightShadow);
    }

    // Extruded body, visible on the right and bottom.
    {
        auto body = face;
        body.applyTransform (juce::AffineTransform::translation (18.0f, 12.0f));

        juce::ColourGradient side (juce::Colour (0xff7c7564),
                                   faceX + faceW * 0.5f, faceY + 20.0f,
                                   juce::Colour (0xff2c2922),
                                   faceX + faceW + 18.0f, faceY + faceH + 12.0f,
                                   false);
        g.setGradientFill (side);
        g.fillPath (body);
    }

    // Front panel.
    {
        juce::ColourGradient panel (juce::Colour (0xffe9e2d0),
                                    faceX + 60.0f, faceY + 30.0f,
                                    juce::Colour (0xffbdb5a0),
                                    faceX + faceW - 30.0f, faceY + faceH,
                                    false);
        panel.addColour (0.55, juce::Colour (0xffd5cfbc));
        g.setGradientFill (panel);
        g.fillPath (face);
    }

    // Bevels.
    {
        g.setColour (juce::Colours::black.withAlpha (0.72f));
        g.strokePath (face, juce::PathStrokeType (1.6f));

        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.strokePath (face, juce::PathStrokeType (3.2f,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }

    // Top edge highlight and bottom/right inner bevel.
    {
        juce::Path topHighlight;
        topHighlight.startNewSubPath (faceX + 24.0f, faceY + 2.2f);
        topHighlight.lineTo (faceX + faceW - 24.0f, faceY + 2.2f);
        g.setColour (juce::Colours::white.withAlpha (0.40f));
        g.strokePath (topHighlight, juce::PathStrokeType (1.4f));

        juce::Path bottomBevel;
        bottomBevel.startNewSubPath (faceX + 2.0f, faceY + faceH - 2.0f);
        bottomBevel.lineTo (faceX + faceW - 2.0f, faceY + faceH - 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (bottomBevel, juce::PathStrokeType (2.0f));
    }
}

void PedalPanel::drawScreenPrint (juce::Graphics& g, juce::Random& rng)
{
    using namespace onctom::look;

    // Thin frame around the upper control area, like the original's printed
    // border. The black footswitch band covers its bottom edge.
    {
        juce::Path frame;
        frame.addRoundedRectangle (faceX + 14.0f, faceY + 14.0f,
                                   faceW - 28.0f, bandTop - faceY - 27.0f,
                                   11.0f, 11.0f, true, true, false, false);
        g.setColour (fadedInk().withAlpha (0.55f));
        g.strokePath (frame, juce::PathStrokeType (1.05f));
    }

    // Top labels.
    g.setColour (fadedInk().withAlpha (0.94f));
    drawSpacedText (g, "AMP",   { faceX + 37.0f, 50.0f, 150.0f, 28.0f },
                    juce::Justification::centred, 21.0f, 0.20f);
    drawSpacedText (g, "AC",    { 370.0f, 50.0f, 120.0f, 28.0f },
                    juce::Justification::centred, 21.0f, 0.20f);
    drawSpacedText (g, "INST.", { faceX + faceW - 190.0f, 50.0f, 158.0f, 28.0f },
                    juce::Justification::centred, 21.0f, 0.20f);

    // Rate scale around the knob.
    {
        constexpr float knobX = 430.0f;
        constexpr float knobY = 190.0f;
        constexpr float startAngle = -2.42f;
        constexpr float endAngle = 2.42f;

        juce::Path scale;
        scale.addCentredArc (knobX, knobY, 108.0f, 108.0f, 0.0f,
                             startAngle, endAngle, true);
        g.setColour (fadedInk().withAlpha (0.50f));
        g.strokePath (scale, juce::PathStrokeType (1.0f));

        constexpr int numTicks = 21;

        for (int i = 0; i < numTicks; ++i)
        {
            const auto angle = juce::jmap ((float) i, 0.0f, (float) (numTicks - 1),
                                          startAngle, endAngle);
            const auto major = (i % 5 == 0);
            const auto inner = major ? 100.0f : 104.0f;
            const auto outer = major ? 116.0f : 113.0f;

            g.setColour (fadedInk().withAlpha (major ? 0.62f : 0.42f));
            g.drawLine (knobX + std::sin (angle) * inner,
                        knobY - std::cos (angle) * inner,
                        knobX + std::sin (angle) * outer,
                        knobY - std::cos (angle) * outer,
                        major ? 1.4f : 1.0f);
        }
    }

    // Vertical COLOR legend beside the switch.
    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi,
                                                        205.0f, 196.0f));
        g.setFont (quicksand (19.0f, false, 0.17f));
        g.setColour (fadedInk().withAlpha (0.94f));
        g.drawText ("COLOR", juce::Rectangle<float> (145.0f, 182.0f, 120.0f, 28.0f),
                    juce::Justification::centred, false);
    }

    // RATE legend.
    g.setColour (fadedInk().withAlpha (0.94f));
    drawSpacedText (g, "RATE", { 552.0f, 174.0f, 88.0f, 28.0f },
                    juce::Justification::centred, 19.0f, 0.17f);

    // The iconic wordmark.
    drawWordmark (g, "small", 395.0f, 414.0f, 150.0f);
    drawWordmark (g, "stone", 499.0f, 438.0f, 154.0f);

    // ------------------------------------------------------------------
    // Black footswitch band
    // ------------------------------------------------------------------
    {
        const auto band = bandBounds();

        juce::ColourGradient black (bandBlackLight(), band.getX(), band.getY(),
                                    bandBlack(), band.getX(), band.getBottom(),
                                    false);
        black.addColour (0.30, juce::Colour (0xff171613));
        black.addColour (0.78, juce::Colour (0xff0b0a09));
        g.setGradientFill (black);
        g.fillRect (band);

        // Printed highlights / wear shadows around the band edge.
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.fillRect (band.getX(), band.getY(), band.getWidth(), 1.1f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRect (band.getX(), band.getBottom() - 1.8f, band.getWidth(), 1.8f);

        for (int i = 0; i < 90; ++i)
        {
            const auto x = band.getX() + rng.nextFloat() * band.getWidth();
            const auto y = band.getY() + rng.nextFloat() * band.getHeight();
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (0.012f + rng.nextFloat() * 0.026f));
            g.drawLine (x, y, x + 20.0f + rng.nextFloat() * 100.0f, y, 0.6f);
        }

        g.setColour (juce::Colour (0xffe8e0ce));
        g.setFont (quicksand (31.0f, false, 0.055f));
        g.drawText ("PHASE", juce::Rectangle<float> (band.getX() + 37.0f, 640.0f,
                                                     185.0f, 38.0f),
                    juce::Justification::centredRight, false);
        g.drawText ("SHIFTER", juce::Rectangle<float> (band.getX() + 378.0f, 640.0f,
                                                       185.0f, 38.0f),
                    juce::Justification::centredLeft, false);
    }

    // ------------------------------------------------------------------
    // Small oncTom badge
    // ------------------------------------------------------------------
    {
        const auto& logo = logoImage();

        if (logo.isValid())
        {
            g.setOpacity (0.92f);
            g.drawImage (logo, juce::Rectangle<float> (325.0f, 736.0f, 70.0f, 72.0f),
                         juce::RectanglePlacement::centred, false);
            g.setOpacity (1.0f);
        }

        g.setColour (fadedInk().withAlpha (0.82f));
        g.setFont (regularFont (10.5f, 0.18f));
        g.drawText ("MADE IN N.Y.C. U.S.A.",
                    juce::Rectangle<float> (faceX + 150.0f, 810.0f, faceW - 300.0f, 16.0f),
                    juce::Justification::centred, false);
    }
}

void PedalPanel::drawWordmark (juce::Graphics& g,
                               const juce::String& text,
                               float centreY,
                               float targetWidth,
                               float fontHeight)
{
    using namespace onctom::look;

    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (quicksand (fontHeight, true), text, 0.0f, 0.0f);

    juce::Path path;
    glyphs.createPath (path);

    // A slight forward lean and a wider footprint get close to the hand-drawn
    // soft italic of the original screen print.
    path.applyTransform (juce::AffineTransform::shear (-0.075f, 0.0f));

    auto bounds = path.getBounds();

    path.applyTransform (juce::AffineTransform::translation (-bounds.getCentreX(),
                                                             -bounds.getCentreY()));
    path.applyTransform (juce::AffineTransform::scale (targetWidth / bounds.getWidth(), 1.0f));
    path.applyTransform (juce::AffineTransform::translation (360.0f, centreY));

    {
        auto shadow = path;
        shadow.applyTransform (juce::AffineTransform::translation (1.6f, 2.4f));
        g.setColour (juce::Colours::black.withAlpha (0.17f));
        g.fillPath (shadow);

        juce::ColourGradient fill (orange(), 0.0f, centreY - 80.0f,
                                   orangeDeep(), 0.0f, centreY + 80.0f,
                                   false);
        fill.addColour (0.55, juce::Colour (0xffff7b2f));
        g.setGradientFill (fill);

        // Filling and stroking slightly fattens the glyphs, closer to the
        // chunky vintage logotype.
        g.strokePath (path, juce::PathStrokeType (4.4f,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
        g.fillPath (path);

        g.setColour (orangeDeep().withAlpha (0.32f));
        g.strokePath (path, juce::PathStrokeType (0.9f));
    }
}

void PedalPanel::drawScrew (juce::Graphics& g, float centreX, float centreY, float angle)
{
    using namespace onctom::look;

    const auto radius = 7.4f;

    // Shadow.
    g.setColour (juce::Colour (0x77000000));
    g.fillEllipse (centreX - radius + 1.0f, centreY - radius + 2.0f,
                   radius * 2.0f, radius * 2.0f);

    // Chrome head.
    {
        juce::ColourGradient chrome (juce::Colour (0xfff6f4ec),
                                     centreX - radius * 0.45f,
                                     centreY - radius * 0.55f,
                                     juce::Colour (0xff625f57),
                                     centreX + radius * 0.55f,
                                     centreY + radius * 0.65f,
                                     true);
        chrome.addColour (0.45, juce::Colour (0xffc6c3b8));
        chrome.addColour (0.82, juce::Colour (0xff8a877d));
        g.setGradientFill (chrome);
        g.fillEllipse (centreX - radius, centreY - radius,
                       radius * 2.0f, radius * 2.0f);
    }

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (centreX - radius, centreY - radius,
                   radius * 2.0f, radius * 2.0f, 1.0f);

    // Slot.
    {
        const auto dx = std::cos (angle) * radius * 0.72f;
        const auto dy = std::sin (angle) * radius * 0.72f;

        g.setColour (juce::Colour (0xaa000000));
        g.drawLine (centreX - dx, centreY - dy, centreX + dx, centreY + dy, 1.8f);

        g.setColour (juce::Colours::white.withAlpha (0.30f));
        g.drawLine (centreX - dx + 0.6f, centreY - dy + 0.8f,
                    centreX + dx + 0.6f, centreY + dy + 0.8f, 0.7f);
    }

    // A little rust and grime in the recess.
    g.setColour (juce::Colour (0x336b3c18));
    g.drawEllipse (centreX - radius + 0.8f, centreY - radius + 0.8f,
                   (radius - 0.8f) * 2.0f, (radius - 0.8f) * 2.0f, 1.2f);
}

juce::Image PedalPanel::buildWearOverlay (juce::Random& rng)
{
    using namespace onctom::look;

    auto image = juce::Image (juce::Image::ARGB,
                              (int) std::round (designWidth * artScale),
                              (int) std::round (designHeight * artScale),
                              true);

    juce::Graphics g (image);
    g.addTransform (juce::AffineTransform::scale (artScale));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (makePedalFacePath());

    const juce::Rectangle<float> face (faceX, faceY, faceW, faceH);

    // ------------------------------------------------------------------
    // Scratches
    // ------------------------------------------------------------------
    for (int i = 0; i < 330; ++i)
    {
        auto x = faceX + rng.nextFloat() * faceW;
        auto y = faceY + rng.nextFloat() * faceH;

        const auto edgeBiased = rng.nextFloat() < 0.35f;

        if (edgeBiased)
        {
            if (rng.nextBool())
                x = rng.nextBool() ? faceX + rng.nextFloat() * 42.0f
                                   : faceX + faceW - rng.nextFloat() * 42.0f;
            else
                y = rng.nextBool() ? faceY + rng.nextFloat() * 45.0f
                                   : faceY + faceH - rng.nextFloat() * 55.0f;
        }

        const auto angle = rng.nextFloat() * juce::MathConstants<float>::pi;
        const auto length = 5.0f + rng.nextFloat() * (edgeBiased ? 95.0f : 60.0f);
        const auto bend = (rng.nextFloat() - 0.5f) * 8.0f;

        juce::Path scratch;
        scratch.startNewSubPath (x, y);
        scratch.quadraticTo (x + std::cos (angle) * length * 0.5f - std::sin (angle) * bend,
                             y + std::sin (angle) * length * 0.5f + std::cos (angle) * bend,
                             x + std::cos (angle) * length,
                             y + std::sin (angle) * length);

        const auto light = rng.nextFloat() < 0.58f;
        const auto colour = light ? juce::Colour (0xfff7f0db)
                                  : juce::Colour (0xff342e24);

        g.setColour (colour.withAlpha ((light ? 0.05f : 0.035f)
                                       + rng.nextFloat() * (light ? 0.16f : 0.10f)));
        g.strokePath (scratch, juce::PathStrokeType (0.35f + rng.nextFloat() * 1.55f,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
    }

    // ------------------------------------------------------------------
    // Chipped paint (mostly along edges and around hardware)
    // ------------------------------------------------------------------
    const std::array<juce::Point<float>, 5> hardwareSpots
    {
        juce::Point<float> (92.0f, 88.0f),
        juce::Point<float> (628.0f, 88.0f),
        juce::Point<float> (92.0f, 330.0f),
        juce::Point<float> (92.0f, 712.0f),
        juce::Point<float> (628.0f, 712.0f)
    };

    for (int i = 0; i < 62; ++i)
    {
        juce::Point<float> p;

        if (i < 30)
        {
            // Borders of the face.
            if (rng.nextBool())
                p = { rng.nextBool() ? faceX + rng.nextFloat() * 18.0f
                                     : face.getRight() - rng.nextFloat() * 18.0f,
                      faceY + rng.nextFloat() * faceH };
            else
                p = { faceX + rng.nextFloat() * faceW,
                      rng.nextBool() ? faceY + rng.nextFloat() * 16.0f
                                     : face.getBottom() - rng.nextFloat() * 20.0f };
        }
        else
        {
            const auto& spot = hardwareSpots[(size_t) (rng.nextInt ((int) hardwareSpots.size()))];
            p = { spot.x + (rng.nextFloat() - 0.5f) * 34.0f,
                  spot.y + (rng.nextFloat() - 0.5f) * 34.0f };
        }

        const auto radius = 1.2f + rng.nextFloat() * 5.0f;

        juce::Path chip;
        chip.startNewSubPath (p.x + radius, p.y);

        const auto points = 5 + rng.nextInt (4);

        for (int j = 1; j <= points; ++j)
        {
            const auto a = juce::MathConstants<float>::twoPi * (float) j / (float) points;
            const auto rr = radius * (0.55f + rng.nextFloat() * 0.65f);
            chip.lineTo (p.x + std::cos (a) * rr, p.y + std::sin (a) * rr);
        }

        chip.closeSubPath();

        g.setColour (juce::Colour (0xffbfb7a3).withAlpha (0.42f + rng.nextFloat() * 0.30f));
        g.fillPath (chip);

        g.setColour (juce::Colour (0xff4b4335).withAlpha (0.22f));
        g.strokePath (chip, juce::PathStrokeType (0.6f));
    }

    // ------------------------------------------------------------------
    // Rust freckles and dirt
    // ------------------------------------------------------------------
    for (int i = 0; i < 160; ++i)
    {
        const auto nearHardware = i < 90;
        juce::Point<float> p;

        if (nearHardware)
        {
            const auto& spot = hardwareSpots[(size_t) (rng.nextInt ((int) hardwareSpots.size()))];
            p = { spot.x + (rng.nextFloat() - 0.5f) * 44.0f,
                  spot.y + (rng.nextFloat() - 0.5f) * 44.0f };
        }
        else
        {
            p = { faceX + rng.nextFloat() * faceW, faceY + rng.nextFloat() * faceH };
        }

        g.setColour (juce::Colour (0xff74451f).withAlpha (0.05f + rng.nextFloat() * 0.20f));
        g.fillEllipse (p.x, p.y, 0.7f + rng.nextFloat() * 2.2f, 0.7f + rng.nextFloat() * 2.2f);
    }

    for (int i = 0; i < 1100; ++i)
    {
        const auto x = faceX + rng.nextFloat() * faceW;
        const auto y = faceY + rng.nextFloat() * faceH;
        g.setColour ((rng.nextBool() ? juce::Colour (0xff4c402e) : juce::Colour (0xfff8f2e2))
                         .withAlpha (0.015f + rng.nextFloat() * 0.050f));
        g.fillRect (x, y, 0.4f + rng.nextFloat() * 1.1f, 0.4f + rng.nextFloat() * 1.1f);
    }

    // Grime collecting at the edges and around the black band.
    {
        juce::ColourGradient left (juce::Colour (0x2a4a3c28), faceX, faceY,
                                   juce::Colours::transparentBlack, faceX + 45.0f, faceY,
                                   false);
        g.setGradientFill (left);
        g.fillRect (faceX, faceY, 45.0f, faceH);

        juce::ColourGradient right (juce::Colours::transparentBlack, face.getRight() - 50.0f, faceY,
                                    juce::Colour (0x2a3d3222), face.getRight(), faceY,
                                    false);
        g.setGradientFill (right);
        g.fillRect (face.getRight() - 50.0f, faceY, 50.0f, faceH);

        juce::ColourGradient bottom (juce::Colours::transparentBlack, faceX, bandTop - 40.0f,
                                     juce::Colour (0x2d2e2518), faceX, face.getBottom(),
                                     false);
        g.setGradientFill (bottom);
        g.fillRect (faceX, bandTop - 40.0f, faceW, face.getBottom() - (bandTop - 40.0f));

        // A few blurred finger smudges.
        for (int i = 0; i < 5; ++i)
        {
            drawRadialDirt (g,
                            { faceX + 80.0f + rng.nextFloat() * (faceW - 160.0f),
                              faceY + 60.0f + rng.nextFloat() * (faceH - 120.0f) },
                            30.0f + rng.nextFloat() * 70.0f,
                            juce::Colour (0x0e4a402b));
        }
    }

    // ------------------------------------------------------------------
    // Lighting: soft highlight and vignette
    // ------------------------------------------------------------------
    {
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.10f),
                                    faceX + 90.0f, faceY + 30.0f,
                                    juce::Colours::transparentBlack,
                                    faceX + 390.0f, faceY + 480.0f,
                                    true);
        g.setGradientFill (sheen);
        g.fillRect (face);

        juce::ColourGradient vignette (juce::Colours::transparentBlack,
                                       face.getCentreX(), face.getCentreY() + 80.0f,
                                       juce::Colours::black.withAlpha (0.20f),
                                       face.getCentreX(), face.getBottom(),
                                       true);
        g.setGradientFill (vignette);
        g.fillRect (face);
    }

    return image;
}

} // namespace onctom
