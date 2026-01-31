#include "commands/Builtins.hpp"
#include <string>

namespace zacta {

// Shared clipboard for copy/cut/paste operations
static std::string clipboardData;

std::string &clipboard() { return clipboardData; }

void registerBuiltinCommands(EditorApp &app, CommandRegistry &registry) {
  registerAppCommands(app, registry);
  registerFileCommands(app, registry);
  registerTabCommands(app, registry);
  registerPaneCommands(app, registry);
  registerExplorerCommands(app, registry);
  registerCursorCommands(app, registry);
  registerSelectionCommands(app, registry);
  registerEditCommands(app, registry);
  registerSearchCommands(app, registry);
}

} // namespace zacta
