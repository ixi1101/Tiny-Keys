cmake_minimum_required(VERSION 3.22)

project(TinyKeys VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0" CACHE STRING "Minimum macOS version" FORCE)

add_subdirectory(external/JUCE)
include(cmake/TinyKeysSources.cmake)

add_library(TinyKeysCore STATIC)

target_sources(TinyKeysCore
    PRIVATE
        ${TINY_KEYS_CORE_SOURCES})

target_include_directories(TinyKeysCore
    PUBLIC
        src)

target_compile_definitions(TinyKeysCore
    PUBLIC
        JUCE_PLUGINHOST_AU=0
        JUCE_PLUGINHOST_LADSPA=0
        JUCE_PLUGINHOST_LV2=0
        JUCE_PLUGINHOST_VST=0
        JUCE_PLUGINHOST_VST3=1
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_USE_CURL=0
        JUCE_WEB_BROWSER=0)

target_link_libraries(TinyKeysCore
    PUBLIC
        juce::juce_audio_utils
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

juce_add_gui_app(TinyKeys
    BUNDLE_ID com.tinykeys.TinyKeys
    COMPANY_NAME "Tiny Keys"
    ICON_BIG "${TINY_KEYS_APP_ICON}"
    PRODUCT_NAME "Tiny Keys")

set_target_properties(TinyKeys PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST "${TINY_KEYS_INFO_PLIST}")

target_sources(TinyKeys
    PRIVATE
        ${TINY_KEYS_APP_SOURCES})

target_compile_definitions(TinyKeys
    PRIVATE
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:TinyKeys,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:TinyKeys,JUCE_VERSION>")

target_link_libraries(TinyKeys
    PRIVATE
        TinyKeysCore)

juce_add_console_app(TinyKeysTests
    PRODUCT_NAME "Tiny Keys Tests")

target_sources(TinyKeysTests
    PRIVATE
        ${TINY_KEYS_TEST_SOURCES})

target_compile_definitions(TinyKeysTests
    PRIVATE
        JUCE_UNIT_TESTS=1)

target_link_libraries(TinyKeysTests
    PRIVATE
        TinyKeysCore)
