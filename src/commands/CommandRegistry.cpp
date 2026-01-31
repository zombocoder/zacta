#include "commands/CommandRegistry.hpp"
#include "commands/Builtins.hpp"
#include "input/Keymap.hpp"

namespace zacta {

CommandRegistry::CommandRegistry() = default;
CommandRegistry::~CommandRegistry() = default;

void CommandRegistry::registerCommand(const std::string &name,
                                      CommandHandler handler,
                                      const std::string &description) {
  CommandDef def;
  def.name = name;
  def.description = description;
  def.handler = std::move(handler);
  commands_[name] = std::move(def);
}

void CommandRegistry::registerAlias(const std::string &alias,
                                    const std::string &command) {
  aliases_[alias] = command;
}

CommandResult CommandRegistry::execute(const std::string &name,
                                       const CommandArgs &args) {
  std::string resolvedName = resolveAlias(name);

  auto it = commands_.find(resolvedName);
  if (it == commands_.end()) {
    return CommandResult::error("Unknown command: " + name);
  }

  if (!app_) {
    return CommandResult::error("App not initialized");
  }

  try {
    return it->second.handler(*app_, args);
  } catch (const std::exception &e) {
    return CommandResult::error(std::string("Command failed: ") + e.what());
  }
}

CommandResult CommandRegistry::execute(const CommandInvocation &invocation) {
  CommandArgs args;
  args.values = invocation.args;
  return execute(invocation.name, args);
}

bool CommandRegistry::hasCommand(const std::string &name) const {
  std::string resolved = resolveAlias(name);
  return commands_.find(resolved) != commands_.end();
}

const CommandDef *CommandRegistry::getCommand(const std::string &name) const {
  std::string resolved = resolveAlias(name);
  auto it = commands_.find(resolved);
  return it != commands_.end() ? &it->second : nullptr;
}

std::vector<std::string> CommandRegistry::listCommands() const {
  std::vector<std::string> result;
  result.reserve(commands_.size());
  for (const auto &[name, _] : commands_) {
    result.push_back(name);
  }
  return result;
}

std::string CommandRegistry::resolveAlias(const std::string &name) const {
  auto it = aliases_.find(name);
  return it != aliases_.end() ? it->second : name;
}

void CommandRegistry::registerBuiltins(EditorApp &app) {
  app_ = &app;
  registerBuiltinCommands(app, *this);
}

} // namespace zacta
