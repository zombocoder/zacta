#include "input/KeyParser.hpp"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace zacta {

std::optional<KeyEvent> KeyParser::parse(const std::string &keyChord) {
  if (keyChord.empty())
    return std::nullopt;

  KeyEvent event;
  event.mods = Modifier::None;

  // Split by '+' and process
  std::string remaining = keyChord;
  std::transform(remaining.begin(), remaining.end(), remaining.begin(),
                 ::tolower);

  while (true) {
    size_t pos = remaining.find('+');
    std::string part;

    if (pos != std::string::npos) {
      part = remaining.substr(0, pos);
      remaining = remaining.substr(pos + 1);
    } else {
      part = remaining;
      remaining.clear();
    }

    // Check for modifiers
    if (part == "ctrl" || part == "control") {
      event.mods = event.mods | Modifier::Ctrl;
    } else if (part == "alt" || part == "meta" || part == "opt" ||
               part == "option") {
      event.mods = event.mods | Modifier::Alt;
    } else if (part == "shift") {
      event.mods = event.mods | Modifier::Shift;
    } else {
      // This is the key itself
      if (part.length() == 1) {
        event.key = Key::Char;
        event.character = part;
      } else {
        event.key = parseKeyName(part);
        if (event.key == Key::None) {
          return std::nullopt;
        }
      }
      break; // Key found, done parsing
    }

    if (remaining.empty()) {
      // Modifiers only, no key
      return std::nullopt;
    }
  }

  return event;
}

std::string KeyParser::format(const KeyEvent &event) {
  return event.toString();
}

bool KeyParser::matches(const KeyEvent &event, const std::string &keyChord) {
  auto parsed = parse(keyChord);
  if (!parsed)
    return false;

  // Compare key and modifiers
  if (parsed->key != event.key)
    return false;
  if (parsed->mods != event.mods)
    return false;

  // For character keys, compare the character (case-insensitive for ASCII)
  if (event.key == Key::Char) {
    // Compare strings - for single-byte ASCII, do case-insensitive comparison
    if (parsed->character.size() == 1 && event.character.size() == 1) {
      int a = std::tolower(
          static_cast<int>(static_cast<unsigned char>(parsed->character[0])));
      int b = std::tolower(
          static_cast<int>(static_cast<unsigned char>(event.character[0])));
      if (a != b)
        return false;
    } else {
      // Multi-byte UTF-8 or different sizes - exact match only
      if (parsed->character != event.character)
        return false;
    }
  }

  return true;
}

Key KeyParser::parseKeyName(const std::string &name) {
  if (name == "escape" || name == "esc")
    return Key::Escape;
  if (name == "enter" || name == "return")
    return Key::Enter;
  if (name == "tab")
    return Key::Tab;
  if (name == "backspace" || name == "bs")
    return Key::Backspace;
  if (name == "delete" || name == "del")
    return Key::Delete;
  if (name == "insert" || name == "ins")
    return Key::Insert;
  if (name == "up")
    return Key::Up;
  if (name == "down")
    return Key::Down;
  if (name == "left")
    return Key::Left;
  if (name == "right")
    return Key::Right;
  if (name == "home")
    return Key::Home;
  if (name == "end")
    return Key::End;
  if (name == "pageup" || name == "pgup")
    return Key::PageUp;
  if (name == "pagedown" || name == "pgdn")
    return Key::PageDown;
  if (name == "space") {
    return Key::Char;
  } // Special case
  if (name == "f1")
    return Key::F1;
  if (name == "f2")
    return Key::F2;
  if (name == "f3")
    return Key::F3;
  if (name == "f4")
    return Key::F4;
  if (name == "f5")
    return Key::F5;
  if (name == "f6")
    return Key::F6;
  if (name == "f7")
    return Key::F7;
  if (name == "f8")
    return Key::F8;
  if (name == "f9")
    return Key::F9;
  if (name == "f10")
    return Key::F10;
  if (name == "f11")
    return Key::F11;
  if (name == "f12")
    return Key::F12;

  return Key::None;
}

std::string KeyParser::keyToString(Key key) {
  switch (key) {
  case Key::Escape:
    return "escape";
  case Key::Enter:
    return "enter";
  case Key::Tab:
    return "tab";
  case Key::Backspace:
    return "backspace";
  case Key::Delete:
    return "delete";
  case Key::Insert:
    return "insert";
  case Key::Up:
    return "up";
  case Key::Down:
    return "down";
  case Key::Left:
    return "left";
  case Key::Right:
    return "right";
  case Key::Home:
    return "home";
  case Key::End:
    return "end";
  case Key::PageUp:
    return "pageup";
  case Key::PageDown:
    return "pagedown";
  case Key::F1:
    return "f1";
  case Key::F2:
    return "f2";
  case Key::F3:
    return "f3";
  case Key::F4:
    return "f4";
  case Key::F5:
    return "f5";
  case Key::F6:
    return "f6";
  case Key::F7:
    return "f7";
  case Key::F8:
    return "f8";
  case Key::F9:
    return "f9";
  case Key::F10:
    return "f10";
  case Key::F11:
    return "f11";
  case Key::F12:
    return "f12";
  default:
    return "unknown";
  }
}

} // namespace zacta
