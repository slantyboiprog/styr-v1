cmake_minimum_required(VERSION 3.22)
# static MSVC runtime so the VST3 doesn't need the VC++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

project(Styr VERSION 0.1.0)

# ON for local builds; the GitHub workflow turns it OFF (CI runners can't write to system plugin folders)
option(STYR_COPY_AFTER_BUILD "Copy the VST3 to the system plugin folder after building" ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Styr
    COMPANY_NAME "Styr"
    PRODUCT_NAME "styr"
    PLUGIN_MANUFACTURER_CODE Styr
    PLUGIN_CODE Sty1
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD ${STYR_COPY_AFTER_BUILD})

target_sources(Styr PRIVATE
    Source/Dsp.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp)

target_compile_features(Styr PRIVATE cxx_std_17)
target_compile_definitions(Styr PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Styr
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
