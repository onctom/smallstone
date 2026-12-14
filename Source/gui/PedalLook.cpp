#include "gui/PedalLook.h"

#include <BinaryData.h>

namespace onctom::look
{
namespace
{
    juce::Typeface::Ptr makeTypeface (const void* data, size_t dataSize)
    {
        return juce::Typeface::createSystemTypefaceFor (data, dataSize);
    }
}

juce::Typeface::Ptr boldTypeface()
{
    static const auto typeface = makeTypeface (BinaryData::Quicksand_Bold_ttf,
                                               (size_t) BinaryData::Quicksand_Bold_ttfSize);
    return typeface;
}

juce::Typeface::Ptr mediumTypeface()
{
    static const auto typeface = makeTypeface (BinaryData::Quicksand_Medium_ttf,
                                               (size_t) BinaryData::Quicksand_Medium_ttfSize);
    return typeface;
}

juce::Typeface::Ptr regularTypeface()
{
    static const auto typeface = makeTypeface (BinaryData::Quicksand_Regular_ttf,
                                               (size_t) BinaryData::Quicksand_Regular_ttfSize);
    return typeface;
}

juce::Font quicksand (float height, bool bold, float extraKerning)
{
    const auto options = juce::FontOptions (bold ? boldTypeface() : mediumTypeface())
                             .withHeight (height);

    return juce::Font (options).withExtraKerningFactor (extraKerning);
}

const juce::Image& logoImage()
{
    static const auto image = juce::ImageFileFormat::loadFrom (BinaryData::onctom_logo_png,
                                                                (size_t) BinaryData::onctom_logo_pngSize);
    return image;
}

juce::Path makePedalFacePath()
{
    juce::Path path;
    path.addRoundedRectangle (faceX, faceY, faceW, faceH,
                              24.0f, 24.0f,
                              true, true, false, false);
    return path;
}

void drawSpacedText (juce::Graphics& g,
                     const juce::String& text,
                     juce::Rectangle<float> area,
                     juce::Justification justification,
                     float height,
                     float kerning,
                     bool bold)
{
    g.setFont (quicksand (height, bold, kerning));
    g.drawText (text, area, justification, false);
}

} // namespace onctom::look
