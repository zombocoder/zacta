#pragma once

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Forward declare Lua state
struct lua_State;

namespace zacta {

class EditorApp;

// Theme colors
struct ThemeColors {
  struct ColorPair {
    int fg{7}; // White
    int bg{0}; // Black
  };

  ColorPair editor;
  ColorPair lineNumbers;
  ColorPair statusBar;
  ColorPair explorer;
  ColorPair explorerSelected;
  ColorPair cursor;
  ColorPair selection;
};

// Editor options
struct EditorOptions {
  bool showLineNumbers{true};
  bool showIndentation{
      true}; // Show indentation guides (dots for spaces, arrows for tabs)
  int tabSize{4};
  bool useSpaces{true};
  bool wordWrap{false};
  std::string fontFamily;
  int fontSize{12};
};

class LuaEngine {
public:
  explicit LuaEngine(EditorApp &app);
  ~LuaEngine();

  LuaEngine(const LuaEngine &) = delete;
  LuaEngine &operator=(const LuaEngine &) = delete;

  // Initialize and load config
  bool initialize();
  bool loadConfig();
  bool loadFile(const std::string &path);
  bool execute(const std::string &code);

  // Reload configuration
  bool reload();

  // Get config values
  const ThemeColors &theme() const { return theme_; }
  const EditorOptions &options() const { return options_; }

  // Utility
  std::string lastError() const { return lastError_; }
  void log(const std::string &message);

private:
  // Lua C functions exposed to config
  static int lua_setOption(lua_State *L);
  static int lua_bind(lua_State *L);
  static int lua_setTheme(lua_State *L);
  static int lua_log(lua_State *L);
  static int lua_commandAlias(lua_State *L);
  static int lua_dofile(lua_State *L);
  static int lua_reload(lua_State *L);

  void registerAPI();
  std::string getConfigPath() const;

  EditorApp &app_;
  lua_State *L_{nullptr};

  ThemeColors theme_;
  EditorOptions options_;
  std::string lastError_;
  std::vector<std::string> logMessages_;
};

} // namespace zacta
