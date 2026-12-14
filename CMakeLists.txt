cmake_minimum_required(VERSION 3.22)

project(CapitalField VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CapitalField
    COMPANY_NAME "Dcrutch-tech"
    BUNDLE_ID "tech.dcrutch.capital-field"
    PLUGIN_MANUFACTURER_CODE Dcru
    PLUGIN_CODE Cfld
    PRODUCT_NAME "Capital Field"
    DESCRIPTION "Drum pattern reconstruction from audio samples"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3
)

juce_generate_juce_header(CapitalField)

target_sources(CapitalField PRIVATE
    Source/DrumPattern.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_features(CapitalField PRIVATE cxx_std_17)
target_compile_definitions(CapitalField PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)
target_link_libraries(CapitalField PRIVATE
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

include(CTest)
if(BUILD_TESTING)
    add_executable(DrumPatternTests
        Tests/DrumPatternTests.cpp
        Source/DrumPattern.cpp
    )
    target_compile_features(DrumPatternTests PRIVATE cxx_std_17)
    target_include_directories(DrumPatternTests PRIVATE Source)
    add_test(NAME DrumPatternTests COMMAND DrumPatternTests)
endif()
