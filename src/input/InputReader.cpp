#include "input/InputReader.hpp"
#include "core/Config.hpp"
#include "core/Terminal.hpp"
#include "core/Utf8.hpp"
#include <cstring>
#include <signal.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

namespace zacta {

using namespace terminal;
using namespace config;

static struct termios originalTermios;
static bool termiosStored = false;

std::string KeyEvent::toString() const {
  std::string result;

  if (hasModifier(mods, Modifier::Ctrl))
    result += "ctrl+";
  if (hasModifier(mods, Modifier::Alt))
    result += "alt+";
  if (hasModifier(mods, Modifier::Shift))
    result += "shift+";

  switch (key) {
  case Key::Char:
    if (character.size() == 1) {
      char c = character[0];
      if (c >= 'a' && c <= 'z') {
        result += c;
      } else if (c >= 'A' && c <= 'Z') {
        result += static_cast<char>(c + 32); // lowercase
      } else {
        result += character;
      }
    } else {
      result += character; // Multi-byte UTF-8, use as-is
    }
    break;
  case Key::Escape:
    result += "escape";
    break;
  case Key::Enter:
    result += "enter";
    break;
  case Key::Tab:
    result += "tab";
    break;
  case Key::Backspace:
    result += "backspace";
    break;
  case Key::Delete:
    result += "delete";
    break;
  case Key::Up:
    result += "up";
    break;
  case Key::Down:
    result += "down";
    break;
  case Key::Left:
    result += "left";
    break;
  case Key::Right:
    result += "right";
    break;
  case Key::Home:
    result += "home";
    break;
  case Key::End:
    result += "end";
    break;
  case Key::PageUp:
    result += "pageup";
    break;
  case Key::PageDown:
    result += "pagedown";
    break;
  case Key::F1:
    result += "f1";
    break;
  case Key::F2:
    result += "f2";
    break;
  case Key::F3:
    result += "f3";
    break;
  case Key::F4:
    result += "f4";
    break;
  case Key::F5:
    result += "f5";
    break;
  case Key::F6:
    result += "f6";
    break;
  case Key::F7:
    result += "f7";
    break;
  case Key::F8:
    result += "f8";
    break;
  case Key::F9:
    result += "f9";
    break;
  case Key::F10:
    result += "f10";
    break;
  case Key::F11:
    result += "f11";
    break;
  case Key::F12:
    result += "f12";
    break;
  default:
    result += "unknown";
    break;
  }

  return result;
}

InputReader::InputReader() = default;

InputReader::~InputReader() { restore(); }

void InputReader::initialize() {
  if (initialized_)
    return;

  // Store original termios
  if (tcgetattr(STDIN_FILENO, &originalTermios) == 0) {
    termiosStored = true;
  }

  // Enable raw mode
  struct termios raw = originalTermios;
  raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
  raw.c_oflag &= ~(OPOST);
  raw.c_cflag |= (CS8);
  raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
  raw.c_cc[VMIN] = 0;
  raw.c_cc[VTIME] = 1; // 100ms timeout

  tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
  initialized_ = true;
}

void InputReader::restore() {
  if (!initialized_)
    return;

  if (termiosStored) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalTermios);
  }
  initialized_ = false;
}

std::optional<InputEvent> InputReader::readEvent() {
  return readEventWithTimeout(input::EVENT_TIMEOUT_MS);
}

std::optional<InputEvent> InputReader::readEventWithTimeout(int timeoutMs) {
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(STDIN_FILENO, &fds);

  struct timeval tv;
  tv.tv_sec = timeoutMs / 1000;
  tv.tv_usec = (timeoutMs % 1000) * 1000;

  int result = select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv);
  if (result <= 0) {
    return std::nullopt;
  }

  unsigned char c;
  if (read(STDIN_FILENO, &c, 1) != 1) {
    return std::nullopt;
  }

  // Check if this is a multi-byte UTF-8 character
  int seqLen = utf8::charLen(c);
  if (seqLen > 1) {
    // Read remaining bytes of UTF-8 sequence
    std::string utf8Char;
    utf8Char += static_cast<char>(c);

    for (int i = 1; i < seqLen; ++i) {
      // Short timeout for continuation bytes (they should arrive quickly)
      FD_ZERO(&fds);
      FD_SET(STDIN_FILENO, &fds);
      tv.tv_sec = 0;
      tv.tv_usec = input::ESCAPE_SEQ_TIMEOUT_US;

      if (select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) > 0) {
        unsigned char next;
        if (read(STDIN_FILENO, &next, 1) == 1) {
          // Verify it's a continuation byte (10xxxxxx)
          if ((next & 0xC0) == 0x80) {
            utf8Char += static_cast<char>(next);
          } else {
            // Invalid continuation, break
            break;
          }
        }
      } else {
        // Timeout waiting for continuation byte
        break;
      }
    }

    // Return as a character event
    KeyEvent ev;
    ev.key = Key::Char;
    ev.character = utf8Char;
    return InputEvent::keyEvent(ev);
  }

  KeyEvent key = parseKey(static_cast<int>(c));
  return InputEvent::keyEvent(key);
}

