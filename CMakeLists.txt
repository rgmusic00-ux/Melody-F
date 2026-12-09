cmake_minimum_required(VERSION 3.22)
project(MelodyForge VERSION 2.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MelodyForge
    COMPANY_NAME "MelodyForge"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Mfor
    PLUGIN_CODE Mfg2
    FORMATS VST3 Standalone
    PRODUCT_NAME "MelodyForge"
    COPY_PLUGIN_AFTER_BUILD FALSE)

# TODO el plugin vive en un solo archivo
target_sources(MelodyForge PRIVATE Source/MelodyForge.cpp)

target_compile_definitions(MelodyForge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(MelodyForge
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_warning_flags)
