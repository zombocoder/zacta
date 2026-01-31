#include "platform/Terminal.hpp"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <signal.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

namespace zacta {
namespace platform {

bool Terminal::rawModeEnabled_ = false;
static struct termios originalTermios;
static bool termiosStored = false;

Terminal::Size Terminal::getSize() {
  Size size{80, 24}; // Default

  struct winsize ws;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
    size.width = ws.ws_col;
    size.height = ws.ws_row;
  }

  return size;
}

void Terminal::setSize(int /*width*/, int /*height*/) {
  // Not typically supported on POSIX terminals
}

bool Terminal::enableRawMode() {
  if (rawModeEnabled_)
    return true;

  if (!isStdinTTY())
    return false;

  if (tcgetattr(STDIN_FILENO, &originalTermios) == -1) {
    return false;
  }
  termiosStored = true;

  struct termios raw = originalTermios;

  // Input modes: no break, no CR to NL, no parity check, no strip char,
  // no start/stop output control
  raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);

  // Output modes: disable post processing
  raw.c_oflag &= ~(OPOST);

  // Control modes: set 8 bit chars
  raw.c_cflag |= (CS8);

  // Local modes: echo off, canonical off, no extended functions,
  // no signal chars (^Z, ^C)
  raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);

  // Control chars: set return condition (min bytes and timeout)
  raw.c_cc[VMIN] = 0;  // Return as soon as any input is available
  raw.c_cc[VTIME] = 1; // 100ms timeout

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
    return false;
  }

  rawModeEnabled_ = true;
  return true;
}

bool Terminal::disableRawMode() {
  if (!rawModeEnabled_)
    return true;

  if (termiosStored) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalTermios);
  }

  rawModeEnabled_ = false;
  return true;
}

bool Terminal::isRawModeEnabled() { return rawModeEnabled_; }

void Terminal::moveCursor(int x, int y) {
  std::cout << "\033[" << (y + 1) << ";" << (x + 1) << "H";
}

void Terminal::hideCursor() { std::cout << "\033[?25l"; }

void Terminal::showCursor() { std::cout << "\033[?25h"; }

void Terminal::clearScreen() { std::cout << "\033[2J\033[H"; }

void Terminal::clearLine() { std::cout << "\033[2K"; }

void Terminal::enableAlternateScreen() {
  std::cout << "\033[?1049h";
  std::cout.flush();
}

void Terminal::disableAlternateScreen() {
  std::cout << "\033[?1049l";
  std::cout.flush();
}

Terminal::ColorSupport Terminal::detectColorSupport() {
  // Check COLORTERM for truecolor support
  const char *colorterm = std::getenv("COLORTERM");
  if (colorterm) {
    if (strcmp(colorterm, "truecolor") == 0 ||
        strcmp(colorterm, "24bit") == 0) {
      return ColorSupport::TrueColor;
    }
  }

  // Check TERM for 256 color support
  const char *term = std::getenv("TERM");
  if (term) {
    if (strstr(term, "256color") != nullptr) {
      return ColorSupport::Extended256;
    }
    if (strstr(term, "color") != nullptr || strstr(term, "xterm") != nullptr) {
      return ColorSupport::Basic16;
    }
  }

  return ColorSupport::Basic16; // Assume basic support
}

static void signalHandler(int sig) {
  if (sig == SIGWINCH) {
    // Window resize - will be handled in main loop
  } else if (sig == SIGINT || sig == SIGTERM) {
    // Restore terminal state before exit
    Terminal::disableRawMode();
    Terminal::disableAlternateScreen();
    Terminal::showCursor();
    std::cout.flush();
    _exit(sig);
  }
}

void Terminal::setupSignalHandlers() {
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = signalHandler;
  sigemptyset(&sa.sa_mask);

  sigaction(SIGWINCH, &sa, nullptr);
  sigaction(SIGINT, &sa, nullptr);
  sigaction(SIGTERM, &sa, nullptr);
}

std::string Terminal::getEnv(const std::string &name) {
  const char *value = std::getenv(name.c_str());
  return value ? value : "";
}

std::optional<std::string> Terminal::getEnvOptional(const std::string &name) {
  const char *value = std::getenv(name.c_str());
  if (value) {
    return std::string(value);
  }
  return std::nullopt;
}

std::string Terminal::getHomeDirectory() {
  const char *home = std::getenv("HOME");
  return home ? home : "/tmp";
}

std::string Terminal::getConfigDirectory() {
  const char *xdgConfig = std::getenv("XDG_CONFIG_HOME");
  if (xdgConfig && *xdgConfig) {
    return xdgConfig;
  }

  return getHomeDirectory() + "/.config";
}

bool Terminal::isStdinTTY() { return isatty(STDIN_FILENO) == 1; }

bool Terminal::isStdoutTTY() { return isatty(STDOUT_FILENO) == 1; }

} // namespace platform
} // namespace zacta
