#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <optional>
#include <string_view>
#include <vector>

struct SorenPreset
{
    struct Row { double inputGain, inputRange, symmetry; };
    struct Output { double range, atten; };

    const char* name;
    const char* category;
    int filterMode;
    double xOverFreq;
    double xOverMultiplier;
    double inputGain, inputRange, symmetry, feedback;
    int transformer;
    double xFade;
    bool msIn, msOut, solo, hardBypass;
    std::optional<Output> output {};
    std::optional<Row> rowR {};
    std::optional<Output> outputR {};
};

inline constexpr std::array<SorenPreset, 37> sorenPresets {{
    { "1. Mastering 3rd-Harmonic Tape Glue",      "Mastering",           0, 0,   0,  2.0, 0,  50, 0,  0,   100, false, false, false, false },
    { "2. Warm Analog Master (SiFe Iron)",        "Mastering",           0, 0,   0,  3.0, 0,  45, 5,  1,   100, false, false, false, false },
    { "3. Vocal & Snare Air Exciter (HP)",        "Frequency-Selective", 1, 100, 10, 4.5, 0,  35, 5,  0,   100, false, false, false, false },
    { "4. Punchy Bass & Kick Saturator (LP)",     "Frequency-Selective", 2, 220, 1,  6.0, 0,  30, 0,  1,   100, false, false, false, false },
    { "5. Wide Mid-Range Vocal Presence",         "Frequency-Selective", 5, 330, 1,  5.0, 0,  40, 0,  1,   75,  false, false, false, false },
    { "6. Even Harmonics Tube Glow (H2)",         "Harmonic Color",      0, 0,   0,  4.0, 0,  15, 0,  0,   90,  false, false, false, false },
    { "7. Parallel Drum Bus Crusher",             "Mix Bus",             0, 0,   0,  6.5, 10, 25, 0,  1, 45,  false, false, false, false },
    { "8. Mid/Side Phantom Center Glue",          "Mix Bus",             0, 0,   0,  3.5, 0,  50, 5,  0,   100, true,  true,  false, false },
    { "9. Stiff Knee Peak Limiting (+10 dB FB)",  "Harmonic Color",      0, 0,   0,  5.5, 0,  50, 10, 0,   100, false, false, false, false },
    { "10. Searing Pentode Valve Overdrive",      "Extreme",             0, 0,   0,  8.0, 10, 10, 0,  1, 100, false, false, false, false },

    { "11. Driven Master Glue (Nano)",            "Mastering",           0, 0,   0,  3.0, 10, 50, 5,  0, 100, false, false, false, false, SorenPreset::Output { -10, -2.5 } },
    { "12. Master Weight (SiFe Low End)",         "Mastering",           0, 0,   0,  2.0, 10, 45, 0,  1, 100, false, false, false, false, SorenPreset::Output { -10, -1.0 } },
    { "13. Master Air Sheen (Band-Pass 4.7k)",    "Mastering",           3, 470, 10, 0.0, 20, 50, 5,  0, 100, false, false, false, false, SorenPreset::Output { -10, -9.5 } },
    { "14. Vocal Forward (Wide Mid)",             "Frequency-Selective", 5, 150, 1,  6.0, 10, 40, 5,  1, 100, false, false, false, false, SorenPreset::Output { -10, -5.5 } },
    { "15. Snare Crack (Band-Pass 1.5k)",         "Frequency-Selective", 3, 150, 10, 6.0, 20, 50, 0,  0, 70,  false, false, false, false, SorenPreset::Output { -20, -5.5 } },
    { "16. De-Mud Drive (Band-Reject 330)",       "Frequency-Selective", 4, 330, 1,  5.0, 10, 50, 0,  1, 100, false, false, false, false, SorenPreset::Output { -10, -4.0 } },
    { "17. Top-End Grit (HP 2.2k)",               "Frequency-Selective", 1, 220, 10, 8.0, 20, 50, 10, 0, 80,  false, false, false, false, SorenPreset::Output { -20, -7.5 } },
    { "18. Second-Harmonic Bloom",                "Harmonic Color",      0, 0,   0,  0.0, 10, 0,  0,  0, 100, false, false, false, false, SorenPreset::Output { 0, -10.0 } },
    { "19. Tight Odd Harmonics (+10 dB FB)",      "Harmonic Color",      0, 0,   0,  6.0, 10, 50, 10, 0, 100, false, false, false, false, SorenPreset::Output { -10, -5.5 } },
    { "20. Bus Thickener (Even Harmonics)",       "Mix Bus",             0, 0,   0,  3.0, 10, 25, 0,  1, 100, false, false, false, false, SorenPreset::Output { -10, -2.0 } },
    { "21. Drum Bus Parallel Smash",              "Mix Bus",             0, 0,   0,  6.0, 20, 40, 10, 1, 35,  false, false, false, false, SorenPreset::Output { -20, -1.0 } },
    { "22. Low-End Weight (LP 150)",              "Mix Bus",             2, 150, 1,  2.0, 20, 35, 0,  1, 100, false, false, false, false, SorenPreset::Output { -10, -10.5 } },
    { "23. Mid/Side Driven Glue",                 "Mix Bus",             0, 0,   0,  2.0, 10, 50, 5,  0, 100, true,  true,  false, false, SorenPreset::Output { -10, -1.5 } },
    { "24. Full Tube Saturation",                 "Extreme",             0, 0,   0,  4.0, 20, 30, 0,  1, 100, false, false, false, false, SorenPreset::Output { -20, -1.5 } },
    { "25. Broken Tube Fuzz",                     "Extreme",             0, 0,   0,  8.0, 20, 0,  0,  1, 100, false, false, false, false, SorenPreset::Output { -20, -10.0 } },

    { "26. Mix Density (turn down Input Gain)",   "Mix & Master Density", 0, 0,   0, 10.0, 10, 50, 5,  0, 100, false, false, false, false, SorenPreset::Output { -10, -9.0 } },
    { "27. Master Glue, Lows Clean (turn down X-Fade)", "Mix & Master Density", 1, 150, 1, 10.0, 10, 50, 5, 0, 100, false, false, false, false, SorenPreset::Output { -10, -9.5 } },
    { "28. Bass on Small Speakers (turn down Input Gain)", "Make It Sit", 2, 220, 1,  8.0, 20, 30, 0,  1, 100, false, false, false, false, SorenPreset::Output { -20, -6.5 } },
    { "29. Vocal Upper-Mid Push (turn down Input Gain)", "Make It Sit",  3, 220, 10, 6.0, 20, 50, 5,  0, 100, false, false, false, false, SorenPreset::Output { -20, -5.5 } },
    { "30. Drum Bus Parallel Smash (turn down X-Fade)", "Drum Energy",   0, 0,   0, 10.0, 20, 40, 0,  1, 50,  false, false, false, false, SorenPreset::Output { -20, -3.0 } },
    { "31. Drum Top Snap, HP 330 (turn down X-Fade)", "Drum Energy",     1, 330, 1,  8.0, 20, 50, 0,  0, 60,  false, false, false, false, SorenPreset::Output { -20, -6.5 } },
    { "32. Side Air, Wider (turn down R/S Input Gain)", "Stereo Width",  0, 0,   0,  0.0, 0,  50, 5,  0, 100, true,  true,  false, false, SorenPreset::Output { 0, 0.5 }, SorenPreset::Row { 4.0, 20, 50 }, SorenPreset::Output { -20, -3.5 } },
    { "33. Solid Centre, Mid Only (turn down Input Gain)", "Stereo Width", 0, 0,  0,  8.0, 10, 50, 5,  1, 100, true,  true,  false, false, SorenPreset::Output { -10, -5.5 }, SorenPreset::Row { 0.0, 0, 50 }, SorenPreset::Output { 0, 0.5 } },
    { "34. Opposite Symmetry Widener (turn Symmetry to 50)", "Stereo Width", 0, 0, 0, 6.0, 10, 15, 0,  1, 100, false, false, false, false, SorenPreset::Output { -10, -5.0 }, SorenPreset::Row { 6.0, 10, 85 }, SorenPreset::Output { -10, -5.0 } },
    { "35. Cold Synth Warmer (turn Symmetry to 50)", "Warmth",            0, 0,   0,  6.0, 10, 10, 0,  1, 100, false, false, false, false, SorenPreset::Output { -10, -5.5 } },
    { "36. DI Bass Tube Amp (turn down Input Gain)", "Warmth",            5, 70,  1,  8.0, 10, 25, 0,  1, 100, false, false, false, false, SorenPreset::Output { -10, -7.5 } },
    { "37. Breakdown Destroyer (automate X-Fade)", "Sound Design",        5, 150, 1, 10.5, 20, 5,  0,  1, 100, false, false, false, false, SorenPreset::Output { -20, -10.5 } },
}};

inline std::vector<int> presetDropdownOrder()
{
    std::vector<int> order;
    std::vector<std::string_view> categories;
    for (const auto& p : sorenPresets)
        if (std::find (categories.begin(), categories.end(), p.category) == categories.end())
            categories.push_back (p.category);
    for (auto category : categories)
        for (size_t i = 0; i < sorenPresets.size(); ++i)
            if (sorenPresets[i].category == category)
                order.push_back ((int) i);
    return order;
}