KeyEvent InputReader::parseEscapeSequence() {
  char seq[16];
  memset(seq, 0, sizeof(seq));

  // Try to read more characters with a short timeout
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(STDIN_FILENO, &fds);
  struct timeval tv = {0, input::ESCAPE_SEQ_TIMEOUT_US};

  if (select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) <= 0) {
    KeyEvent ev;
    ev.key = Key::Escape;
    return ev;
  }

  if (read(STDIN_FILENO, &seq[0], 1) != 1) {
    KeyEvent ev;
    ev.key = Key::Escape;
    return ev;
  }

  if (seq[0] == '[') {
    // Read the rest of the CSI sequence
    int idx = 1;
    while (idx < 15) {
      FD_ZERO(&fds);
      FD_SET(STDIN_FILENO, &fds);
      tv = {0, input::ESCAPE_SEQ_TIMEOUT_US};
      if (select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) <= 0)
        break;
      if (read(STDIN_FILENO, &seq[idx], 1) != 1)
        break;

      char c = seq[idx];
      idx++;

      // Check if this is a terminating character (letter or ~)
      if ((c >= 'A' && c <= 'Z') || c == '~') {
        break;
      }
    }

    KeyEvent ev;
    ev.mods = Modifier::None;

    // Parse the sequence
    // Simple cases: \e[A, \e[B, \e[C, \e[D (arrows)
    if (idx == 2) {
      switch (seq[1]) {
      case csi::UP:
        ev.key = Key::Up;
        return ev;
      case csi::DOWN:
        ev.key = Key::Down;
        return ev;
      case csi::RIGHT:
        ev.key = Key::Right;
        return ev;
      case csi::LEFT:
        ev.key = Key::Left;
        return ev;
      case csi::HOME_LETTER:
        ev.key = Key::Home;
        return ev;
      case csi::END_LETTER:
        ev.key = Key::End;
        return ev;
      }
    }

    // Extended sequences: \e[n~ or \e[n;m~ or \e[1;mX
    // Parse numeric parameters
    int params[4] = {0, 0, 0, 0};
    int paramCount = 0;
    int num = 0;
    bool hasNum = false;

    for (int i = 1; i < idx - 1 && paramCount < 4; ++i) {
      if (seq[i] >= '0' && seq[i] <= '9') {
        num = num * 10 + (seq[i] - '0');
        hasNum = true;
      } else if (seq[i] == ';') {
        if (hasNum)
          params[paramCount++] = num;
        num = 0;
        hasNum = false;
      }
    }
    if (hasNum && paramCount < 4)
      params[paramCount++] = num;

    char terminator = seq[idx - 1];

    // Handle modifier in second parameter (1=none, 2=shift, 3=alt, 4=shift+alt,
    // 5=ctrl, etc.)
    if (paramCount >= 2 && params[1] > 1) {
      int mod = params[1] - 1;
      if (mod & 1)
        ev.mods = ev.mods | Modifier::Shift;
      if (mod & 2)
        ev.mods = ev.mods | Modifier::Alt;
      if (mod & 4)
        ev.mods = ev.mods | Modifier::Ctrl;
    }

    if (terminator == '~') {
      // Sequences like \e[n~ or \e[n;m~
      switch (params[0]) {
      case csi::HOME:
        ev.key = Key::Home;
        return ev;
      case csi::INSERT:
        ev.key = Key::Insert;
        return ev;
      case csi::DELETE:
        ev.key = Key::Delete;
        return ev;
      case csi::END:
        ev.key = Key::End;
        return ev;
      case csi::PAGE_UP:
        ev.key = Key::PageUp;
        return ev;
      case csi::PAGE_DOWN:
        ev.key = Key::PageDown;
        return ev;
      case csi::F1:
        ev.key = Key::F1;
        return ev;
      case csi::F2:
        ev.key = Key::F2;
        return ev;
      case csi::F3:
        ev.key = Key::F3;
        return ev;
      case csi::F4:
        ev.key = Key::F4;
        return ev;
      case csi::F5:
        ev.key = Key::F5;
        return ev;
      case csi::F6:
        ev.key = Key::F6;
        return ev;
      case csi::F7:
        ev.key = Key::F7;
        return ev;
      case csi::F8:
        ev.key = Key::F8;
        return ev;
      case csi::F9:
        ev.key = Key::F9;
        return ev;
      case csi::F10:
        ev.key = Key::F10;
        return ev;
      case csi::F11:
        ev.key = Key::F11;
        return ev;
      case csi::F12:
        ev.key = Key::F12;
        return ev;
      }
    } else if (terminator >= 'A' && terminator <= 'Z') {
      // Sequences like \e[1;5A (Ctrl+Up) or \e[Z (Shift+Tab)
      switch (terminator) {
      case csi::UP:
        ev.key = Key::Up;
        return ev;
      case csi::DOWN:
        ev.key = Key::Down;
        return ev;
      case csi::RIGHT:
        ev.key = Key::Right;
        return ev;
      case csi::LEFT:
        ev.key = Key::Left;
        return ev;
      case csi::HOME_LETTER:
        ev.key = Key::Home;
        return ev;
      case csi::END_LETTER:
        ev.key = Key::End;
        return ev;
      case csi::F1_XTERM:
        ev.key = Key::F1;
        return ev;
      case csi::F2_XTERM:
        ev.key = Key::F2;
        return ev;
      case csi::F3_XTERM:
        ev.key = Key::F3;
        return ev;
      case csi::F4_XTERM:
        ev.key = Key::F4;
        return ev;
      case 'Z': // Shift+Tab (backtab)
        ev.key = Key::Tab;
        ev.mods = ev.mods | Modifier::Shift;
        return ev;
      }
    }

    ev.key = Key::Escape;
    return ev;
  } else if (seq[0] == 'O') {
    // F1-F4 (xterm style: \eOP, \eOQ, \eOR, \eOS)
    fd_set fds2;
    FD_ZERO(&fds2);
    FD_SET(STDIN_FILENO, &fds2);
    tv = {0, input::ESCAPE_SEQ_TIMEOUT_US};
    if (select(STDIN_FILENO + 1, &fds2, nullptr, nullptr, &tv) > 0) {
      if (read(STDIN_FILENO, &seq[1], 1) == 1) {
        KeyEvent ev;
        switch (seq[1]) {
        case csi::F1_XTERM:
          ev.key = Key::F1;
          return ev;
        case csi::F2_XTERM:
          ev.key = Key::F2;
          return ev;
        case csi::F3_XTERM:
          ev.key = Key::F3;
          return ev;
        case csi::F4_XTERM:
          ev.key = Key::F4;
          return ev;
        case csi::HOME_LETTER:
          ev.key = Key::Home;
          return ev;
        case csi::END_LETTER:
          ev.key = Key::End;
          return ev;
        }
      }
    }
  }

  // Alt + key
  KeyEvent ev;
  ev.key = Key::Char;
  ev.character = std::string(1, seq[0]);
  ev.mods = Modifier::Alt;
  return ev;
}

