#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace onctom::look
{
    inline constexpr float designWidth  = 720.0f;
    inline constexpr float designHeight = 900.0f;

    inline constexpr float faceX = 60.0f;
    inline constexpr float faceY = 34.0f;
    inline constexpr float faceW = 600.0f;
    inline constexpr float faceH = 800.0f;

    inline constexpr float bandTop = 565.0f;
    inline constexpr float bandBottom = 730.0f;

    // Aged off-white panel paint, slightly warm.
    inline juce::Colour panelLight()    { return juce::Colour (0xffe9e3d2); }
    inline juce::Colour panelMid()      { return juce::Colour (0xffd7d0bb); }
    inline juce::Colour panelDark()     { return juce::Colour (0xffb9b19b); }
    inline juce::Colour agedMetal()     { return juce::Colour (0xff96907f); }
    inline juce::Colour ink()           { return juce::Colour (0xff29251f); }
    inline juce::Colour fadedInk()      { return juce::Colour (0xff4e483c); }
    inline juce::Colour orange()        { return juce::Colour (0xffff6a1a); }
    inline juce::Colour orangeDeep()    { return juce::Colour (0xffdd4d08); }
    inline juce::Colour bandBlack()     { return juce::Colour (0xff11100e); }
    inline juce::Colour bandBlackLight(){ return juce::Colour (0xff2a2825); }
    inline juce::Colour chromeLight()   { return juce::Colour (0xfff5f3ec); }
    inline juce::Colour chromeMid()     { return juce::Colour (0xffa8a59b); }
    inline juce::Colour chromeDark()    { return juce::Colour (0xff45433d); }
    inline juce::Colour ledAmber()      { return juce::Colour (0xffff5622); }

    juce::Typeface::Ptr boldTypeface();
    juce::Typeface::Ptr mediumTypeface();
    juce::Typeface::Ptr regularTypeface();

    /** Quicksand with an optional tracking factor (a multiple of the height). */
    juce::Font quicksand (float height, bool bold = false, float extraKerning = 0.0f);

    const juce::Image& logoImage();

    juce::Path makePedalFacePath();

    /** Draws text with a baked-in letter-spacing look. */
    void drawSpacedText (juce::Graphics& g,
                         const juce::String& text,
                         juce::Rectangle<float> area,
                         juce::Justification justification,
                         float height,
                         float kerning = 0.10f,
                         bool bold = false);
}
