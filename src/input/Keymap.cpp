#include "input/Keymap.hpp"
#include "input/KeyParser.hpp"

namespace zacta {

Keymap::Keymap() { loadDefaults(); }

Keymap::~Keymap() = default;

void Keymap::bind(const std::string &keyChord, const std::string &command,
                  Context context,
                  const std::unordered_map<std::string, std::string> &args) {
  // Remove existing binding for same key+context
  unbind(keyChord, context);

  KeyBinding binding;
  binding.keyChord = keyChord;
  binding.command = command;
  binding.context = context;
  binding.args = args;
  binding.priority = (context == Context::Global)
                         ? 0
                         : 1; // Context-specific has higher priority

  bindings_.push_back(binding);
}

void Keymap::unbind(const std::string &keyChord, Context context) {
  bindings_.erase(std::remove_if(bindings_.begin(), bindings_.end(),
                                 [&](const KeyBinding &b) {
                                   return b.keyChord == keyChord &&
                                          b.context == context;
                                 }),
                  bindings_.end());
}

void Keymap::clear() { bindings_.clear(); }

std::optional<CommandInvocation> Keymap::resolve(const KeyEvent &event,
                                                 Context context) const {
  const KeyBinding *bestMatch = nullptr;
  int bestPriority = -1;

  for (const auto &binding : bindings_) {
    // Check if context matches (Global matches everything)
    if (binding.context != Context::Global && binding.context != context) {
      continue;
    }

    // Check if key matches
    if (!KeyParser::matches(event, binding.keyChord)) {
      continue;
    }

    // Check priority (context-specific wins over global)
    int effectivePriority = binding.priority;
    if (binding.context == context && context != Context::Global) {
      effectivePriority += 10; // Exact context match bonus
    }

    if (effectivePriority > bestPriority) {
      bestPriority = effectivePriority;
      bestMatch = &binding;
    }
  }

  if (bestMatch) {
    CommandInvocation inv;
    inv.name = bestMatch->command;
    inv.args = bestMatch->args;
    return inv;
  }

  return std::nullopt;
}

void Keymap::loadDefaults() {
  // Help
  bind("f1", "help.keybindings");

  // Command palette (F2 works universally in all terminals)
  bind("f2", "command_palette.show");

  // Tab switcher
  bind("ctrl+p", "tab_switcher.show");

  // Go to line
  bind("ctrl+g", "goto_line.show");

  // Search
  bind("ctrl+f", "search.show");
  bind("f3", "global_search.show");

  // Application
  bind("ctrl+q", "app.quit");

  // File operations
  bind("ctrl+s", "file.save");
  bind("ctrl+shift+s", "file.save_as");
  bind("ctrl+o", "file.open");
  bind("ctrl+n", "file.new");

  // Tabs
  bind("ctrl+t", "tab.new");
  bind("ctrl+w", "tab.close");
  bind("ctrl+tab", "tab.next");
  bind("ctrl+shift+tab", "tab.prev");
  // Alternative tab switching (ctrl+tab often intercepted by terminal)
  bind("ctrl+pagedown", "tab.next");
  bind("ctrl+pageup", "tab.prev");
  bind("alt+]", "tab.next");
  bind("alt+[", "tab.prev");

  // Panes
  bind("ctrl+\\", "pane.split_vertical");
  bind("ctrl+-", "pane.split_horizontal");
  bind("ctrl+shift+w", "pane.close");
  bind("ctrl+alt+right", "pane.focus_next");
  bind("ctrl+alt+left", "pane.focus_prev");

  // Explorer
  bind("ctrl+b", "explorer.toggle");
  bind("ctrl+e", "explorer.focus");
  bind("escape", "editor.focus", Context::Explorer);

  // Explorer navigation (when explorer is focused)
  bind("up", "explorer.up", Context::Explorer);
  bind("down", "explorer.down", Context::Explorer);
  bind("enter", "explorer.open", Context::Explorer);
  bind("left", "explorer.collapse", Context::Explorer);
  bind("right", "explorer.expand", Context::Explorer);
  bind("space", "explorer.toggle_expand", Context::Explorer);

  // Explorer file operations (when explorer is focused)
  bind("n", "explorer.new_file", Context::Explorer);
  bind("shift+n", "explorer.new_folder", Context::Explorer);
  bind("r", "explorer.rename", Context::Explorer);
  bind("shift+r", "explorer.refresh", Context::Explorer);
  bind("f2", "explorer.rename", Context::Explorer);
  bind("d", "explorer.delete", Context::Explorer);
  bind("t", "explorer.open_in_tab", Context::Explorer);

  // Navigation (editor context)
  bind("up", "cursor.up", Context::Editor);
  bind("down", "cursor.down", Context::Editor);
  bind("left", "cursor.left", Context::Editor);
  bind("right", "cursor.right", Context::Editor);
  bind("home", "cursor.line_start", Context::Editor);
  bind("end", "cursor.line_end", Context::Editor);
  bind("ctrl+home", "cursor.file_start", Context::Editor);
  bind("ctrl+end", "cursor.file_end", Context::Editor);
  bind("pageup", "cursor.page_up", Context::Editor);
  bind("pagedown", "cursor.page_down", Context::Editor);
  bind("ctrl+left", "cursor.word_left", Context::Editor);
  bind("ctrl+right", "cursor.word_right", Context::Editor);

  // Selection (editor context)
  bind("shift+up", "selection.up", Context::Editor);
  bind("shift+down", "selection.down", Context::Editor);
  bind("shift+left", "selection.left", Context::Editor);
  bind("shift+right", "selection.right", Context::Editor);
  bind("shift+home", "selection.line_start", Context::Editor);
  bind("shift+end", "selection.line_end", Context::Editor);
  bind("ctrl+shift+left", "selection.word_left", Context::Editor);
  bind("ctrl+shift+right", "selection.word_right", Context::Editor);
  bind("ctrl+a", "selection.all", Context::Editor);

  // Editing (editor context)
  bind("backspace", "edit.backspace", Context::Editor);
  bind("delete", "edit.delete", Context::Editor);
  bind("enter", "edit.newline", Context::Editor);
  bind("tab", "edit.insert_tab", Context::Editor);
  bind("shift+tab", "edit.outdent", Context::Editor);
  bind("ctrl+z", "edit.undo", Context::Editor);
  bind("ctrl+y", "edit.redo", Context::Editor);
  bind("ctrl+shift+z", "edit.redo", Context::Editor);

  // Clipboard (editor context)
  bind("ctrl+c", "edit.copy", Context::Editor);
  bind("ctrl+x", "edit.cut", Context::Editor);
  bind("ctrl+v", "edit.paste", Context::Editor);
}

} // namespace zacta
