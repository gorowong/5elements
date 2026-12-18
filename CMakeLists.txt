cmake_minimum_required(VERSION 3.22)

project(WuXingEffect VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# macOS Universal Binary (Apple Silicon + Intel) when building on macOS
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures for macOS" FORCE)
endif()

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.9
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(WUXING_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND WUXING_FORMATS AU)
endif()

juce_add_plugin(WuXingEffect
    COMPANY_NAME "WuXing Band Lab"
    BUNDLE_ID "com.wuxingband.wuxingeffect"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE WxBd
    PLUGIN_CODE WxFx
    FORMATS ${WUXING_FORMATS}
    PRODUCT_NAME "WuXing Effect"
    VST3_CATEGORIES "Fx" "Filter" "Pitch Shift"
    AU_MAIN_TYPE kAudioUnitType_Effect
)

juce_add_binary_data(WuXingAssets
    HEADER_NAME "WuXingBinaryData.h"
    NAMESPACE WuXingBinaryData
    SOURCES
        assets/wuxing_bg.jpg
)

target_sources(WuXingEffect
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_include_directories(WuXingEffect
    PRIVATE
        Source
        Source/DSP
        Source/GUI
)

target_compile_definitions(WuXingEffect
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

if(MSVC)
    # Critical so Traditional Chinese UTF-8 literals compile cleanly on Windows MSVC
    target_compile_options(WuXingEffect PRIVATE /utf-8 /W3)
else()
    target_compile_options(WuXingEffect PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

target_link_libraries(WuXingEffect
    PRIVATE
        WuXingAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Standalone C++ DSP verification test (zero JUCE dependency, fast headless audio check)
add_executable(WuXingDspTest Tests/DspSmokeTest.cpp)
target_include_directories(WuXingDspTest PRIVATE Source/DSP)
if(MSVC)
    target_compile_options(WuXingDspTest PRIVATE /utf-8 /W3)
else()
    target_compile_options(WuXingDspTest PRIVATE -Wall -Wextra)
endif()
