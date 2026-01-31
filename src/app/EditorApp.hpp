#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

namespace zacta {

class Workspace;
class CommandRegistry;
class Keymap;
class LuaEngine;
class Renderer;
class InputReader;
class Layout;

class EditorApp {
public:
  EditorApp();
  ~EditorApp();

  EditorApp(const EditorApp &) = delete;
  EditorApp &operator=(const EditorApp &) = delete;

  int run(const std::vector<std::string> &args);
  void quit();
  void requestQuit();

  Workspace &workspace();
  CommandRegistry &commands();
  Keymap &keymap();
  LuaEngine &lua();
  Renderer &renderer();
  Layout &layout();

  bool isDirty() const;
  void showMessage(const std::string &message);
  void showError(const std::string &error);
  void loadConfig();

private:
  void initialize();
  void setupTerminal();
  void restoreTerminal();
  void mainLoop();
  void handleInput();
  void render();
  void processArgs(const std::vector<std::string> &args);

  std::unique_ptr<Workspace> workspace_;
  std::unique_ptr<CommandRegistry> commands_;
  std::unique_ptr<Keymap> keymap_;
  std::unique_ptr<LuaEngine> lua_;
  std::unique_ptr<Renderer> renderer_;
  std::unique_ptr<InputReader> input_;
  std::unique_ptr<Layout> layout_;

  std::atomic<bool> running_{false};
  std::string statusMessage_;
  bool statusIsError_{false};
  std::chrono::steady_clock::time_point statusMessageTime_;
};

} // namespace zacta
