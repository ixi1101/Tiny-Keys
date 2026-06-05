set(TINY_KEYS_CORE_SOURCES
    src/Engine/EngineMode.cpp
    src/Engine/MidiInputSelection.cpp
    src/Engine/Panic.cpp
    src/Engine/TinyKeysEngine.cpp
    src/Engine/TransitionPlan.cpp
    src/Storage/AppSettings.cpp)

set(TINY_KEYS_APP_SOURCES
    src/App/LaunchAtLogin.cpp
    src/App/MenuBarController.mm
    src/App/PluginEditorWindow.cpp
    src/App/SettingsWindow.cpp
    src/App/TinyKeysApplication.cpp
    src/Main.cpp)

set(TINY_KEYS_TEST_SOURCES
    tests/TinyKeysTests.cpp)

set(TINY_KEYS_APP_ICON
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/TinyKeys_icon.png")

set(TINY_KEYS_INFO_PLIST
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist")
