#pragma once

#include <juce_graphics/juce_graphics.h>

namespace FaceplateFonts
{
    juce::Font dmSansMedium (float cssPx, float letterSpacingPx = 0.0f, bool tabularNumbers = false);
    juce::Font dmSansRegular (float cssPx);
    juce::Font cormorantBold (float cssPx, float letterSpacingPx = 0.0f);
    juce::Font jetBrainsMono (float cssPx);
}
