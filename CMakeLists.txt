cmake_minimum_required(VERSION 3.22)
project(DioGain VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DIOGAIN_CORE_TESTS_ONLY "Build the dependency-free metering tests without JUCE" OFF)
if (DIOGAIN_CORE_TESTS_ONLY)
    enable_testing()
    add_executable(DioGainMeterTests Tests/MeterCoreTests.cpp)
    target_include_directories(DioGainMeterTests PRIVATE Source)
    add_test(NAME DioGain_MeterCore COMMAND DioGainMeterTests)
    return()
endif()

# Set JUCE_SOURCE_DIR to use a local JUCE clone and avoid downloading twice.
if (DEFINED JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.16-security
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

if (APPLE)
    set(DIOGAIN_FORMATS VST3 AU)
else()
    set(DIOGAIN_FORMATS VST3)
endif()

juce_add_plugin(DioGain
    COMPANY_NAME "Dioalex Music Tools"
    BUNDLE_ID "com.dioalexmusictools.diogain"
    PLUGIN_MANUFACTURER_CODE DiBe
    PLUGIN_CODE Dg01
    PRODUCT_NAME "DioGain"
    DESCRIPTION "Input level and clipping meter - silent pass-through"
    FORMATS ${DIOGAIN_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx" "Analyzer"
)

juce_add_binary_data(DMTBrandAssets SOURCES
    Assets/DMT_Logo.png
    Assets/DMT_Icon.png
    Assets/DioGain_Red_Metal.png
)
juce_generate_juce_header(DioGain)

target_sources(DioGain PRIVATE
    Source/MeterCore.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_compile_definitions(DioGain PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(DioGain PRIVATE
    DMTBrandAssets
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
)

enable_testing()
add_executable(DioGainMeterTests Tests/MeterCoreTests.cpp)
target_include_directories(DioGainMeterTests PRIVATE Source)
add_test(NAME DioGain_MeterCore COMMAND DioGainMeterTests)