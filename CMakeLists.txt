cmake_minimum_required(VERSION 3.24)
project(DragonAcordeon VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(DragonAcordeon
  COMPANY_NAME "Dragon Audio" PRODUCT_NAME "Dragon Acordeon PRO"
  PLUGIN_MANUFACTURER_CODE Drau PLUGIN_CODE Dacp FORMATS VST3
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument Synth)
juce_add_binary_data(Recursos SOURCES Assets/interfaz.png)
target_sources(DragonAcordeon PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(DragonAcordeon PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_compile_options(DragonAcordeon PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
target_link_libraries(DragonAcordeon PRIVATE Recursos juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags)
