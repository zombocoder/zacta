#include "commands/builtins/Common.hpp"

namespace zacta {

void registerSelectionCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "selection.up",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->moveCursor(0, -1);
        }
        return CommandResult::ok();
      },
      "Extend selection up");

  registry.registerCommand(
      "selection.down",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->moveCursor(0, 1);
        }
        return CommandResult::ok();
      },
      "Extend selection down");

  registry.registerCommand(
      "selection.left",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->moveCursor(-1, 0);
        }
        return CommandResult::ok();
      },
      "Extend selection left");

  registry.registerCommand(
      "selection.right",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->moveCursor(1, 0);
        }
        return CommandResult::ok();
      },
      "Extend selection right");

  registry.registerCommand(
      "selection.line_start",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->setCursorCol(0);
        }
        return CommandResult::ok();
      },
      "Extend selection to start of line");

  registry.registerCommand(
      "selection.line_end",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->setCursorCol(
              static_cast<int>(buffer->currentLine().length()));
        }
        return CommandResult::ok();
      },
      "Extend selection to end of line");

  registry.registerCommand(
      "selection.word_left",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->moveWordLeft();
        }
        return CommandResult::ok();
      },
      "Extend selection to previous word");

  registry.registerCommand(
      "selection.word_right",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->startSelection();
          buffer->moveWordRight();
        }
        return CommandResult::ok();
      },
      "Extend selection to next word");

  registry.registerCommand(
      "selection.all",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->setCursorLine(0);
          buffer->setCursorCol(0);
          buffer->startSelection();
          buffer->setCursorLine(static_cast<int>(buffer->lineCount()) - 1);
          buffer->setCursorCol(
              static_cast<int>(buffer->currentLine().length()));
        }
        return CommandResult::ok();
      },
      "Select all text");

  registry.registerCommand(
      "selection.clear",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
        }
        return CommandResult::ok();
      },
      "Clear selection");
}

} // namespace zacta
