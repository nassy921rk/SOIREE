cmake_minimum_required(VERSION 3.22)

project(Soiree VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ───────── JUCE 9.0.5 を取得する ─────────
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.5
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# ───────── プラグイン本体 ─────────
juce_add_plugin(Soiree
    COMPANY_NAME               "BedroomLab"
    PRODUCT_NAME               "SOIREE"
    PLUGIN_MANUFACTURER_CODE   Blab
    PLUGIN_CODE                Soir
    FORMATS                    VST3 Standalone
    IS_SYNTH                   TRUE
    NEEDS_MIDI_INPUT           TRUE
    NEEDS_MIDI_OUTPUT          TRUE
    IS_MIDI_EFFECT             FALSE
    VST3_CATEGORIES            Instrument Drum
    COPY_PLUGIN_AFTER_BUILD    FALSE)

# 画面の文字(SIL Open Font License)
juce_add_binary_data(SoireeAssets SOURCES
    Assets/Display.ttf
    Assets/DisplayItalic.ttf
    Assets/Sans.ttf
    Assets/SansMedium.ttf)

# 楽器の録音(CC0。Assets/samples/LICENSE.txt)
file(GLOB SOIREE_SAMPLES CONFIGURE_DEPENDS Assets/samples/*.pack)
juce_add_binary_data(SoireeSamples HEADER_NAME SampleData.h NAMESPACE SampleData SOURCES ${SOIREE_SAMPLES})

target_sources(Soiree PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/KitView.cpp)

target_compile_definitions(Soiree PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_MODAL_LOOPS_PERMITTED=0)

# Linux で試すときのスイッチ(Windows では使いません)
if(SOIREE_LINUX_MINIMAL)
    target_compile_definitions(Soiree PUBLIC
        JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0)
endif()

target_link_libraries(Soiree
    PRIVATE
        SoireeAssets
        SoireeSamples
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

target_compile_options(Soiree PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8 /fp:fast>)

# ───────── プラグイン全体の自動テスト(任意) ─────────
juce_add_console_app(SoireePluginTest)
target_sources(SoireePluginTest PRIVATE tests/plugin.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/KitView.cpp)
set_target_properties(SoireePluginTest PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_compile_definitions(SoireePluginTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=0)
if(SOIREE_LINUX_MINIMAL)
    target_compile_definitions(SoireePluginTest PRIVATE
        JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0)
endif()
target_link_libraries(SoireePluginTest PRIVATE SoireeAssets SoireeSamples juce::juce_audio_utils juce::juce_recommended_config_flags)
target_compile_options(SoireePluginTest PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

# ───────── 音の自動テスト ─────────
juce_add_console_app(SoireeSoundTest)
target_sources(SoireeSoundTest PRIVATE tests/render.cpp)
set_target_properties(SoireeSoundTest PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_compile_definitions(SoireeSoundTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(SoireeSoundTest PRIVATE SoireeSamples juce::juce_audio_formats juce::juce_recommended_config_flags)
target_compile_options(SoireeSoundTest PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
