#include "gui/ColourSwitch.h"
#include "gui/PedalLook.h"

namespace onctom
{
ColourSwitch::ColourSwitch()
    : juce::Button ("Colour")
{
    setClickingTogglesState (true);
    setTriggeredOnMouseDown (false);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setName ("Color");
    setTitle ("Color switch");
    setTooltip ("Color: adds a resonant feedback path to the phaser.");
}

juce::String ColourSwitch::getTooltip()
{
    return getToggleState() ? "Color: on (feedback engaged)"
                            : "Color: off (classic sweep)";
}

void ColourSwitch::buttonStateChanged()
{
    if (getPeer() == nullptr)
    {
        // Before the editor is on screen (host restore, offline preview), jump
        // straight to the correct position instead of animating.
        position = getToggleState() ? 1.0f : 0.0f;
        stopTimer();
        repaint();
        return;
    }

    startTimerHz (60);
}

void ColourSwitch::timerCallback()
{
    const auto target = getToggleState() ? 1.0f : 0.0f;
    position += (target - position) * 0.28f;

    if (std::abs (target - position) < 0.002f)
    {
        position = target;
        stopTimer();
    }

    repaint();
}

void ColourSwitch::paintButton (juce::Graphics& g,
                               bool shouldDrawButtonAsHighlighted,
                               bool)
{
    using namespace onctom::look;

    auto bounds = getLocalBounds().toFloat();

    // The switch sits on a little anodised mounting plate.
    auto plate = bounds.reduced (3.0f, 2.0f);

    {
        juce::Path shadow;
        shadow.addRoundedRectangle (plate.translated (2.0f, 5.0f), 7.0f);
        juce::DropShadow (juce::Colour (0x77000000), 10, { 0, 0 }).drawForPath (g, shadow);
    }

    {
        juce::ColourGradient metal (juce::Colour (0xffe1dbca), plate.getX(), plate.getY(),
                                    juce::Colour (0xff8b8575), plate.getRight(), plate.getBottom(),
                                    false);
        metal.addColour (0.45, juce::Colour (0xffc4bdab));
        g.setGradientFill (metal);
        g.fillRoundedRectangle (plate, 7.0f);
    }

    // Bevels.
    g.setColour (juce::Colours::white.withAlpha (0.42f));
    g.drawRoundedRectangle (plate.reduced (1.1f), 6.0f, 1.0f);

    g.setColour (juce::Colours::black.withAlpha (0.60f));
    g.drawRoundedRectangle (plate, 7.0f, 1.2f);

    // Mounting screws.
    for (auto y : { plate.getY() + 12.0f, plate.getBottom() - 12.0f })
    {
        const auto x = plate.getCentreX();

        g.setColour (juce::Colour (0x66000000));
        g.fillEllipse (x - 3.5f, y - 2.0f, 7.0f, 7.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff1eee5), x - 3.0f, y - 3.0f,
                                                 juce::Colour (0xff6d6960), x + 3.0f, y + 3.0f,
                                                 true));
        g.fillEllipse (x - 3.0f, y - 3.0f, 6.0f, 6.0f);

        g.setColour (juce::Colour (0xff34322d));
        g.drawLine (x - 2.0f, y + 0.4f, x + 2.0f, y - 0.4f, 0.9f);
    }

    // The gate of the switch.
    auto slot = juce::Rectangle<float> (plate.getCentreX() - 15.0f,
                                        plate.getY() + 22.0f,
                                        30.0f,
                                        plate.getHeight() - 44.0f);

    {
        juce::ColourGradient slotGradient (juce::Colour (0xff050505),
                                           slot.getX(), slot.getY(),
                                           juce::Colour (0xff2c2b28),
                                           slot.getRight(), slot.getBottom(),
                                           false);
        g.setGradientFill (slotGradient);
        g.fillRoundedRectangle (slot, 12.0f);

        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawRoundedRectangle (slot, 12.0f, 1.2f);

        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawLine (slot.getX() + 2.0f, slot.getY() + 11.0f,
                    slot.getX() + 2.0f, slot.getBottom() - 11.0f, 1.0f);
    }

    // The bat.
    const auto batHeight = 34.0f;
    const auto travel = slot.getHeight() - batHeight - 10.0f;
    const auto batY = slot.getBottom() - 5.0f - batHeight - travel * position;
    auto bat = juce::Rectangle<float> (plate.getCentreX() - 18.0f, batY, 36.0f, batHeight);

    {
        juce::Path batShadow;
        batShadow.addRoundedRectangle (bat.translated (1.0f, 3.0f), 9.0f);
        g.setColour (juce::Colour (0x99000000));
        g.fillPath (batShadow);
    }

    {
        juce::ColourGradient batGradient (juce::Colour (0xff4d4b45), bat.getX(), bat.getY(),
                                          juce::Colour (0xff090908), bat.getRight(), bat.getBottom(),
                                          false);
        batGradient.addColour (0.35, juce::Colour (0xff2c2b28));
        g.setGradientFill (batGradient);
        g.fillRoundedRectangle (bat, 9.0f);
    }

    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawRoundedRectangle (bat.reduced (1.0f), 8.0f, 1.0f);

    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawRoundedRectangle (bat, 9.0f, 1.0f);

    // Grip grooves on the bat.
    for (int i = -1; i <= 1; ++i)
    {
        const auto y = bat.getCentreY() + (float) i * 6.0f;
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawLine (bat.getX() + 7.0f, y, bat.getRight() - 7.0f, y, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawLine (bat.getX() + 7.0f, y + 1.1f, bat.getRight() - 7.0f, y + 1.1f, 0.8f);
    }

    if (shouldDrawButtonAsHighlighted || hasKeyboardFocus (false))
    {
        g.setColour (orange().withAlpha (0.55f));
        g.drawRoundedRectangle (plate.expanded (1.5f), 8.0f, 1.5f);
    }
}

} // namespace onctom
