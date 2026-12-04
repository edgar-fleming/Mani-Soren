cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0")

project(ManiSoren VERSION 0.2.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ManiSoren
    COMPANY_NAME "Mani Audio"
    BUNDLE_ID com.maniaudio.manisoren
    PLUGIN_MANUFACTURER_CODE Mani
    PLUGIN_CODE Msrn
    FORMATS VST3 AU
    PRODUCT_NAME "Mani Soren"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
)

juce_add_binary_data(ManiSorenFonts
    SOURCES
        Fonts/DMSans-Medium-opsz9.ttf
        Fonts/DMSans-Medium-opsz11.ttf
        Fonts/DMSans-Regular-opsz12.ttf
        Fonts/CormorantGaramond-Bold.ttf
        Fonts/JetBrainsMono-Regular.ttf
)

set(MANI_SOREN_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SorenDSP.cpp
    Source/WebParameters.cpp
    Source/FaceplateFonts.cpp
    Source/HardwareControls.cpp
    Source/RackFaceplate.cpp
    Source/HeaderBar.cpp
)

target_sources(ManiSoren PRIVATE ${MANI_SOREN_SOURCES})
target_compile_features(ManiSoren PRIVATE cxx_std_20)
set_source_files_properties(${MANI_SOREN_SOURCES} PROPERTIES COMPILE_OPTIONS -Wno-float-equal)

target_compile_definitions(ManiSoren
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISABLE_COREGRAPHICS_FONT_SMOOTHING=1
)

target_link_libraries(ManiSoren
    PRIVATE
        ManiSorenFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

include(tests/test-targets.cmake OPTIONAL)
