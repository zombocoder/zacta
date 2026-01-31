cmake_minimum_required(VERSION 3.20)
project(zacta VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Werror=return-type
        -Wno-unused-parameter
    )
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-g -O0)
        add_compile_options(-fsanitize=address,undefined)
        add_link_options(-fsanitize=address,undefined)
    else()
        add_compile_options(-O2)
    endif()
endif()

# Find Lua
find_package(PkgConfig REQUIRED)
pkg_check_modules(LUA QUIET lua5.4)
if(NOT LUA_FOUND)
    pkg_check_modules(LUA QUIET lua-5.4)
endif()
if(NOT LUA_FOUND)
    pkg_check_modules(LUA REQUIRED lua)
endif()

# Platform detection
if(APPLE)
    set(ZACTA_PLATFORM "macos")
elseif(UNIX)
    set(ZACTA_PLATFORM "linux")
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

message(STATUS "Building for platform: ${ZACTA_PLATFORM}")

# Source files
set(ZACTA_SOURCES
    # App core
    src/app/EditorApp.cpp
    src/app/Workspace.cpp
    src/app/BufferManager.cpp
    src/app/TabManager.cpp
    src/app/FileManager.cpp

    # UI layer
    src/ui/Renderer.cpp
    src/ui/ScreenBuffer.cpp
    src/ui/Layout.cpp
    src/ui/Views/EditorView.cpp
    src/ui/Views/ExplorerView.cpp
    src/ui/Views/StatusBarView.cpp
    src/ui/Views/TabBarView.cpp

    # Modals (replaced ModalView.cpp)
    src/ui/Modals/BaseModal.cpp
    src/ui/Modals/InputFieldMixin.cpp
    src/ui/Modals/ModalStack.cpp
    src/ui/Modals/KeybindingsModal.cpp
    src/ui/Modals/CommandPaletteModal.cpp
    src/ui/Modals/GotoLineModal.cpp
    src/ui/Modals/InputPromptModal.cpp
    src/ui/Modals/TabSwitcherModal.cpp
    src/ui/Modals/SearchModal.cpp
    src/ui/Modals/GlobalSearchModal.cpp
    src/ui/Modals/ConfirmModal.cpp

    # Input system
    src/input/InputReader.cpp
    src/input/KeyParser.cpp
    src/input/Keymap.cpp

    # Command system
    src/commands/CommandRegistry.cpp
    src/commands/Builtins.cpp
    src/commands/builtins/AppCommands.cpp
    src/commands/builtins/FileCommands.cpp
    src/commands/builtins/TabCommands.cpp
    src/commands/builtins/PaneCommands.cpp
    src/commands/builtins/ExplorerCommands.cpp
    src/commands/builtins/CursorCommands.cpp
    src/commands/builtins/SelectionCommands.cpp
    src/commands/builtins/EditCommands.cpp
    src/commands/builtins/SearchCommands.cpp

    # Text engine
    src/text/Buffer.cpp
    src/text/Undo.cpp

    # Lua config
    src/lua/LuaEngine.cpp
    src/lua/ConfigLoader.cpp

    # Platform-specific
    src/platform/${ZACTA_PLATFORM}/Terminal.cpp
)

# Main executable
add_executable(zacta
    src/main.cpp
    ${ZACTA_SOURCES}
)

target_include_directories(zacta PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${LUA_INCLUDE_DIRS}
)

target_link_directories(zacta PRIVATE
    ${LUA_LIBRARY_DIRS}
)

target_link_libraries(zacta PRIVATE
    ${LUA_LIBRARIES}
)

# Install default config
install(DIRECTORY config/ DESTINATION share/zacta/config)
install(TARGETS zacta RUNTIME DESTINATION bin)

# Tests
option(BUILD_TESTS "Build tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
