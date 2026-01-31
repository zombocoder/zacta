#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace zacta {

enum class Key {
  None,

  // Printable characters are stored as their char value
  Char,

  // Special keys
  Escape,
  Enter,
  Tab,
  Backspace,
  Delete,
  Insert,

  // Navigation
  Up,
  Down,
  Left,
  Right,
  Home,
  End,
  PageUp,
  PageDown,

  // Function keys
  F1,
  F2,
  F3,
  F4,
  F5,
  F6,
  F7,
  F8,
  F9,
  F10,
  F11,
  F12,
};

enum class Modifier : uint8_t {
  None = 0,
  Ctrl = 1 << 0,
  Alt = 1 << 1,
  Shift = 1 << 2,
};

inline Modifier operator|(Modifier a, Modifier b) {
  return static_cast<Modifier>(static_cast<uint8_t>(a) |
                               static_cast<uint8_t>(b));
}

inline Modifier operator&(Modifier a, Modifier b) {
  return static_cast<Modifier>(static_cast<uint8_t>(a) &
                               static_cast<uint8_t>(b));
}

inline bool hasModifier(Modifier mods, Modifier check) {
  return (static_cast<uint8_t>(mods) & static_cast<uint8_t>(check)) != 0;
}

struct KeyEvent {
  Key key{Key::None};
  Modifier mods{Modifier::None};
  std::string character; // For Key::Char - holds UTF-8 encoded character

  bool isChar() const { return key == Key::Char; }
  bool isPrintable() const { return key == Key::Char && !character.empty(); }

  std::string toString() const;
};

struct ResizeEvent {
  int width;
  int height;
};

struct InputEvent {
  enum class Type { Key, Resize, None };

  Type type{Type::None};
  KeyEvent key;
  ResizeEvent resize;

  static InputEvent keyEvent(const KeyEvent &k) {
    InputEvent e;
    e.type = Type::Key;
    e.key = k;
    return e;
  }

  static InputEvent resizeEvent(int w, int h) {
    InputEvent e;
    e.type = Type::Resize;
    e.resize = {w, h};
    return e;
  }
};

class InputReader {
public:
  InputReader();
  ~InputReader();

  InputReader(const InputReader &) = delete;
  InputReader &operator=(const InputReader &) = delete;

  void initialize();
  void restore();

  std::optional<InputEvent> readEvent();
  std::optional<InputEvent> readEventWithTimeout(int timeoutMs);

private:
  KeyEvent parseEscapeSequence();
  KeyEvent parseKey(int c);

  bool initialized_{false};
};

} // namespace zacta
