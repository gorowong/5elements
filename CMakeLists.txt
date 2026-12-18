cmake_minimum_required(VERSION 3.22)

project(FiveElements VERSION 1.1.0 LANGUAGES C CXX)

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

set(FIVE_ELEMENTS_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND FIVE_ELEMENTS_FORMATS AU)
endif()

juce_add_plugin(FiveElements
    COMPANY_NAME "5 Elements Band Lab"
    BUNDLE_ID "com.fiveelementsband.fiveelements"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE FeBd
    PLUGIN_CODE FeFx
    FORMATS ${FIVE_ELEMENTS_FORMATS}
    PRODUCT_NAME "5 Elements"
    VST3_CATEGORIES "Fx" "Filter" "Pitch Shift"
    AU_MAIN_TYPE kAudioUnitType_Effect
)

juce_add_binary_data(FiveElementsAssets
    HEADER_NAME "FiveElementsBinaryData.h"
    NAMESPACE FiveElementsBinaryData
    SOURCES
        assets/ancient_scripture_bg.jpg
        assets/ink_cjk_brush.ttf
        assets/ink_cjk_fallback.ttf
        assets/ink_en_brush.otf
)

target_sources(FiveElements
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_include_directories(FiveElements
    PRIVATE
        Source
        Source/DSP
        Source/GUI
)

target_compile_definitions(FiveElements
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

if(MSVC)
    target_compile_options(FiveElements PRIVATE /utf-8 /W3)
else()
    target_compile_options(FiveElements PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

target_link_libraries(FiveElements
    PRIVATE
        FiveElementsAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

add_executable(FiveElementsDspTest Tests/DspSmokeTest.cpp)
target_include_directories(FiveElementsDspTest PRIVATE Source/DSP)
if(MSVC)
    target_compile_options(FiveElementsDspTest PRIVATE /utf-8 /W3)
else()
    target_compile_options(FiveElementsDspTest PRIVATE -Wall -Wextra)
endif()
