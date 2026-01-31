# Zacta Tests

# Find or fetch testing framework
include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.0
)
FetchContent_MakeAvailable(Catch2)

# Test sources (excluding main.cpp from main project)
set(TEST_SOURCES
    test_main.cpp
    test_buffer.cpp
    test_keyparser.cpp
    test_commands.cpp
)

# Create test executable
add_executable(zacta_tests ${TEST_SOURCES})

target_include_directories(zacta_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${LUA_INCLUDE_DIRS}
)

target_link_directories(zacta_tests PRIVATE
    ${LUA_LIBRARY_DIRS}
)

# Link test framework and project libraries
target_link_libraries(zacta_tests PRIVATE
    Catch2::Catch2WithMain
    ${LUA_LIBRARIES}
)

# Add sources from main project (excluding main.cpp)
target_sources(zacta_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/text/Buffer.cpp
    ${CMAKE_SOURCE_DIR}/src/text/Undo.cpp
    ${CMAKE_SOURCE_DIR}/src/input/KeyParser.cpp
    ${CMAKE_SOURCE_DIR}/src/input/InputReader.cpp
    ${CMAKE_SOURCE_DIR}/src/input/Keymap.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/CommandRegistry.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/Builtins.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/AppCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/FileCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/TabCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/PaneCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/ExplorerCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/CursorCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/SelectionCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/EditCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/commands/builtins/SearchCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/app/EditorApp.cpp
    ${CMAKE_SOURCE_DIR}/src/app/Workspace.cpp
    ${CMAKE_SOURCE_DIR}/src/app/BufferManager.cpp
    ${CMAKE_SOURCE_DIR}/src/app/TabManager.cpp
    ${CMAKE_SOURCE_DIR}/src/app/FileManager.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Renderer.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/ScreenBuffer.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Layout.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Views/EditorView.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Views/ExplorerView.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Views/StatusBarView.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Views/TabBarView.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/BaseModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/InputFieldMixin.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/ModalStack.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/KeybindingsModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/CommandPaletteModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/GotoLineModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/InputPromptModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/TabSwitcherModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/SearchModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/GlobalSearchModal.cpp
    ${CMAKE_SOURCE_DIR}/src/ui/Modals/ConfirmModal.cpp
    ${CMAKE_SOURCE_DIR}/src/lua/LuaEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/lua/ConfigLoader.cpp
    ${CMAKE_SOURCE_DIR}/src/platform/${ZACTA_PLATFORM}/Terminal.cpp
)

# Register tests with CTest
include(CTest)
include(Catch)
catch_discover_tests(zacta_tests)
