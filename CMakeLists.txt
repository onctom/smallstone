cmake_minimum_required(VERSION 3.22)

project(SmallStone VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ------------------------------------------------------------------------------
# Options
# ------------------------------------------------------------------------------
option(SMALLSTONE_BUILD_TESTS   "Build the DSP unit tests"        ON)
option(SMALLSTONE_BUILD_PREVIEW "Build the offline UI previewer"  ON)
set(SMALLSTONE_JUCE_DIR "" CACHE PATH "Path to a JUCE source checkout (optional)")

# ------------------------------------------------------------------------------
# JUCE
# ------------------------------------------------------------------------------
if(SMALLSTONE_JUCE_DIR)
    if(NOT EXISTS "${SMALLSTONE_JUCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "SMALLSTONE_JUCE_DIR does not point at a JUCE checkout: ${SMALLSTONE_JUCE_DIR}")
    endif()
    add_subdirectory("${SMALLSTONE_JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    find_package(JUCE CONFIG QUIET)
    if(NOT JUCE_FOUND)
        if(DEFINED ENV{JUCE_DIR} AND EXISTS "$ENV{JUCE_DIR}/CMakeLists.txt")
            add_subdirectory("$ENV{JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
        elseif(EXISTS "$ENV{HOME}/JUCE/CMakeLists.txt")
            add_subdirectory("$ENV{HOME}/JUCE" "${CMAKE_BINARY_DIR}/JUCE")
        else()
            message(FATAL_ERROR
                "JUCE was not found. Set SMALLSTONE_JUCE_DIR (or the JUCE_DIR environment "
                "variable) to a JUCE checkout, or install JUCE so that find_package(JUCE) succeeds.")
        endif()
    endif()
endif()

# ------------------------------------------------------------------------------
# Embedded assets
# ------------------------------------------------------------------------------
juce_add_binary_data(SmallStoneAssets
    NAMESPACE BinaryData
    SOURCES
        assets/onctom_logo.png
        assets/fonts/Quicksand_Bold.ttf
        assets/fonts/Quicksand_Medium.ttf
        assets/fonts/Quicksand_Regular.ttf)

# ------------------------------------------------------------------------------
# Plugin
# ------------------------------------------------------------------------------
set(SMALLSTONE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SMALLSTONE_FORMATS AU)
endif()

juce_add_plugin(SmallStone
    COMPANY_NAME "oncTom"
    COMPANY_WEBSITE "https://github.com/oncTom"
    COMPANY_COPYRIGHT "Copyright (c) 2026 oncTom"
    BUNDLE_ID "com.onctom.smallstone"
    PLUGIN_MANUFACTURER_CODE OncT
    PLUGIN_CODE SmlS
    PRODUCT_NAME "SmallStone"
    PLUGIN_NAME "SmallStone"
    DESCRIPTION "A vintage four-stage OTA phaser inspired by the Small Stone."
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE "kAudioUnitType_Effect"
    VST3_CATEGORIES "Fx"
    FORMATS ${SMALLSTONE_FORMATS}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/assets/onctom_logo.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/assets/onctom_logo.png")

target_sources(SmallStone PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/dsp/SmallStonePhaser.cpp
    Source/gui/PedalLook.cpp
    Source/gui/PedalPanel.cpp
    Source/gui/VintageKnob.cpp
    Source/gui/ColourSwitch.cpp
    Source/gui/FootSwitch.cpp)

target_include_directories(SmallStone PRIVATE Source)

target_compile_definitions(SmallStone PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(SmallStone
    PRIVATE
        SmallStoneAssets
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ------------------------------------------------------------------------------
# Unit tests (DSP, no GUI)
# ------------------------------------------------------------------------------
if(SMALLSTONE_BUILD_TESTS)
    enable_testing()

    juce_add_console_app(SmallStoneTests PRODUCT_NAME "SmallStoneTests")

    target_sources(SmallStoneTests PRIVATE
        tests/PhaserTests.cpp
        Source/dsp/SmallStonePhaser.cpp)

    target_include_directories(SmallStoneTests PRIVATE Source)

    target_compile_definitions(SmallStoneTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1)

    target_link_libraries(SmallStoneTests
        PRIVATE
            juce::juce_audio_basics
            juce::juce_dsp
            juce::juce_events
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    add_test(NAME SmallStoneDsp COMMAND SmallStoneTests)
endif()

# ------------------------------------------------------------------------------
# Offline UI previewer: renders the editor to a PNG without a window manager.
# Useful for documentation screenshots and CI visual checks.
# ------------------------------------------------------------------------------
if(SMALLSTONE_BUILD_PREVIEW)
    juce_add_console_app(SmallStonePreview PRODUCT_NAME "SmallStonePreview")

    target_sources(SmallStonePreview PRIVATE
        tools/RenderPreview.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/dsp/SmallStonePhaser.cpp
        Source/gui/PedalLook.cpp
        Source/gui/PedalPanel.cpp
        Source/gui/VintageKnob.cpp
        Source/gui/ColourSwitch.cpp
        Source/gui/FootSwitch.cpp)

    target_include_directories(SmallStonePreview PRIVATE Source)

    target_compile_definitions(SmallStonePreview PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        SMALLSTONE_PREVIEW_APP=1)

    target_link_libraries(SmallStonePreview
        PRIVATE
            SmallStoneAssets
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
