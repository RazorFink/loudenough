cmake_minimum_required(VERSION 3.22)
project(LoudEnough VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/JUCE)

juce_add_plugin(LoudEnough
	COMPANY_NAME "Matt Howe"
	BUNDLE_ID "com.mackhowser.LoudEnough"
	PLUGIN_MANUFACTURER_CODE Yrnm
	PLUGIN_CODE Lmtr
	FORMATS VST3 Standalone
	PRODUCT_NAME "LoudEnough"
	IS_SYNTH FALSE
	NEEDS_MIDI_INPUT FALSE
	NEEDS_MIDI_OUTPUT FALSE
	COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(LoudEnough PRIVATE
	Source/PluginProcessor.cpp
	Source/PluginEditor.cpp)

target_compile_definitions(LoudEnough PUBLIC
	JUCE_WEB_BROWSER=0
	JUCE_WEB_CURL=0
	JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(LoudEnough
	PRIVATE
		juce::juce_audio_utils
	PUBLIC
		juce::juce_recommended_config_flags
		juce::juce_recommended_warning_flags)


add_executable(KWeightingTest Tests/KWeightingTest.cpp)
add_executable(LoudnessMeterTest Tests/LoudnessMeterTest.cpp)
enable_testing()
add_test(NAME KWeightingTest COMMAND KWeightingTest)
add_test(NAME LoudnessMeterTest COMMAND LoudnessMeterTest)
