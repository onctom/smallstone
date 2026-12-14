#include "gui/VintageKnob.h"
#include "gui/PedalLook.h"

namespace onctom
{
VintageKnob::VintageKnob()
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 0.72f,
                         juce::MathConstants<float>::pi * 2.28f,
                         true);
    setMouseDragSensitivity (280);
    setVelocityBasedMode (false);
    setDoubleClickReturnValue (true, 0.6);
    setScrollWheelEnabled (true);
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setName ("Rate");
    setTitle ("Rate");
}

float VintageKnob::knobAngle() noexcept
{
    const auto proportion = (float) valueToProportionOfLength (getValue());
    return juce::jmap (juce::jlimit (0.0f, 1.0f, proportion), -2.42f, 2.42f);
}

juce::String VintageKnob::getTooltip()
{
    return "Rate: " + juce::String (getValue(), getValue() < 1.0 ? 2 : 1) + " Hz";
}

void VintageKnob::paint (juce::Graphics& g)
{
    using namespace onctom::look;

    auto bounds = getLocalBounds().toFloat();
    const auto centre = bounds.getCentre();
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.385f;
    const auto capRadius = radius * 0.80f;

    const auto angle = knobAngle();

    // ------------------------------------------------------------------
    // Cast shadow on the panel
    // ------------------------------------------------------------------
    {
        juce::Path shadow;
        shadow.addEllipse (centre.x - radius * 0.94f + 5.0f,
                           centre.y - radius * 0.94f + 13.0f,
                           radius * 1.88f,
                           radius * 1.88f);

        juce::DropShadow (juce::Colour (0x8a000000), 20, { 0, 0 }).drawForPath (g, shadow);
    }

    // ------------------------------------------------------------------
    // Knurled plastic skirt
    // ------------------------------------------------------------------
    const auto skirtCentre = centre.translated (0.0f, 7.0f);

    {
        juce::ColourGradient skirt (juce::Colour (0xff3c3b38),
                                    skirtCentre.x - radius * 0.5f,
                                    skirtCentre.y - radius * 0.6f,
                                    juce::Colour (0xff070706),
                                    skirtCentre.x + radius,
                                    skirtCentre.y + radius,
                                    true);
        skirt.addColour (0.55, juce::Colour (0xff181715));
        g.setGradientFill (skirt);
        g.fillEllipse (skirtCentre.x - radius, skirtCentre.y - radius,
                       radius * 2.0f, radius * 2.0f);
    }

    // Knurling ridges. They rotate with the knob.
    {
        constexpr int numRidges = 84;
        const auto rotation = angle * 0.25f;

        for (int i = 0; i < numRidges; ++i)
        {
            const auto a = juce::MathConstants<float>::twoPi * (float) i / (float) numRidges
                         + rotation;

            const auto outer = 1.0f;
            const auto inner = 0.895f;
            const auto shade = (i % 2 == 0) ? 0.26f : 0.035f;

            g.setColour ((i % 2 == 0 ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (shade));
            g.drawLine (skirtCentre.x + std::sin (a) * radius * inner,
                        skirtCentre.y - std::cos (a) * radius * inner,
                        skirtCentre.x + std::sin (a) * radius * outer,
                        skirtCentre.y - std::cos (a) * radius * outer,
                        1.5f);
        }

        // Rim light around the knurled edge.
        juce::Path rim;
        rim.addCentredArc (skirtCentre.x, skirtCentre.y, radius - 1.0f, radius - 1.0f,
                           0.0f, -2.65f, -1.25f, true);
        g.setColour (juce::Colours::white.withAlpha (0.24f));
        g.strokePath (rim, juce::PathStrokeType (1.6f,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

        juce::Path lowerRim;
        lowerRim.addCentredArc (skirtCentre.x, skirtCentre.y, radius - 1.2f, radius - 1.2f,
                                0.0f, 0.75f, 2.45f, true);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (lowerRim, juce::PathStrokeType (2.0f,
                                                      juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
    }

    // ------------------------------------------------------------------
    // Top cap
    // ------------------------------------------------------------------
    const auto capCentre = centre.translated (0.0f, -7.0f);

    {
        juce::Path capShadow;
        capShadow.addEllipse (capCentre.x - capRadius * 1.02f,
                              capCentre.y - capRadius * 0.98f + 6.0f,
                              capRadius * 2.04f,
                              capRadius * 2.04f);
        g.setColour (juce::Colour (0x66000000));
        g.fillPath (capShadow);
    }

    {
        juce::ColourGradient cap (juce::Colour (0xff46443f),
                                  capCentre.x - capRadius * 0.45f,
                                  capCentre.y - capRadius * 0.65f,
                                  juce::Colour (0xff060606),
                                  capCentre.x + capRadius * 0.55f,
                                  capCentre.y + capRadius * 0.75f,
                                  true);
        cap.addColour (0.38, juce::Colour (0xff2c2b28));
        cap.addColour (0.82, juce::Colour (0xff10100f));
        g.setGradientFill (cap);
        g.fillEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                       capRadius * 2.0f, capRadius * 2.0f);
    }

    // Concentric machining grooves.
    for (int i = 1; i <= 4; ++i)
    {
        const auto rr = capRadius * (0.30f + 0.16f * (float) i);
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        g.drawEllipse (capCentre.x - rr, capCentre.y - rr, rr * 2.0f, rr * 2.0f, 1.0f);
    }

    // Specular sheen across the top-left of the cap.
    {
        juce::Path sheen;
        sheen.addCentredArc (capCentre.x, capCentre.y,
                             capRadius * 0.82f, capRadius * 0.82f, 0.0f,
                             -2.85f, -1.92f, true);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.strokePath (sheen, juce::PathStrokeType (3.4f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    // Outer bevel ring around the cap.
    {
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                       capRadius * 2.0f, capRadius * 2.0f, 1.4f);

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (capCentre.x - capRadius + 2.0f, capCentre.y - capRadius + 2.0f,
                       (capRadius - 2.0f) * 2.0f, (capRadius - 2.0f) * 2.0f, 1.0f);
    }

    // ------------------------------------------------------------------
    // Pointer
    // ------------------------------------------------------------------
    {
        const auto pointerInner = capRadius * 0.22f;
        const auto pointerOuter = capRadius * 0.80f;

        const auto dx = std::sin (angle);
        const auto dy = -std::cos (angle);

        const juce::Point<float> from (capCentre.x + dx * pointerInner,
                                       capCentre.y + dy * pointerInner);
        const juce::Point<float> to   (capCentre.x + dx * pointerOuter,
                                       capCentre.y + dy * pointerOuter);

        g.setColour (juce::Colour (0x99000000));
        g.drawLine ({ from.translated (1.4f, 2.2f), to.translated (1.4f, 2.2f) }, 8.0f);

        g.setColour (juce::Colour (0x30fff3d4));
        g.drawLine ({ from, to }, 9.4f);

        g.setColour (juce::Colour (0xfff3ecd9));
        g.drawLine ({ from, to }, 5.4f);
    }

    // ------------------------------------------------------------------
    // Small age marks on the knob
    // ------------------------------------------------------------------
    {
        juce::Random rng (0x4b4e0b);
        juce::Graphics::ScopedSaveState save (g);

        juce::Path clip;
        clip.addEllipse (capCentre.x - capRadius, capCentre.y - capRadius,
                         capRadius * 2.0f, capRadius * 2.0f);
        g.reduceClipRegion (clip);

        for (int i = 0; i < 14; ++i)
        {
            const auto x = capCentre.x + rng.nextFloat() * capRadius * 1.7f - capRadius * 0.85f;
            const auto y = capCentre.y + rng.nextFloat() * capRadius * 1.7f - capRadius * 0.85f;
            const auto len = 2.0f + rng.nextFloat() * 16.0f;
            const auto a = rng.nextFloat() * juce::MathConstants<float>::pi;

            g.setColour ((i % 3 == 0 ? juce::Colours::black : juce::Colours::white)
                             .withAlpha (0.05f + rng.nextFloat() * 0.06f));
            g.drawLine (x, y, x + std::cos (a) * len, y + std::sin (a) * len, 0.7f);
        }
    }

    // Hover / focus hint.
    if (isMouseOverOrDragging() || hasKeyboardFocus (false))
    {
        g.setColour (onctom::look::orange().withAlpha (0.30f));
        g.drawEllipse (centre.x - radius - 3.0f, centre.y - radius - 3.0f,
                       (radius + 3.0f) * 2.0f, (radius + 3.0f) * 2.0f, 1.6f);
    }
}

} // namespace onctom
