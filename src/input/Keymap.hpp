#pragma once

#include "input/InputReader.hpp"
#include "ui/Layout.hpp"
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace zacta {

struct CommandInvocation {
  std::string name;
  std::unordered_map<std::string, std::string> args;
};

struct KeyBinding {
  std::string keyChord;
  std::string command;
  Context context{Context::Global};
  std::unordered_map<std::string, std::string> args;
  int priority{0}; // Higher priority wins
};

class Keymap {
public:
  Keymap();
  ~Keymap();

  // Add a binding
  void bind(const std::string &keyChord, const std::string &command,
            Context context = Context::Global,
            const std::unordered_map<std::string, std::string> &args = {});

  // Remove a binding
  void unbind(const std::string &keyChord, Context context = Context::Global);

  // Clear all bindings
  void clear();

  // Resolve a key event to a command
  std::optional<CommandInvocation> resolve(const KeyEvent &event,
                                           Context context) const;

  // Get all bindings
  const std::vector<KeyBinding> &bindings() const { return bindings_; }

  // Default bindings
  void loadDefaults();

private:
  std::vector<KeyBinding> bindings_;
};

} // namespace zacta
