#include "commands/builtins/Common.hpp"

namespace zacta {

void registerCursorCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "cursor.up",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveCursor(0, -1);
        }
        return CommandResult::ok();
      },
      "Move cursor up");

  registry.registerCommand(
      "cursor.down",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveCursor(0, 1);
        }
        return CommandResult::ok();
      },
      "Move cursor down");

  registry.registerCommand(
      "cursor.left",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveCursor(-1, 0);
        }
        return CommandResult::ok();
      },
      "Move cursor left");

  registry.registerCommand(
      "cursor.right",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveCursor(1, 0);
        }
        return CommandResult::ok();
      },
      "Move cursor right");

  registry.registerCommand(
      "cursor.line_start",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->setCursorCol(0);
        }
        return CommandResult::ok();
      },
      "Move cursor to start of line");

  registry.registerCommand(
      "cursor.line_end",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->setCursorCol(
              static_cast<int>(buffer->currentLine().length()));
        }
        return CommandResult::ok();
      },
      "Move cursor to end of line");

  registry.registerCommand(
      "cursor.file_start",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->setCursorLine(0);
          buffer->setCursorCol(0);
        }
        return CommandResult::ok();
      },
      "Move cursor to start of file");

  registry.registerCommand(
      "cursor.file_end",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->setCursorLine(static_cast<int>(buffer->lineCount()) - 1);
          buffer->setCursorCol(
              static_cast<int>(buffer->currentLine().length()));
        }
        return CommandResult::ok();
      },
      "Move cursor to end of file");

  registry.registerCommand(
      "cursor.page_up",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveCursor(0, -20);
        }
        return CommandResult::ok();
      },
      "Move cursor page up");

  registry.registerCommand(
      "cursor.page_down",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveCursor(0, 20);
        }
        return CommandResult::ok();
      },
      "Move cursor page down");

  registry.registerCommand(
      "cursor.word_left",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveWordLeft();
        }
        return CommandResult::ok();
      },
      "Move cursor to previous word");

  registry.registerCommand(
      "cursor.word_right",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          buffer->clearSelection();
          buffer->moveWordRight();
        }
        return CommandResult::ok();
      },
      "Move cursor to next word");
}

} // namespace zacta
