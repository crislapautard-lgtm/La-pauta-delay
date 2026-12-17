cmake_minimum_required(VERSION 3.22)
project(LaPautaDelay VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime estatico: el plugin no pide instalar Visual C++
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LaPautaDelay
    PRODUCT_NAME "La Pauta Delay"
    COMPANY_NAME "La Pauta"
    PLUGIN_MANUFACTURER_CODE LaPa
    PLUGIN_CODE LpDl
    FORMATS VST3
    VST3_CATEGORIES Fx Delay)

target_sources(LaPautaDelay PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(LaPautaDelay PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(LaPautaDelay
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_warning_flags)

enable_testing()
add_executable(DelayTests tests/DelayTests.cpp)
add_test(NAME DelayTests COMMAND DelayTests)

option(SNAPSHOT "Compilar la herramienta que captura la interfaz" OFF)
if(SNAPSHOT)
    juce_add_console_app(Snapshot)
    target_sources(Snapshot PRIVATE tests/Snapshot.cpp
        Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(Snapshot PRIVATE juce::juce_audio_utils)
endif()
