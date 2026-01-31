#include "lua/LuaEngine.hpp"
#include "app/EditorApp.hpp"
#include "commands/CommandRegistry.hpp"
#include "input/Keymap.hpp"
#include "ui/Layout.hpp"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <lua.hpp>

namespace zacta {

// Key for storing LuaEngine pointer in Lua registry
static const char *LUAENGINE_KEY = "zacta.engine";

static LuaEngine *getLuaEngine(lua_State *L) {
  lua_getfield(L, LUA_REGISTRYINDEX, LUAENGINE_KEY);
  auto *engine = static_cast<LuaEngine *>(lua_touserdata(L, -1));
  lua_pop(L, 1);
  return engine;
}

LuaEngine::LuaEngine(EditorApp &app) : app_(app) {}

LuaEngine::~LuaEngine() {
  if (L_) {
    lua_close(L_);
    L_ = nullptr;
  }
}

bool LuaEngine::initialize() {
  if (L_) {
    lua_close(L_);
  }

  L_ = luaL_newstate();
  if (!L_) {
    lastError_ = "Failed to create Lua state";
    return false;
  }

  // Open safe libraries (no io, os, debug for security)
  luaL_requiref(L_, "_G", luaopen_base, 1);
  lua_pop(L_, 1);
  luaL_requiref(L_, LUA_TABLIBNAME, luaopen_table, 1);
  lua_pop(L_, 1);
  luaL_requiref(L_, LUA_STRLIBNAME, luaopen_string, 1);
  lua_pop(L_, 1);
  luaL_requiref(L_, LUA_MATHLIBNAME, luaopen_math, 1);
  lua_pop(L_, 1);

  // Store engine pointer in registry
  lua_pushlightuserdata(L_, this);
  lua_setfield(L_, LUA_REGISTRYINDEX, LUAENGINE_KEY);

  registerAPI();
  return true;
}

bool LuaEngine::loadConfig() {
  if (!initialize()) {
    return false;
  }

  std::string configPath = getConfigPath();
  std::string initFile = configPath + "/init.lua";

  if (std::filesystem::exists(initFile)) {
    return loadFile(initFile);
  }

  // No config file - use defaults
  return true;
}

bool LuaEngine::loadFile(const std::string &path) {
  if (!L_) {
    lastError_ = "Lua not initialized";
    return false;
  }

  int result = luaL_loadfile(L_, path.c_str());
  if (result != LUA_OK) {
    lastError_ = lua_tostring(L_, -1);
    lua_pop(L_, 1);
    return false;
  }

  result = lua_pcall(L_, 0, 0, 0);
  if (result != LUA_OK) {
    lastError_ = lua_tostring(L_, -1);
    lua_pop(L_, 1);
    return false;
  }

  return true;
}

bool LuaEngine::execute(const std::string &code) {
  if (!L_) {
    lastError_ = "Lua not initialized";
    return false;
  }

  int result = luaL_loadstring(L_, code.c_str());
  if (result != LUA_OK) {
    lastError_ = lua_tostring(L_, -1);
    lua_pop(L_, 1);
    return false;
  }

  result = lua_pcall(L_, 0, 0, 0);
  if (result != LUA_OK) {
    lastError_ = lua_tostring(L_, -1);
    lua_pop(L_, 1);
    return false;
  }

  return true;
}

bool LuaEngine::reload() { return loadConfig(); }

void LuaEngine::log(const std::string &message) {
  logMessages_.push_back(message);
  // Could also write to stderr or a log file
}

void LuaEngine::registerAPI() {
  // Create editor global table
  lua_newtable(L_);

  // editor.config_dir - path to config directory
  lua_pushstring(L_, getConfigPath().c_str());
  lua_setfield(L_, -2, "config_dir");

  // editor.set_option(name, value)
  lua_pushcfunction(L_, lua_setOption);
  lua_setfield(L_, -2, "set_option");

  // editor.bind(keys, command, opts)
  lua_pushcfunction(L_, lua_bind);
  lua_setfield(L_, -2, "bind");

  // editor.set_theme(theme_table)
  lua_pushcfunction(L_, lua_setTheme);
  lua_setfield(L_, -2, "set_theme");

  // editor.log(message)
  lua_pushcfunction(L_, lua_log);
  lua_setfield(L_, -2, "log");

  // editor.command_alias(alias, command, args)
  lua_pushcfunction(L_, lua_commandAlias);
  lua_setfield(L_, -2, "command_alias");

  // editor.dofile(filename) - load file relative to config_dir
  lua_pushcfunction(L_, lua_dofile);
  lua_setfield(L_, -2, "dofile");

  // editor.reload() - reload configuration
  lua_pushcfunction(L_, lua_reload);
  lua_setfield(L_, -2, "reload");

  lua_setglobal(L_, "editor");
}

std::string LuaEngine::getConfigPath() const {
  // Check XDG_CONFIG_HOME first
  const char *xdgConfig = std::getenv("XDG_CONFIG_HOME");
  if (xdgConfig && *xdgConfig) {
    return std::string(xdgConfig) + "/zacta";
  }

  // Fall back to ~/.config/zacta
  const char *home = std::getenv("HOME");
  if (home && *home) {
    return std::string(home) + "/.config/zacta";
  }

  return ".";
}

// Lua API implementations

int LuaEngine::lua_setOption(lua_State *L) {
  auto *engine = getLuaEngine(L);
  if (!engine)
    return 0;

  const char *name = luaL_checkstring(L, 1);

  if (strcmp(name, "show_line_numbers") == 0) {
    engine->options_.showLineNumbers = lua_toboolean(L, 2);
  } else if (strcmp(name, "show_indentation") == 0) {
    engine->options_.showIndentation = lua_toboolean(L, 2);
  } else if (strcmp(name, "tab_size") == 0) {
    engine->options_.tabSize = static_cast<int>(luaL_checkinteger(L, 2));
  } else if (strcmp(name, "use_spaces") == 0) {
    engine->options_.useSpaces = lua_toboolean(L, 2);
  } else if (strcmp(name, "word_wrap") == 0) {
    engine->options_.wordWrap = lua_toboolean(L, 2);
  }

  return 0;
}

int LuaEngine::lua_bind(lua_State *L) {
  auto *engine = getLuaEngine(L);
  if (!engine)
    return 0;

  const char *keys = luaL_checkstring(L, 1);
  const char *command = luaL_checkstring(L, 2);

  Context context = Context::Global;
  std::unordered_map<std::string, std::string> args;

  // Check for options table
  if (lua_istable(L, 3)) {
    // Parse context
    lua_getfield(L, 3, "context");
    if (lua_isstring(L, -1)) {
      const char *ctxStr = lua_tostring(L, -1);
      if (strcmp(ctxStr, "editor") == 0)
        context = Context::Editor;
      else if (strcmp(ctxStr, "explorer") == 0)
        context = Context::Explorer;
      else if (strcmp(ctxStr, "prompt") == 0)
        context = Context::Prompt;
    }
    lua_pop(L, 1);

    // Parse args table
    lua_getfield(L, 3, "args");
    if (lua_istable(L, -1)) {
      // Iterate over the args table
      lua_pushnil(L);
      while (lua_next(L, -2) != 0) {
        // Key is at index -2, value at index -1
        if (lua_isstring(L, -2)) {
          const char *argKey = lua_tostring(L, -2);
          std::string argValue;

          if (lua_isstring(L, -1)) {
            argValue = lua_tostring(L, -1);
          } else if (lua_isinteger(L, -1)) {
            argValue = std::to_string(lua_tointeger(L, -1));
          } else if (lua_isnumber(L, -1)) {
            argValue = std::to_string(lua_tonumber(L, -1));
          } else if (lua_isboolean(L, -1)) {
            argValue = lua_toboolean(L, -1) ? "true" : "false";
          }

          args[argKey] = argValue;
        }
        lua_pop(L, 1); // Pop value, keep key for next iteration
      }
    }
    lua_pop(L, 1);
  }

  engine->app_.keymap().bind(keys, command, context, args);
  return 0;
}

int LuaEngine::lua_setTheme(lua_State *L) {
  auto *engine = getLuaEngine(L);
  if (!engine)
    return 0;

  if (!lua_istable(L, 1)) {
    return luaL_error(L, "set_theme expects a table");
  }

  auto getColorPair = [L](const char *name, ThemeColors::ColorPair &pair) {
    lua_getfield(L, 1, name);
    if (lua_istable(L, -1)) {
      lua_getfield(L, -1, "fg");
      if (lua_isinteger(L, -1))
        pair.fg = static_cast<int>(lua_tointeger(L, -1));
      lua_pop(L, 1);

      lua_getfield(L, -1, "bg");
      if (lua_isinteger(L, -1))
        pair.bg = static_cast<int>(lua_tointeger(L, -1));
      lua_pop(L, 1);
    }
    lua_pop(L, 1);
  };

  getColorPair("editor", engine->theme_.editor);
  getColorPair("line_numbers", engine->theme_.lineNumbers);
  getColorPair("status_bar", engine->theme_.statusBar);
  getColorPair("explorer", engine->theme_.explorer);
  getColorPair("explorer_selected", engine->theme_.explorerSelected);
  getColorPair("cursor", engine->theme_.cursor);
  getColorPair("selection", engine->theme_.selection);

  return 0;
}

int LuaEngine::lua_log(lua_State *L) {
  auto *engine = getLuaEngine(L);
  if (!engine)
    return 0;

  const char *message = luaL_checkstring(L, 1);
  engine->log(message);

  return 0;
}

int LuaEngine::lua_commandAlias(lua_State *L) {
  auto *engine = getLuaEngine(L);
  if (!engine)
    return 0;

  const char *alias = luaL_checkstring(L, 1);
  const char *command = luaL_checkstring(L, 2);

  engine->app_.commands().registerAlias(alias, command);

  return 0;
}

int LuaEngine::lua_dofile(lua_State *L) {
  auto *engine = getLuaEngine(L);
  if (!engine)
    return 0;

  const char *filename = luaL_checkstring(L, 1);

  // Build full path relative to config directory
  std::string configDir = engine->getConfigPath();
  std::string fullPath = configDir + "/" + filename;

  // Security check: ensure the resolved path is within config directory
  std::filesystem::path configPath = std::filesystem::absolute(configDir);
  std::filesystem::path filePath = std::filesystem::absolute(fullPath);

  // Check that the file path starts with config path (prevent directory
  // traversal)
  auto configIt = configPath.begin();
  auto fileIt = filePath.begin();
  bool isWithinConfig = true;

  while (configIt != configPath.end()) {
    if (fileIt == filePath.end() || *configIt != *fileIt) {
      isWithinConfig = false;
      break;
    }
    ++configIt;
    ++fileIt;
  }

  if (!isWithinConfig) {
    return luaL_error(L, "Cannot load file outside config directory: %s",
                      filename);
  }

  // Load and execute the file
  int result = luaL_loadfile(L, fullPath.c_str());
  if (result != LUA_OK) {
    return lua_error(L); // Propagate the error
  }

  result = lua_pcall(L, 0, LUA_MULTRET, 0);
  if (result != LUA_OK) {
    return lua_error(L); // Propagate the error
  }

  return lua_gettop(L); // Return any values from the executed file
}

int LuaEngine::lua_reload(lua_State *L) {
  auto *engine = getLuaEngine(L);
  if (!engine)
    return 0;

  // Note: This reloads the config by clearing and re-initializing
  // The keymap will be reset to defaults first, then config applied
  engine->app_.keymap().clear();
  engine->app_.keymap().loadDefaults();

  if (engine->reload()) {
    engine->log("Configuration reloaded successfully");
    lua_pushboolean(L, 1);
  } else {
    engine->log("Failed to reload configuration: " + engine->lastError());
    lua_pushboolean(L, 0);
  }

  return 1;
}

} // namespace zacta
