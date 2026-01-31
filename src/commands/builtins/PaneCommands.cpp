#include "commands/builtins/Common.hpp"

namespace zacta {

void registerPaneCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "pane.split_vertical",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().splitVertical();
        return CommandResult::ok();
      },
      "Split pane vertically");

  registry.registerCommand(
      "pane.split_horizontal",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().splitHorizontal();
        return CommandResult::ok();
      },
      "Split pane horizontally");

  registry.registerCommand(
      "pane.close",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().closeCurrentPane();
        return CommandResult::ok();
      },
      "Close current pane");

  registry.registerCommand(
      "pane.focus_next",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().focusNext();
        return CommandResult::ok();
      },
      "Focus next pane");

  registry.registerCommand(
      "pane.focus_prev",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().focusPrev();
        return CommandResult::ok();
      },
      "Focus previous pane");
}

} // namespace zacta
