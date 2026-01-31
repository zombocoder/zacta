#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace zacta {

class EditorApp;

struct CommandArgs {
  std::unordered_map<std::string, std::string> values;

  std::string get(const std::string &key,
                  const std::string &defaultValue = "") const {
    auto it = values.find(key);
    return it != values.end() ? it->second : defaultValue;
  }

  bool has(const std::string &key) const {
    return values.find(key) != values.end();
  }

  int getInt(const std::string &key, int defaultValue = 0) const {
    auto it = values.find(key);
    if (it != values.end()) {
      try {
        return std::stoi(it->second);
      } catch (...) {
      }
    }
    return defaultValue;
  }
};

struct CommandResult {
  bool success{true};
  std::string message;

  static CommandResult ok(const std::string &msg = "") { return {true, msg}; }

  static CommandResult error(const std::string &msg) { return {false, msg}; }
};

struct CommandInvocation;

using CommandHandler =
    std::function<CommandResult(EditorApp &, const CommandArgs &)>;

struct CommandDef {
  std::string name;
  std::string description;
  CommandHandler handler;
  std::vector<std::string> aliases;
};

class CommandRegistry {
public:
  CommandRegistry();
  ~CommandRegistry();

  // Register a command
  void registerCommand(const std::string &name, CommandHandler handler,
                       const std::string &description = "");

  // Register an alias
  void registerAlias(const std::string &alias, const std::string &command);

  // Execute a command by name
  CommandResult execute(const std::string &name, const CommandArgs &args = {});
  CommandResult execute(const CommandInvocation &invocation);

  // Check if command exists
  bool hasCommand(const std::string &name) const;

  // Get command definition
  const CommandDef *getCommand(const std::string &name) const;

  // List all commands
  std::vector<std::string> listCommands() const;

  // Register built-in commands
  void registerBuiltins(EditorApp &app);

private:
  std::string resolveAlias(const std::string &name) const;

  std::unordered_map<std::string, CommandDef> commands_;
  std::unordered_map<std::string, std::string> aliases_;
  EditorApp *app_{nullptr};
};

} // namespace zacta
