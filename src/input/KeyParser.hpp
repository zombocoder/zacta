#pragma once

#include "input/InputReader.hpp"
#include <optional>
#include <string>

namespace zacta {

// Parses key chord strings like "ctrl+s", "alt+shift+p", "f1"
class KeyParser {
public:
  // Parse a key chord string into a KeyEvent
  static std::optional<KeyEvent> parse(const std::string &keyChord);

  // Format a KeyEvent back to string
  static std::string format(const KeyEvent &event);

  // Check if a KeyEvent matches a key chord string
  static bool matches(const KeyEvent &event, const std::string &keyChord);

private:
  static Key parseKeyName(const std::string &name);
  static std::string keyToString(Key key);
};

} // namespace zacta
