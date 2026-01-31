#include "commands/builtins/Common.hpp"

namespace zacta {

void registerEditCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "edit.insert_text",
      [](EditorApp &a, const CommandArgs &args) {
        auto buffer = a.workspace().currentBuffer();
        if (!buffer)
          return CommandResult::error("No buffer");

        std::string text = args.get("text");
        if (!text.empty()) {
          buffer->insertText(text);
        }
        return CommandResult::ok();
      },
      "Insert text at cursor");

  registry.registerCommand(
      "edit.backspace",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          if (buffer->hasSelection()) {
            buffer->deleteSelection();
          } else {
            buffer->backspace();
          }
        }
        return CommandResult::ok();
      },
      "Delete character before cursor or selection");

  registry.registerCommand(
      "edit.delete",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer) {
          if (buffer->hasSelection()) {
            buffer->deleteSelection();
          } else {
            buffer->deleteForward();
          }
        }
        return CommandResult::ok();
      },
      "Delete character at cursor or selection");

  registry.registerCommand(
      "edit.newline",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer)
          buffer->insertNewline();
        return CommandResult::ok();
      },
      "Insert newline");

  registry.registerCommand(
      "edit.insert_tab",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (!buffer)
          return CommandResult::ok();

        if (buffer->hasSelection()) {
          int startLine, startCol, endLine, endCol;
          buffer->getSelectionBounds(startLine, startCol, endLine, endCol);
          buffer->indentLines(startLine, endLine);
        } else {
          buffer->insertText("    ");
        }
        return CommandResult::ok();
      },
      "Insert tab/indent selection");

  registry.registerCommand(
      "edit.outdent",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (!buffer)
          return CommandResult::ok();

        if (buffer->hasSelection()) {
          int startLine, startCol, endLine, endCol;
          buffer->getSelectionBounds(startLine, startCol, endLine, endCol);
          buffer->outdentLines(startLine, endLine);
        } else {
          buffer->outdentLines(buffer->cursorLine(), buffer->cursorLine());
        }
        return CommandResult::ok();
      },
      "Remove indentation");

  registry.registerCommand(
      "edit.undo",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer)
          buffer->undo();
        return CommandResult::ok();
      },
      "Undo last edit");

  registry.registerCommand(
      "edit.redo",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer)
          buffer->redo();
        return CommandResult::ok();
      },
      "Redo last undone edit");

  registry.registerCommand(
      "edit.copy",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer && buffer->hasSelection()) {
          clipboard() = buffer->selectedText();
        }
        return CommandResult::ok();
      },
      "Copy selected text");

  registry.registerCommand(
      "edit.cut",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer && buffer->hasSelection()) {
          clipboard() = buffer->selectedText();
          buffer->deleteSelection();
        }
        return CommandResult::ok();
      },
      "Cut selected text");

  registry.registerCommand(
      "edit.paste",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (buffer && !clipboard().empty()) {
          if (buffer->hasSelection()) {
            buffer->deleteSelection();
          }
          buffer->insertText(clipboard());
        }
        return CommandResult::ok();
      },
      "Paste clipboard content");
}

} // namespace zacta
