# Mani Soren

**A free tube saturator for mixing and mastering. VST3 and AU for macOS.**

![Mani Soren faceplate](renders/mani-soren-faceplate@4x.png)

Mani Soren adds the sound of a two-channel valve mastering processor: push-pull pentode tubes, a choice of two transformers, and a crossover that lets you saturate only part of the spectrum. Use it gently to glue a mix together, or push it into thick, driven colour.

![Formats](https://img.shields.io/badge/formats-VST3%20%7C%20AU-informational)
![Platform](https://img.shields.io/badge/platform-macOS%2011%2B%20(Intel%20%7C%20Apple%20Silicon)-lightgrey)
![License](https://img.shields.io/badge/license-AGPLv3-green)

## Install

1. Download the latest **Mani-Soren-…-macOS.zip** from [Releases](https://github.com/edgar-fleming/Mani-Soren/releases) and unzip it.
2. Copy `Mani Soren.vst3` to `~/Library/Audio/Plug-Ins/VST3` and/or `Mani Soren.component` to `~/Library/Audio/Plug-Ins/Components`.
3. Mani Soren isn't notarized by Apple, so macOS blocks downloaded copies. Run this once in Terminal:

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Mani Soren.vst3" ~/Library/Audio/Plug-Ins/Components/"Mani Soren.component"
   ```

4. Restart your DAW. Mani Soren appears under **Mani Audio**.

Works in any DAW that hosts VST3 or AU plugins, on macOS 11 or newer (Intel and Apple Silicon). **Windows (VST3) is coming soon.**

## Getting started

1. Load a preset from the menu at the top. Presets 1–10 are gentle starting points; the higher numbers are stronger.
2. Raise **Input Gain** until you hear the tubes thicken the sound. For more drive, switch the input range to **+10** or **+20**.
3. Turn **Symmetry** away from the centre for a warmer, rounder tone.
4. Use **Hard BP** (or the power switch) to compare with the original. Most presets play at about the same loudness as bypass, so you hear the colour rather than a volume jump.

## The controls

The top row (L/M) and bottom row (R/S) have the same controls. When **L/R Linked** is on they move together; turn it off to set them separately.

| Control | What it does |
|---|---|
| **X-Over** | The crossover frequency, 70–470 Hz. **x10** multiplies it by ten (700 Hz–4.7 kHz). |
| **Mode** | Which part of the spectrum goes through the tubes: **Flat** (everything), **HP** (above X-Over), **LP** (below), **Band-Pass** (around it), **Band-Reject** (everything except around it), **Wide Mid** (a wide band around three times X-Over; x10 has no effect here). The rest passes through clean. |
| **Input Gain** | How hard the tubes are driven, −0.5 to +10.5 dB. The **0 / +10 / +20** switch beside it adds more. |
| **Output Att** | The level coming out of the tubes, +0.5 to −10.5 dB. The **0 / −10 / −20** switch beside it takes off more. |
| **Symmetry** | Balances the two tubes in each pair. At the centre (50) you get the cleanest, mostly odd-harmonic tone. Turning either way adds even harmonics: warmer and fuller. The **Bias** lights follow it. |
| **X-Fade** | Blends the dry signal with the tube signal, for parallel saturation without a send. |
| **Feedback** | **Off**, **5 dB** or **10 dB** of negative feedback. More feedback means a tighter, cleaner sound with less distortion. |
| **X-form** | The transformer. **Nano** is clean. **SiFe** (silicon iron) adds weight and saturation in the low end. |
| **Mute** | Silences one row (L/M or R/S). |
| **Solo** | Plays only the band going through the tubes, so you can hear what the Mode and X-Over are picking out. |
| **MS On** | **Input** turns left/right into mid/side before processing; **Output** turns it back. With both on, the top row works on the middle of the mix and the bottom row on the sides. |
| **Status** | **On** or **Hard BP** (bypass). |
| **Power** | Switches the unit on or off (off is also a bypass). |

**At the top of the window:**

| Control | What it does |
|---|---|
| **Presets** | The preset menu, with arrows to step through it. |
| **Reset** | Returns every control to its default. |
| **L/R Linked** | Links the two rows, or lets you set them separately. |
| **Level Match** | Turns Output Att down automatically as you turn Input Gain up, so drive changes don't just make it louder. |
| **50 / 75 / 100 %** | Window size. |

**Lights:**
- **Gain L/R:** glow green, then yellow, then red as each channel's tubes are driven harder.
- **Bias:** one light per tube. They show how Symmetry is unbalancing each pair.

## Presets

37 presets in 11 categories: Mastering, Frequency-Selective, Harmonic Color, Mix Bus, Extreme, Mix & Master Density, Make It Sit, Drum Energy, Stereo Width, Warmth and Sound Design.

Many presets start deliberately strong and name the control to turn down, for example *Mix Density (turn down Input Gain)*. Dial it back until you only notice the effect when you bypass it.

Presets 1–10 load with Level Match on. Presets 11–37 store their own output level (Level Match off), so they play at about the same loudness as bypass.

## Building from source

You need Xcode's command-line tools, CMake 3.22 or newer, and git. JUCE is downloaded automatically on the first build.

```bash
cmake -S vst3 -B vst3/build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build vst3/build --target ManiSoren_All -j8
```

The build installs the plugins into `~/Library/Audio/Plug-Ins` automatically. Restart your DAW afterwards.

## License

Mani Soren is free and open source, released under the **GNU Affero General Public License v3.0** (see [LICENSE](LICENSE)). It isn't for sale. You may use, change and share it, and anyone who distributes a modified version must share their source under the same licence.

Built with [JUCE](https://juce.com). Fonts: DM Sans, Cormorant Garamond and JetBrains Mono (SIL Open Font License). VST is a registered trademark of Steinberg Media Technologies GmbH.

*Mani Soren is an independent project. Any hardware or company names imply no affiliation or endorsement.*
