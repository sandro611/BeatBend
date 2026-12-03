cmake_minimum_required(VERSION 3.22)
project(Beat VERSION 1.0.0)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Beat
    COMPANY_NAME "Northstar Audio"
    BUNDLE_ID "audio.northstar.beat"
    PLUGIN_MANUFACTURER_CODE NsAu
    PLUGIN_CODE BeAt
    FORMATS VST3 Standalone
    PRODUCT_NAME "Beat"
    DESCRIPTION "Rhythmic time, pitch and glitch processor"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(Beat)
target_sources(Beat PRIVATE Source/PluginProcessor.cpp Source/PluginProcessor.h Source/PluginEditor.cpp Source/PluginEditor.h)
target_compile_features(Beat PRIVATE cxx_std_17)
target_compile_definitions(Beat PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Beat PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
