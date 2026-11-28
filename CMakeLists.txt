cmake_minimum_required(VERSION 3.22)
project(RpsVintageComp VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Opcional: para compilar tambem o formato VST2 (.dll), informe o caminho do VST2 SDK:
# cmake -B build -DVST2_SDK_PATH="C:/SDKs/VST_SDK/VST2_SDK"
set(VST2_SDK_PATH "" CACHE PATH "Caminho opcional para o Steinberg VST2 SDK")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

if(VST2_SDK_PATH AND EXISTS "${VST2_SDK_PATH}")
    juce_set_vst2_sdk_path("${VST2_SDK_PATH}")
    set(RPS_PLUGIN_FORMATS VST3 VST Standalone)
else()
    set(RPS_PLUGIN_FORMATS VST3 Standalone)
endif()

juce_add_plugin(RpsVintageComp
    COMPANY_NAME "RPS Audio"
    PLUGIN_MANUFACTURER_CODE RpsA
    PLUGIN_CODE Rvc1
    FORMATS ${RPS_PLUGIN_FORMATS}
    PRODUCT_NAME "RPS VINTAGE COMP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(RpsVintageComp
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
)

target_compile_definitions(RpsVintageComp
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=1
)

target_link_libraries(RpsVintageComp
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
