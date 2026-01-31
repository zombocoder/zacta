#pragma once

#include <filesystem>
#include <string>

namespace zacta {

class EditorApp;

// Utility class for finding and managing config files
class ConfigLoader {
public:
  explicit ConfigLoader(EditorApp &app);

  // Get paths
  static std::filesystem::path configDirectory();
  static std::filesystem::path dataDirectory();
  static std::filesystem::path cacheDirectory();

  // Config files
  static std::filesystem::path initLua();
  static std::filesystem::path keymapLua();
  static std::filesystem::path optionsLua();
  static std::filesystem::path themeLua();

  // Ensure directories exist
  static bool ensureDirectories();

  // Create default config if none exists
  bool createDefaultConfig();

private:
  EditorApp &app_;
};

} // namespace zacta
