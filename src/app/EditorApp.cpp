#include "app/EditorApp.hpp"
#include "app/Workspace.hpp"
#include "commands/CommandRegistry.hpp"
#include "input/InputReader.hpp"
#include "input/Keymap.hpp"
#include "lua/LuaEngine.hpp"
#include "text/Buffer.hpp"
#include "ui/Layout.hpp"
#include "ui/Renderer.hpp"
#include <filesystem>

namespace zacta {

EditorApp::EditorApp()
    : workspace_(std::make_unique<Workspace>()),
      commands_(std::make_unique<CommandRegistry>()),
      keymap_(std::make_unique<Keymap>()),
      lua_(std::make_unique<LuaEngine>(*this)),
      renderer_(std::make_unique<Renderer>()),
      input_(std::make_unique<InputReader>()),
      layout_(std::make_unique<Layout>()) {}

EditorApp::~EditorApp() { restoreTerminal(); }

int EditorApp::run(const std::vector<std::string> &args) {
  initialize();
  processArgs(args);
  mainLoop();
  return 0;
}

void EditorApp::quit() { running_ = false; }

void EditorApp::requestQuit() {
  if (isDirty()) {
    showMessage("You have unsaved changes. Use :q! to force quit.");
    return;
  }
  quit();
}

Workspace &EditorApp::workspace() { return *workspace_; }

CommandRegistry &EditorApp::commands() { return *commands_; }

Keymap &EditorApp::keymap() { return *keymap_; }

LuaEngine &EditorApp::lua() { return *lua_; }

Renderer &EditorApp::renderer() { return *renderer_; }

Layout &EditorApp::layout() { return *layout_; }

bool EditorApp::isDirty() const { return workspace_->hasUnsavedChanges(); }

void EditorApp::showMessage(const std::string &message) {
  statusMessage_ = message;
  statusIsError_ = false;
  statusMessageTime_ = std::chrono::steady_clock::now();
}

void EditorApp::showError(const std::string &error) {
  statusMessage_ = error;
  statusIsError_ = true;
  statusMessageTime_ = std::chrono::steady_clock::now();
}

void EditorApp::initialize() {
  setupTerminal();
  commands_->registerBuiltins(*this);
  loadConfig();
}

void EditorApp::loadConfig() {
  if (!lua_->loadConfig()) {
    showError("Config error: " + lua_->lastError());
  }

  // Apply editor options to layout
  const auto &opts = lua_->options();
  layout_->setShowLineNumbers(opts.showLineNumbers);
  layout_->setShowIndentation(opts.showIndentation);
}

void EditorApp::setupTerminal() {
  renderer_->initialize();
  input_->initialize();
}

void EditorApp::restoreTerminal() {
  input_->restore();
  renderer_->restore();
}

void EditorApp::mainLoop() {
  running_ = true;

  while (running_) {
    render();
    handleInput();
  }
}

void EditorApp::handleInput() {
  auto event = input_->readEvent();
  if (!event)
    return;

  // Only handle key events
  if (event->type != InputEvent::Type::Key)
    return;

  // If modal is visible, route input to it first
  if (layout_->isModalVisible()) {
    if (layout_->handleModalKey(event->key)) {
      return; // Modal handled the key
    }
  }

  // Resolve keybinding and execute command
  auto command = keymap_->resolve(event->key, layout_->currentContext());
  if (command) {
    auto result = commands_->execute(*command);
    if (!result.success) {
      showError(result.message);
    }
  } else if (event->key.isPrintable() && !layout_->isModalVisible() &&
             layout_->currentContext() == Context::Editor) {
    // Insert printable characters only when editor is focused
    auto buffer = workspace_->currentBuffer();
    if (buffer) {
      buffer->insertChar(event->key.character);
    }
  }
}

void EditorApp::render() {
  renderer_->beginFrame();
  layout_->render(*renderer_, *workspace_);

  // Render status message if present, auto-clear after 3 seconds
  if (!statusMessage_.empty()) {
    auto elapsed = std::chrono::steady_clock::now() - statusMessageTime_;
    if (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() >=
        3) {
      statusMessage_.clear();
    } else {
      renderer_->drawStatusMessage(statusMessage_, statusIsError_);
    }
  }

  renderer_->endFrame();
}

void EditorApp::processArgs(const std::vector<std::string> &args) {
  if (args.size() < 2) {
    // No args: open empty workspace
    return;
  }

  const std::string &path = args[1];
  workspace_->open(path);

  // If opened a directory, focus the explorer
  if (std::filesystem::is_directory(path)) {
    layout_->focusExplorer();
  }
}

} // namespace zacta
