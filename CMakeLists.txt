cmake_minimum_required(VERSION 3.22)
project(ElGalloSat VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.14 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ElGalloSat
    PRODUCT_NAME "El Gallo Sat" COMPANY_NAME "KAIBEATS"
    PLUGIN_MANUFACTURER_CODE Kaib PLUGIN_CODE Gsat
    FORMATS VST3 VST3_CATEGORIES Fx Dynamics)
target_sources(ElGalloSat PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp
    Source/DSP/ThreeBandEQ.cpp Source/DSP/VocalCompressor.cpp Source/DSP/OddHarmonicsSaturator.cpp)
target_compile_definitions(ElGalloSat PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ElGalloSat PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

juce_add_console_app(HarmonicsTest)
target_sources(HarmonicsTest PRIVATE Tests/HarmonicsTest.cpp Source/DSP/OddHarmonicsSaturator.cpp)
target_compile_definitions(HarmonicsTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(HarmonicsTest PRIVATE juce::juce_dsp)
