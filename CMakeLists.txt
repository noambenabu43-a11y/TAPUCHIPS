cmake_minimum_required(VERSION 3.22)

project(TAPUCHIPS_DELAY_EFFECT VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)

set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.13
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TAPUCHIPS_DELAY_EFFECT
    COMPANY_NAME                "Tapuchips Audio"
    COMPANY_WEBSITE             "https://tapuchipsaudio.com"
    COMPANY_EMAIL               "support@tapuchipsaudio.com"
    BUNDLE_ID                   "com.tapuchipsaudio.tapuchipsdelayeffect"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Tpch
    PLUGIN_CODE                 Tc70
    FORMATS                     VST3
    PRODUCT_NAME                "TAPUCHIPS DELAY EFFECT"
    VST3_CATEGORIES             "Fx" "Delay"
)

target_sources(TAPUCHIPS_DELAY_EFFECT
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/TapuchipsDsp.h
        Source/TapuchipsLookAndFeel.h
        Source/TapuchipsLookAndFeel.cpp
)

target_include_directories(TAPUCHIPS_DELAY_EFFECT
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_features(TAPUCHIPS_DELAY_EFFECT
    PRIVATE
        cxx_std_20
)

target_compile_definitions(TAPUCHIPS_DELAY_EFFECT
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        NOMINMAX
        _USE_MATH_DEFINES
)

if(MSVC)
    target_compile_options(TAPUCHIPS_DELAY_EFFECT PRIVATE /bigobj /utf-8)
endif()

target_link_libraries(TAPUCHIPS_DELAY_EFFECT
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
