#include "commands/builtins/Common.hpp"

namespace zacta {

void registerExplorerCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "explorer.toggle",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().toggleExplorer();
        return CommandResult::ok();
      },
      "Toggle file explorer");

  registry.registerCommand(
      "explorer.focus",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().focusExplorer();
        return CommandResult::ok();
      },
      "Focus file explorer");

  registry.registerCommand(
      "editor.focus",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().focusEditor();
        return CommandResult::ok();
      },
      "Focus editor");

  registry.registerCommand(
      "focus.toggle",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().toggleFocus();
        return CommandResult::ok();
      },
      "Toggle focus between explorer and editor");

  registry.registerCommand(
      "explorer.up",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().explorerUp();
        return CommandResult::ok();
      },
      "Move up in explorer");

  registry.registerCommand(
      "explorer.down",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().explorerDown();
        return CommandResult::ok();
      },
      "Move down in explorer");

  registry.registerCommand(
      "explorer.open",
      [](EditorApp &a, const CommandArgs &) {
        std::string path = a.layout().explorerSelect(a.workspace());
        if (!path.empty()) {
          a.workspace().openFile(path);
          a.layout().focusEditor();
        }
        return CommandResult::ok();
      },
      "Open selected file in explorer");

  registry.registerCommand(
      "explorer.open_in_tab",
      [](EditorApp &a, const CommandArgs &) {
        std::string path = a.layout().explorerSelectedPath();
        if (path.empty() || a.layout().explorerSelectedIsDirectory()) {
          return CommandResult::ok();
        }
        a.workspace().createTab();
        a.workspace().openFile(path);
        a.layout().focusEditor();
        return CommandResult::ok();
      },
      "Open selected file in a new tab");

  registry.registerCommand(
      "explorer.expand",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().explorerExpand(a.workspace());
        return CommandResult::ok();
      },
      "Expand folder in explorer");

  registry.registerCommand(
      "explorer.collapse",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().explorerCollapse(a.workspace());
        return CommandResult::ok();
      },
      "Collapse folder in explorer");

  registry.registerCommand(
      "explorer.toggle_expand",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().explorerToggleExpand(a.workspace());
        return CommandResult::ok();
      },
      "Toggle folder expansion in explorer");

  registry.registerCommand(
      "explorer.new_file",
      [](EditorApp &a, const CommandArgs &) {
        std::string selectedPath = a.layout().explorerSelectedPath();
        std::filesystem::path basePath;

        if (selectedPath.empty()) {
          auto root = a.workspace().rootPath();
          if (!root)
            return CommandResult::error("No workspace open");
          basePath = *root;
        } else if (a.layout().explorerSelectedIsDirectory()) {
          basePath = selectedPath;
        } else {
          basePath = std::filesystem::path(selectedPath).parent_path();
        }

        a.layout().showInputPrompt("New File", "Name: ", "",
                                   [&a, basePath](const std::string &name) {
                                     if (name.empty())
                                       return;
                                     auto newPath = basePath / name;
                                     if (a.workspace().createFile(newPath)) {
                                       a.workspace().openFile(newPath.string());
                                       a.layout().focusEditor();
                                     } else {
                                       a.showError("Failed to create file");
                                     }
                                   });
        return CommandResult::ok();
      },
      "Create a new file");

  registry.registerCommand(
      "explorer.new_folder",
      [](EditorApp &a, const CommandArgs &) {
        std::string selectedPath = a.layout().explorerSelectedPath();
        std::filesystem::path basePath;

        if (selectedPath.empty()) {
          auto root = a.workspace().rootPath();
          if (!root)
            return CommandResult::error("No workspace open");
          basePath = *root;
        } else if (a.layout().explorerSelectedIsDirectory()) {
          basePath = selectedPath;
        } else {
          basePath = std::filesystem::path(selectedPath).parent_path();
        }

        a.layout().showInputPrompt("New Folder", "Name: ", "",
                                   [&a, basePath](const std::string &name) {
                                     if (name.empty())
                                       return;
                                     auto newPath = basePath / name;
                                     if (!a.workspace().createFolder(newPath)) {
                                       a.showError("Failed to create folder");
                                     }
                                   });
        return CommandResult::ok();
      },
      "Create a new folder");

  registry.registerCommand(
      "explorer.rename",
      [](EditorApp &a, const CommandArgs &) {
        std::string selectedPath = a.layout().explorerSelectedPath();
        if (selectedPath.empty()) {
          return CommandResult::error("No file selected");
        }

        std::filesystem::path path(selectedPath);
        std::string currentName = path.filename().string();

        a.layout().showInputPrompt(
            "Rename", "New name: ", currentName,
            [&a, path](const std::string &newName) {
              if (newName.empty())
                return;
              auto newPath = path.parent_path() / newName;
              if (!a.workspace().renameNode(path, newPath)) {
                a.showError("Failed to rename");
              }
            });
        return CommandResult::ok();
      },
      "Rename selected file or folder");

  registry.registerCommand(
      "explorer.delete",
      [](EditorApp &a, const CommandArgs &) {
        std::string selectedPath = a.layout().explorerSelectedPath();
        if (selectedPath.empty()) {
          return CommandResult::error("No file selected");
        }

        std::filesystem::path path(selectedPath);
        std::string name = path.filename().string();

        a.layout().showInputPrompt("Delete",
                                   "Type 'yes' to delete " + name + ": ", "",
                                   [&a, path](const std::string &confirm) {
                                     if (confirm == "yes") {
                                       if (!a.workspace().deleteNode(path)) {
                                         a.showError("Failed to delete");
                                       }
                                     }
                                   });
        return CommandResult::ok();
      },
      "Delete selected file or folder");

  registry.registerCommand(
      "explorer.refresh",
      [](EditorApp &a, const CommandArgs &) {
        a.workspace().refreshFileTree();
        a.showMessage("File tree refreshed");
        return CommandResult::ok();
      },
      "Refresh the file tree");
}

} // namespace zacta