KeyEvent InputReader::parseKey(int c) {
  KeyEvent ev;

  if (c == keys::ESC) {
    // Check if there's more input (escape sequence)
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    struct timeval tv = {0, input::ESCAPE_KEY_TIMEOUT_US};

    if (select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) > 0) {
      return parseEscapeSequence();
    }
    ev.key = Key::Escape;
    return ev;
  }

  // Handle special keys BEFORE Ctrl check (Tab=9, Enter=10/13 overlap with Ctrl
  // range)
  switch (c) {
  case keys::NUL:
    ev.key = Key::Char;
    ev.character = " ";
    ev.mods = Modifier::Ctrl;
    return ev; // Ctrl+Space
  case keys::TAB:
    ev.key = Key::Tab;
    return ev;
  case keys::LF:
  case keys::CR:
    ev.key = Key::Enter;
    return ev;
  case keys::DEL:
    ev.key = Key::Backspace;
    return ev;
  }

  // Ctrl + letter (1-26 maps to Ctrl+A through Ctrl+Z, excluding already
  // handled keys)
  if (c >= keys::CTRL_A && c <= keys::CTRL_Z) {
    ev.key = Key::Char;
    ev.character = std::string(1, static_cast<char>('a' + c - 1));
    ev.mods = Modifier::Ctrl;
    return ev;
  }

  // Regular characters
  ev.key = Key::Char;
  ev.character = std::string(1, static_cast<char>(c));
  if (c >= 'A' && c <= 'Z') {
    ev.mods = Modifier::Shift;
  }

  return ev;
}

} // namespace zacta
