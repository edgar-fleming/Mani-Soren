#include "FaceplateFonts.h"
#include "BinaryData.h"

namespace
{
    juce::Typeface::Ptr load (const void* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }

    juce::Font make (juce::Typeface::Ptr typeface, float cssPx, float letterSpacingPx, bool tabularNumbers)
    {
        auto options = juce::FontOptions (typeface).withPointHeight (cssPx);
        if (tabularNumbers)
            options = options.withFeatureEnabled ("tnum");

        juce::Font font (options);
        if (letterSpacingPx != 0.0f)
            font.setExtraKerningFactor (letterSpacingPx / font.getHeight());
        return font;
    }
}

juce::Font FaceplateFonts::dmSansMedium (float cssPx, float letterSpacingPx, bool tabularNumbers)
{
    static auto opsz9 = load (BinaryData::DMSansMediumopsz9_ttf, BinaryData::DMSansMediumopsz9_ttfSize);
    static auto opsz11 = load (BinaryData::DMSansMediumopsz11_ttf, BinaryData::DMSansMediumopsz11_ttfSize);
    return make (cssPx < 11.0f ? opsz9 : opsz11, cssPx, letterSpacingPx, tabularNumbers);
}

juce::Font FaceplateFonts::dmSansRegular (float cssPx)
{
    static auto opsz12 = load (BinaryData::DMSansRegularopsz12_ttf, BinaryData::DMSansRegularopsz12_ttfSize);
    return make (opsz12, cssPx, 0.0f, false);
}

juce::Font FaceplateFonts::cormorantBold (float cssPx, float letterSpacingPx)
{
    static auto bold = load (BinaryData::CormorantGaramondBold_ttf, BinaryData::CormorantGaramondBold_ttfSize);
    return make (bold, cssPx, letterSpacingPx, false);
}

juce::Font FaceplateFonts::jetBrainsMono (float cssPx)
{
    static auto regular = load (BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize);
    return make (regular, cssPx, 0.0f, false);
}
