cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(YTGrab VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

option(YTGRAB_INSTALL_AFTER_BUILD "Copy the plug-ins into ~/Library/Audio/Plug-Ins after building" ON)
option(YTGRAB_BUILD_SCREENSHOTS "Build the tool that renders the README screenshots" OFF)

juce_add_plugin(YTGrab
    COMPANY_NAME "YTGrab"
    PLUGIN_MANUFACTURER_CODE Ytgb
    PLUGIN_CODE Ytg1
    FORMATS AU VST3
    PRODUCT_NAME "YT Grab"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${YTGRAB_INSTALL_AFTER_BUILD}
    VST3_CATEGORIES Fx Tools
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(YTGrab PRIVATE
    Source/Downloader.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_features(YTGrab PRIVATE cxx_std_17)

target_compile_definitions(YTGrab PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(YTGrab
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

if(YTGRAB_BUILD_SCREENSHOTS)
    juce_add_gui_app(YTGrabScreenshots PRODUCT_NAME "YTGrabScreenshots")
    target_sources(YTGrabScreenshots PRIVATE
        tools/Screenshots.cpp
        Source/Downloader.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_include_directories(YTGrabScreenshots PRIVATE Source)
    target_compile_features(YTGrabScreenshots PRIVATE cxx_std_17)
    target_compile_definitions(YTGrabScreenshots PRIVATE
        JucePlugin_Name="YT Grab" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(YTGrabScreenshots PRIVATE juce::juce_audio_utils)
endif()
