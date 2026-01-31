#include "commands/builtins/Common.hpp"

namespace zacta {

void registerTabCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "tab.new",
      [](EditorApp &a, const CommandArgs &) {
        a.workspace().createTab();
        return CommandResult::ok("New tab created");
      },
      "Create a new tab");

  registry.registerCommand(
      "tab.close",
      [](EditorApp &a, const CommandArgs &) {
        auto &tab = a.workspace().currentTab();

        // Check if any buffer in this tab has unsaved changes
        bool hasUnsaved = false;
        for (const auto &buffer : tab.buffers) {
          if (buffer && buffer->isDirty()) {
            hasUnsaved = true;
            break;
          }
        }

        if (hasUnsaved) {
          // Show confirmation dialog
          size_t tabId = tab.id;
          a.layout().showConfirmModal(
              "You have unsaved changes. Save before closing?",
              [&a, tabId](Layout::ConfirmResult result) {
                if (result == Layout::ConfirmResult::Save) {
                  // Save all dirty buffers in the tab
                  for (auto &t :
                       const_cast<std::vector<Tab> &>(a.workspace().tabs())) {
                    if (t.id == tabId) {
                      for (auto &buffer : t.buffers) {
                        if (buffer && buffer->isDirty()) {
                          buffer->save();
                        }
                      }
                      break;
                    }
                  }
                  a.workspace().closeTab(tabId);
                } else if (result == Layout::ConfirmResult::DontSave) {
                  a.workspace().closeTab(tabId);
                }
                // Cancel: do nothing
              });
          return CommandResult::ok();
        }

        a.workspace().closeTab(tab.id);
        return CommandResult::ok();
      },
      "Close current tab");

  registry.registerCommand(
      "tab.force_close",
      [](EditorApp &a, const CommandArgs &) {
        auto &tab = a.workspace().currentTab();
        a.workspace().closeTab(tab.id);
        return CommandResult::ok();
      },
      "Close current tab without saving");

  registry.registerCommand(
      "tab.next",
      [](EditorApp &a, const CommandArgs &) {
        a.workspace().nextTab();
        return CommandResult::ok();
      },
      "Switch to next tab");

  registry.registerCommand(
      "tab.prev",
      [](EditorApp &a, const CommandArgs &) {
        a.workspace().prevTab();
        return CommandResult::ok();
      },
      "Switch to previous tab");
}

} // namespace zacta
