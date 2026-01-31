#pragma once

namespace zacta {

class EditorApp;
class CommandRegistry;

// Register all built-in commands
void registerBuiltinCommands(EditorApp &app, CommandRegistry &registry);

// Individual command registrars (defined in src/commands/builtins/)
void registerAppCommands(EditorApp &app, CommandRegistry &registry);
void registerFileCommands(EditorApp &app, CommandRegistry &registry);
void registerTabCommands(EditorApp &app, CommandRegistry &registry);
void registerPaneCommands(EditorApp &app, CommandRegistry &registry);
void registerExplorerCommands(EditorApp &app, CommandRegistry &registry);
void registerCursorCommands(EditorApp &app, CommandRegistry &registry);
void registerSelectionCommands(EditorApp &app, CommandRegistry &registry);
void registerEditCommands(EditorApp &app, CommandRegistry &registry);
void registerSearchCommands(EditorApp &app, CommandRegistry &registry);

} // namespace zacta
