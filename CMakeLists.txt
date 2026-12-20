cmake_minimum_required(VERSION 3.22)
project(LIMINAL_exe VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LIMINAL_exe
  COMPANY_NAME "Liminal Audio"
  PLUGIN_MANUFACTURER_CODE Lmnl
  PLUGIN_CODE Lm01
  FORMATS VST3 Standalone
  PRODUCT_NAME "LIMINAL.exe"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(LIMINAL_exe PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginProcessor.h
  Source/PluginEditor.cpp
  Source/PluginEditor.h)

target_compile_features(LIMINAL_exe PRIVATE cxx_std_17)
target_compile_definitions(LIMINAL_exe PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(LIMINAL_exe PRIVATE
  juce::juce_audio_utils
  juce::juce_dsp
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)
