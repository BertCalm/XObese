cmake_minimum_required(VERSION 3.22)
project(XObese VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch JUCE
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        7.0.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# Plugin target
juce_add_plugin(XObese
    COMPANY_NAME                "XO_OX"
    PLUGIN_MANUFACTURER_CODE    XoOx
    PLUGIN_CODE                 Xobs
    FORMATS                     AU VST3 Standalone AUv3
    PRODUCT_NAME                "XObese"
    BUNDLE_ID                   com.xo-ox.xobese
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    COPY_PLUGIN_AFTER_BUILD     TRUE
)

# Source files
target_sources(XObese PRIVATE
    # Entry points
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp

    # State
    Source/State/ParameterLayout.cpp
    Source/State/PresetManager.cpp

    # DSP
    Source/DSP/SynthEngine.cpp
    Source/DSP/Voice.cpp
    Source/DSP/Oscillator.cpp
    Source/DSP/Envelope.cpp
    Source/DSP/VoiceAllocator.cpp
    Source/DSP/WavetableBank.cpp
    Source/DSP/LadderFilter.cpp
    Source/DSP/MojoEngine.cpp

    # FX
    Source/FX/Saturation.cpp
    Source/FX/Bitcrusher.cpp
    Source/FX/Chorus.cpp
    Source/FX/PingPongDelay.cpp
    Source/FX/DattorroReverb.cpp
    Source/FX/Limiter.cpp
    Source/FX/FXChain.cpp

    # UI
    Source/UI/LookAndFeel_XObese.cpp
    Source/UI/NotePad.cpp
    Source/UI/FXPad.cpp
    Source/UI/TopBar.cpp
    Source/UI/VoiceDrawer.cpp
    Source/UI/ReactionIcon.cpp

    # Util
    Source/Util/MathUtils.h
    Source/Util/PerlinNoise.h
)

target_include_directories(XObese PRIVATE Source)

# JUCE modules
target_link_libraries(XObese
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# JUCE compile definitions
target_compile_definitions(XObese
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)
