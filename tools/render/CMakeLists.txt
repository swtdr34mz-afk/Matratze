# The panel as pictures and the window's checks, headless (Linux):
#   cmake -S tools/render -B build-render -G Ninja [-DMZ_JUCE_DIR=/path/to/JUCE] && cmake --build build-render
cmake_minimum_required(VERSION 3.22)
project(MZRender VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(MZ_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(MZ_JUCE_DIR)
    add_subdirectory(${MZ_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()
set(R ${CMAKE_CURRENT_SOURCE_DIR}/../..)
juce_add_binary_data(MZRenderData SOURCES
    ${R}/fonts/RobotoCond-Bold.ttf ${R}/fonts/RobotoCond-ExtraBold.ttf ${R}/fonts/Roboto-ExtraBold.ttf
    ${R}/fonts/RobotoSemiCond-Light.ttf ${R}/fonts/RobotoSemiCond-SemiBold.ttf ${R}/assets/plate.jpg ${R}/assets/logo.png ${R}/assets/swtdr34mz.png
    ${R}/common/toggle/toggle-chrome.png)
set(MZ_SRC ${R}/src/PluginProcessor.cpp ${R}/src/PluginEditor.cpp ${R}/src/Art.cpp
    ${R}/dsp/matratze.c ${R}/dsp/params.c ${R}/dsp/patch.c ${R}/dsp/presets.c)
set(MZ_DEFS
    JucePlugin_Name="MATRATZE" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0
    JUCE_MODAL_LOOPS_PERMITTED=0)
foreach(t mz_render mz_ui_test)
    juce_add_console_app(${t} PRODUCT_NAME "${t}")
    target_include_directories(${t} PRIVATE ${R}/dsp ${R}/src)
    target_compile_definitions(${t} PRIVATE ${MZ_DEFS})
    target_link_libraries(${t} PRIVATE MZRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)
endforeach()
target_sources(mz_render PRIVATE render.cpp ${MZ_SRC})
target_sources(mz_ui_test PRIVATE ui_test.cpp ${MZ_SRC})
