#include "commands/builtins/Common.hpp"

namespace zacta {

void registerAppCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "app.quit",
      [](EditorApp &a, const CommandArgs &) {
        a.requestQuit();
        return CommandResult::ok();
      },
      "Quit the editor");

  registry.registerCommand(
      "app.force_quit",
      [](EditorApp &a, const CommandArgs &) {
        a.quit();
        return CommandResult::ok();
      },
      "Force quit without saving");

  registry.registerCommand(
      "config.reload",
      [](EditorApp &a, const CommandArgs &) {
        a.loadConfig();
        return CommandResult::ok("Configuration reloaded");
      },
      "Reload configuration from Lua files");
}

} // namespace zacta
