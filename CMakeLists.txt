cmake_minimum_required(VERSION 3.22)
project(SatEqCompL VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE se descarga automaticamente con una version fija (estable)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# Formatos: siempre VST3. AAX solo si existe AAX_SDK_PATH (etapa 7)
set(SEC_FORMATS VST3)
if(DEFINED ENV{AAX_SDK_PATH} OR DEFINED AAX_SDK_PATH)
    if(DEFINED ENV{AAX_SDK_PATH})
        set(AAX_SDK_PATH $ENV{AAX_SDK_PATH})
    endif()
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND SEC_FORMATS AAX)
    message(STATUS "AAX activado con SDK en: ${AAX_SDK_PATH}")
else()
    message(STATUS "AAX_SDK_PATH no definido: se compila solo VST3")
endif()

juce_add_plugin(SatEqCompL
    COMPANY_NAME "DMIND"
    COMPANY_WEBSITE "https://github.com/benjamingodoyy-beep/SatEqCompL"
    DESCRIPTION "EQ, Multiband Saturator, Limiter y Width"
    VST3_CATEGORIES Fx EQ Distortion
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Sqcl
    PLUGIN_CODE Sqc1
    FORMATS ${SEC_FORMATS}
    PRODUCT_NAME "SatEqCompL")

target_sources(SatEqCompL PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h)

juce_add_binary_data(SatEqCompLAssets SOURCES
    Assets/wood_left.png
    Assets/wood_right.png
    Assets/header_fill.png
    Assets/header_logo.png
    Assets/header_diamond.png
    Assets/knob.png
    Assets/led_on.png
    Assets/led_off.png
    Assets/slope_frame1.png
    Assets/slope_frame2.png
    Assets/slope_frame3.png
    Assets/slope_frame4.png
    Assets/fader_slot.png
    Assets/fader_cap.png
    Assets/scope_frame.png
    Assets/scope_grid.png
    Assets/width_ring.png
    Assets/width_knob.png
    Assets/bottom_bar.png)

target_compile_definitions(SatEqCompL PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SatEqCompL
    PRIVATE
        SatEqCompLAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
