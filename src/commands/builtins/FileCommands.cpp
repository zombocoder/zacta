#include "commands/builtins/Common.hpp"

namespace zacta {

void registerFileCommands(EditorApp &app, CommandRegistry &registry) {
  registry.registerCommand(
      "file.new",
      [](EditorApp &a, const CommandArgs &) {
        a.workspace().createBuffer();
        return CommandResult::ok("New file created");
      },
      "Create a new buffer");

  registry.registerCommand(
      "file.open",
      [](EditorApp &a, const CommandArgs &args) {
        std::string path = args.get("path");
        if (path.empty()) {
          return CommandResult::error("No path specified");
        }
        a.workspace().openFile(path);
        return CommandResult::ok("Opened: " + path);
      },
      "Open a file");

  registry.registerCommand(
      "file.save",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (!buffer) {
          return CommandResult::error("No buffer to save");
        }
        if (!buffer->hasFilePath()) {
          // Show input prompt to get file path with suggested filename
          std::string defaultPath = "untitled.txt";
          auto rootPath = a.workspace().rootPath();
          if (rootPath) {
            std::string root = rootPath->string();
            if (!root.empty() && root.back() != '/') {
              root += '/';
            }
            defaultPath = root + "untitled.txt";
          }

          a.layout().showInputPrompt(
              "Save As", "File path: ", defaultPath,
              [&a](const std::string &path) {
                if (path.empty())
                  return;
                // Check if path ends with / or is a directory
                if (path.back() == '/' || std::filesystem::is_directory(path)) {
                  a.showError("Please specify a file name, not a directory");
                  return;
                }
                auto buf = a.workspace().currentBuffer();
                if (buf && buf->saveAs(path)) {
                  a.showMessage("Saved: " + path);
                  a.workspace().refreshFileTree();
                } else {
                  a.showError("Failed to save file");
                }
              });
          return CommandResult::ok();
        }
        if (buffer->save()) {
          return CommandResult::ok("Saved: " + buffer->name());
        }
        return CommandResult::error("Failed to save file");
      },
      "Save current buffer");

  registry.registerCommand(
      "file.save_as",
      [](EditorApp &a, const CommandArgs &args) {
        std::string path = args.get("path");
        auto buffer = a.workspace().currentBuffer();
        if (!buffer) {
          return CommandResult::error("No buffer to save");
        }

        if (path.empty()) {
          // Show input prompt to get file path
          std::string defaultPath;
          if (buffer->hasFilePath()) {
            defaultPath = buffer->filePath().string();
          } else {
            defaultPath = "untitled.txt";
            auto rootPath = a.workspace().rootPath();
            if (rootPath) {
              std::string root = rootPath->string();
              if (!root.empty() && root.back() != '/') {
                root += '/';
              }
              defaultPath = root + "untitled.txt";
            }
          }

          a.layout().showInputPrompt(
              "Save As", "File path: ", defaultPath,
              [&a](const std::string &savePath) {
                if (savePath.empty())
                  return;
                // Check if path ends with / or is a directory
                if (savePath.back() == '/' ||
                    std::filesystem::is_directory(savePath)) {
                  a.showError("Please specify a file name, not a directory");
                  return;
                }
                auto buf = a.workspace().currentBuffer();
                if (buf && buf->saveAs(savePath)) {
                  a.showMessage("Saved: " + savePath);
                  a.workspace().refreshFileTree();
                } else {
                  a.showError("Failed to save file");
                }
              });
          return CommandResult::ok();
        }

        if (buffer->saveAs(path)) {
          a.workspace().refreshFileTree();
          return CommandResult::ok("Saved as: " + path);
        }
        return CommandResult::error("Failed to save file");
      },
      "Save current buffer to a new path");

  registry.registerCommand(
      "file.close",
      [](EditorApp &a, const CommandArgs &) {
        a.workspace().closeCurrentBuffer();
        return CommandResult::ok();
      },
      "Close current buffer");
}

} // namespace zacta
