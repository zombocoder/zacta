#include "lua/ConfigLoader.hpp"
#include "app/EditorApp.hpp"
#include <cstdlib>
#include <fstream>

namespace zacta {

ConfigLoader::ConfigLoader(EditorApp &app) : app_(app) {}

std::filesystem::path ConfigLoader::configDirectory() {
  const char *xdgConfig = std::getenv("XDG_CONFIG_HOME");
  if (xdgConfig && *xdgConfig) {
    return std::filesystem::path(xdgConfig) / "zacta";
  }

  const char *home = std::getenv("HOME");
  if (home && *home) {
    return std::filesystem::path(home) / ".config" / "zacta";
  }

  return std::filesystem::current_path() / ".zacta";
}

std::filesystem::path ConfigLoader::dataDirectory() {
  const char *xdgData = std::getenv("XDG_DATA_HOME");
  if (xdgData && *xdgData) {
    return std::filesystem::path(xdgData) / "zacta";
  }

  const char *home = std::getenv("HOME");
  if (home && *home) {
    return std::filesystem::path(home) / ".local" / "share" / "zacta";
  }

  return std::filesystem::current_path() / ".zacta" / "data";
}

std::filesystem::path ConfigLoader::cacheDirectory() {
  const char *xdgCache = std::getenv("XDG_CACHE_HOME");
  if (xdgCache && *xdgCache) {
    return std::filesystem::path(xdgCache) / "zacta";
  }

  const char *home = std::getenv("HOME");
  if (home && *home) {
    return std::filesystem::path(home) / ".cache" / "zacta";
  }

  return std::filesystem::current_path() / ".zacta" / "cache";
}

std::filesystem::path ConfigLoader::initLua() {
  return configDirectory() / "init.lua";
}

std::filesystem::path ConfigLoader::keymapLua() {
  return configDirectory() / "keymap.lua";
}

std::filesystem::path ConfigLoader::optionsLua() {
  return configDirectory() / "options.lua";
}

std::filesystem::path ConfigLoader::themeLua() {
  return configDirectory() / "theme.lua";
}

bool ConfigLoader::ensureDirectories() {
  try {
    std::filesystem::create_directories(configDirectory());
    std::filesystem::create_directories(dataDirectory());
    std::filesystem::create_directories(cacheDirectory());
    return true;
  } catch (const std::filesystem::filesystem_error &) {
    return false;
  }
}

bool ConfigLoader::createDefaultConfig() {
  if (!ensureDirectories()) {
    return false;
  }

  auto initPath = initLua();
  if (std::filesystem::exists(initPath)) {
    return true; // Config already exists
  }

  // Create default init.lua
  std::ofstream file(initPath);
  if (!file.is_open()) {
    return false;
  }

  file << R"(-- Zacta Configuration
-- This file is loaded on startup

-- Load other config modules
local config_dir = os.getenv("XDG_CONFIG_HOME") or (os.getenv("HOME") .. "/.config")
config_dir = config_dir .. "/zacta"

-- Options
editor.set_option("show_line_numbers", true)
editor.set_option("tab_size", 4)
editor.set_option("use_spaces", true)

-- Theme (using 16-color palette indices)
editor.set_theme({
    editor = { fg = 7, bg = 0 },
    line_numbers = { fg = 8, bg = 0 },
    status_bar = { fg = 0, bg = 7 },
    explorer = { fg = 7, bg = 0 },
    explorer_selected = { fg = 0, bg = 6 },
    cursor = { fg = 0, bg = 7 },
    selection = { fg = 7, bg = 4 },
})

-- Custom keybindings (uncomment to customize)
-- editor.bind("ctrl+p", "command_palette.open")
-- editor.bind("ctrl+shift+f", "search.find_in_files")

-- Log that config was loaded
editor.log("Configuration loaded")
)";

  return true;
}

} // namespace zacta
