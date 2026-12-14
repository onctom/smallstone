#include "gui/FootSwitch.h"
#include "gui/PedalLook.h"

namespace onctom
{
FootSwitch::FootSwitch()
    : juce::Button ("Bypass")
{
    setClickingTogglesState (true);
    setTriggeredOnMouseDown (false);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setName ("Bypass");
    setTitle ("Bypass footswitch");
}

juce::String FootSwitch::getTooltip()
{
    return getToggleState() ? "Bypassed - click to engage the phaser"
                            : "Active - click to bypass";
}

void FootSwitch::mouseDown (const juce::MouseEvent& event)
{
    juce::Button::mouseDown (event);
    startTimerHz (60);
}

void FootSwitch::mouseUp (const juce::MouseEvent& event)
{
    juce::Button::mouseUp (event);
    startTimerHz (60);
}

void FootSwitch::buttonStateChanged()
{
    startTimerHz (60);
}

void FootSwitch::timerCallback()
{
    const auto target = isDown() ? 1.0f : 0.0f;
    pressAmount += (target - pressAmount) * 0.35f;

    if (std::abs (target - pressAmount) < 0.002f)
    {
        pressAmount = target;

        if (! isDown())
            stopTimer();
    }

    repaint();
}

void FootSwitch::paintButton (juce::Graphics& g,
                              bool shouldDrawButtonAsHighlighted,
                              bool)
{
    using namespace onctom::look;

    auto bounds = getLocalBounds().toFloat();
    const auto centreX = bounds.getCentreX();
    const auto active = ! getToggleState();

    // ------------------------------------------------------------------
    // Little amber jewel light
    // ------------------------------------------------------------------
    const auto ledCentre = juce::Point<float> (centreX, 13.0f);
    const auto ledRadius = 5.4f;

    if (active)
    {
        juce::ColourGradient glow (ledAmber().withAlpha (0.50f), ledCentre.x, ledCentre.y,
                                   ledAmber().withAlpha (0.0f), ledCentre.x, ledCentre.y + 28.0f,
                                   true);
        g.setGradientFill (glow);
        g.fillEllipse (ledCentre.x - 25.0f, ledCentre.y - 15.0f, 50.0f, 50.0f);
    }

    {
        g.setColour (juce::Colour (0x88000000));
        g.fillEllipse (ledCentre.x - ledRadius - 2.0f,
                       ledCentre.y - ledRadius - 1.0f,
                       (ledRadius + 2.0f) * 2.0f,
                       (ledRadius + 2.0f) * 2.0f);

        g.setGradientFill (juce::ColourGradient (chromeLight(),
                                                 ledCentre.x - ledRadius,
                                                 ledCentre.y - ledRadius,
                                                 chromeDark(),
                                                 ledCentre.x + ledRadius,
                                                 ledCentre.y + ledRadius,
                                                 true));
        g.fillEllipse (ledCentre.x - ledRadius - 1.5f,
                       ledCentre.y - ledRadius - 1.5f,
                       (ledRadius + 1.5f) * 2.0f,
                       (ledRadius + 1.5f) * 2.0f);
    }

    {
        const auto glass = active ? ledAmber() : juce::Colour (0xff3b1510);
        juce::ColourGradient jewel (glass.brighter (active ? 0.55f : 0.10f),
                                    ledCentre.x - ledRadius * 0.4f,
                                    ledCentre.y - ledRadius * 0.5f,
                                    glass.darker (0.35f),
                                    ledCentre.x + ledRadius,
                                    ledCentre.y + ledRadius,
                                    true);
        g.setGradientFill (jewel);
        g.fillEllipse (ledCentre.x - ledRadius, ledCentre.y - ledRadius,
                       ledRadius * 2.0f, ledRadius * 2.0f);
    }

    g.setColour (juce::Colours::white.withAlpha (active ? 0.72f : 0.20f));
    g.fillEllipse (ledCentre.x - 2.4f, ledCentre.y - 3.4f, 3.2f, 2.4f);

    // ------------------------------------------------------------------
    // Chrome bezel and dome
    // ------------------------------------------------------------------
    const auto bezelCentre = juce::Point<float> (centreX, 88.0f + pressAmount * 4.0f);
    const auto bezelRadius = 47.0f;
    const auto domeRadius = 35.0f;

    // Shadow under the whole switch.
    {
        juce::Path shadow;
        shadow.addEllipse (bezelCentre.x - bezelRadius - 2.0f,
                           bezelCentre.y - bezelRadius + 8.0f,
                           (bezelRadius + 2.0f) * 2.0f,
                           (bezelRadius + 2.0f) * 2.0f);
        juce::DropShadow (juce::Colour (0x99000000), 14, { 0, 4 }).drawForPath (g, shadow);
    }

    {
        juce::ColourGradient bezel (juce::Colour (0xfff4f2ea),
                                    bezelCentre.x - bezelRadius * 0.55f,
                                    bezelCentre.y - bezelRadius * 0.65f,
                                    juce::Colour (0xff5d5b54),
                                    bezelCentre.x + bezelRadius * 0.65f,
                                    bezelCentre.y + bezelRadius * 0.75f,
                                    true);
        bezel.addColour (0.35, juce::Colour (0xffc8c5bb));
        bezel.addColour (0.72, juce::Colour (0xff7a776e));
        g.setGradientFill (bezel);
        g.fillEllipse (bezelCentre.x - bezelRadius, bezelCentre.y - bezelRadius,
                       bezelRadius * 2.0f, bezelRadius * 2.0f);
    }

    // Brushed-metal rings.
    for (int i = 1; i <= 3; ++i)
    {
        const auto rr = bezelRadius - (float) i * 3.0f;
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        g.drawEllipse (bezelCentre.x - rr, bezelCentre.y - rr, rr * 2.0f, rr * 2.0f, 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawEllipse (bezelCentre.x - rr + 1.0f, bezelCentre.y - rr + 1.0f,
                       (rr - 1.0f) * 2.0f, (rr - 1.0f) * 2.0f, 0.7f);
    }

    // Dark groove around the dome.
    {
        g.setColour (juce::Colour (0xcc000000));
        g.fillEllipse (bezelCentre.x - domeRadius - 5.0f,
                       bezelCentre.y - domeRadius - 5.0f,
                       (domeRadius + 5.0f) * 2.0f,
                       (domeRadius + 5.0f) * 2.0f);
    }

    const auto domeCentre = bezelCentre.translated (0.0f, pressAmount * 3.0f);
    const auto domeBrightness = active ? 1.0f : 0.82f;

    {
        juce::ColourGradient dome (juce::Colour (0xfffbfaf5).withMultipliedBrightness (domeBrightness),
                                   domeCentre.x - domeRadius * 0.42f,
                                   domeCentre.y - domeRadius * 0.55f,
                                   juce::Colour (0xff77746b).withMultipliedBrightness (domeBrightness),
                                   domeCentre.x + domeRadius * 0.62f,
                                   domeCentre.y + domeRadius * 0.72f,
                                   true);
        dome.addColour (0.42, juce::Colour (0xffd8d5ca).withMultipliedBrightness (domeBrightness));
        dome.addColour (0.78, juce::Colour (0xff969288).withMultipliedBrightness (domeBrightness));
        g.setGradientFill (dome);
        g.fillEllipse (domeCentre.x - domeRadius, domeCentre.y - domeRadius,
                       domeRadius * 2.0f, domeRadius * 2.0f);
    }

    // Soft specular highlight.
    {
        juce::Path highlight;
        highlight.addCentredArc (domeCentre.x, domeCentre.y,
                                 domeRadius * 0.72f, domeRadius * 0.72f, 0.0f,
                                 -2.65f, -1.55f, true);
        g.setColour (juce::Colours::white.withAlpha (0.55f * domeBrightness));
        g.strokePath (highlight, juce::PathStrokeType (4.0f,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
    }

    g.setColour (juce::Colours::black.withAlpha (0.32f));
    g.drawEllipse (domeCentre.x - domeRadius, domeCentre.y - domeRadius,
                   domeRadius * 2.0f, domeRadius * 2.0f, 1.2f);

    if (shouldDrawButtonAsHighlighted || hasKeyboardFocus (false))
    {
        g.setColour (ledAmber().withAlpha (0.45f));
        g.drawEllipse (bezelCentre.x - bezelRadius - 3.0f,
                       bezelCentre.y - bezelRadius - 3.0f,
                       (bezelRadius + 3.0f) * 2.0f,
                       (bezelRadius + 3.0f) * 2.0f,
                       1.8f);
    }
}

} // namespace onctom
