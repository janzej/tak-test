cmake_minimum_required(VERSION 3.22)

# Ta dva morata biti PRED project():
# - najstarejsi macOS, na katerem mora plugin teci (10.11 = El Capitan)
# - ena datoteka za Intel in Apple Silicon (universal binary)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.11" CACHE STRING "Najstarejsi podprti macOS")
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Intel + Apple Silicon")

project(TAKTest VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)          # C++17: C++20 pokvari plugine na macOS < 10.15
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Katero verzijo JUCE uporabimo (GitHub Actions zgradi obe: J8 in J7)
set(TAK_JUCE_TAG "8.0.14" CACHE STRING "JUCE git tag")
set(TAK_VARIANT  "J8"     CACHE STRING "Oznaka verzije (J8 ali J7)")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        ${TAK_JUCE_TAG}
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# Vsaka verzija dobi svojo kodo in ime, da sta lahko obe hkrati namesceni
if(TAK_VARIANT STREQUAL "J7")
    set(TAK_PLUGIN_CODE "Tk7t")
else()
    set(TAK_PLUGIN_CODE "Tk8t")
endif()
string(TOLOWER "${TAK_VARIANT}" TAK_VARIANT_LOWER)

juce_add_plugin(TAKTest
    COMPANY_NAME                "TAK Kolektiv"
    COMPANY_WEBSITE             "https://takkolektiv.com"
    BUNDLE_ID                   "com.takkolektiv.taktest.${TAK_VARIANT_LOWER}"
    PLUGIN_MANUFACTURER_CODE    Takk
    PLUGIN_CODE                 ${TAK_PLUGIN_CODE}
    PRODUCT_NAME                "TAK Test ${TAK_VARIANT}"
    FORMATS                     VST3 AU
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect)

target_sources(TAKTest PRIVATE Source/TAKTest.cpp)

target_compile_definitions(TAKTest PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(TAKTest
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
