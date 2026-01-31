#pragma once

#include <optional>
#include <string>

namespace zacta {
namespace platform {

// Platform-specific terminal utilities
class Terminal {
public:
  // Terminal size
  struct Size {
    int width;
    int height;
  };

  static Size getSize();
  static void setSize(int width, int height); // If supported

  // Raw mode
  static bool enableRawMode();
  static bool disableRawMode();
  static bool isRawModeEnabled();

  // Cursor
  static void moveCursor(int x, int y);
  static void hideCursor();
  static void showCursor();

  // Screen
  static void clearScreen();
  static void clearLine();
  static void enableAlternateScreen();
  static void disableAlternateScreen();

  // Color support
  enum class ColorSupport { None, Basic16, Extended256, TrueColor };
  static ColorSupport detectColorSupport();

  // Signals
  static void setupSignalHandlers();

  // Environment
  static std::string getEnv(const std::string &name);
  static std::optional<std::string> getEnvOptional(const std::string &name);

  // Paths
  static std::string getHomeDirectory();
  static std::string getConfigDirectory();

  // File descriptors
  static bool isStdinTTY();
  static bool isStdoutTTY();

private:
  static bool rawModeEnabled_;
};

} // namespace platform
} // namespace zacta
