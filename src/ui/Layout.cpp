#include "ui/Layout.hpp"
#include "app/Workspace.hpp"
#include "commands/CommandRegistry.hpp"
#include "input/InputReader.hpp"
#include "ui/Modals/Modals.hpp"
#include "ui/Views/EditorView.hpp"
#include "ui/Views/ExplorerView.hpp"
#include "ui/Views/StatusBarView.hpp"
#include "ui/Views/TabBarView.hpp"

namespace zacta {

Layout::Layout()
    : editorView_(std::make_unique<EditorView>()),
      explorerView_(std::make_unique<ExplorerView>()),
      statusBarView_(std::make_unique<StatusBarView>()),
      tabBarView_(std::make_unique<TabBarView>()) {
  // Register modals with the modal stack
  modalStack_.registerModal("keybindings",
                            std::make_shared<KeybindingsModal>());
  modalStack_.registerModal("command_palette",
                            std::make_shared<CommandPaletteModal>());
  modalStack_.registerModal("goto_line", std::make_shared<GotoLineModal>());
  modalStack_.registerModal("input_prompt",
                            std::make_shared<InputPromptModal>());
  modalStack_.registerModal("tab_switcher",
                            std::make_shared<TabSwitcherModal>());
  modalStack_.registerModal("search", std::make_shared<SearchModal>());
  modalStack_.registerModal("global_search",
                            std::make_shared<GlobalSearchModal>());
  modalStack_.registerModal("confirm", std::make_shared<ConfirmModal>());

  // Create initial pane
  LeafNode leaf{nextPaneId_++};
  root_ = std::make_unique<LayoutNode>(leaf);
  panes_.push_back(Pane{1, {}, true});
}

Layout::~Layout() = default;

void Layout::render(Renderer &renderer, Workspace &workspace) {
  computeLayout(renderer.width(), renderer.height());

  // Draw tab bar at top
  renderTabBar(renderer, workspace);

  // Draw explorer if visible
  if (explorerVisible_) {
    renderExplorer(renderer, workspace);
    // Draw separator
    renderer.drawVLine(explorerBounds_.x + explorerBounds_.width,
                       explorerBounds_.y, explorerBounds_.height, "|",
                       Style::normal());
  }

  // Draw main content area (split panes)
  renderNode(*root_, renderer, workspace);

  // Draw status bar
  renderStatusBar(renderer, workspace);

  // Draw modals on top if visible
  modalStack_.render(renderer, renderer.width(), renderer.height());
}

void Layout::computeLayout(int totalWidth, int totalHeight) {
  // Tab bar at top (1 line)
  tabBarBounds_ = {0, 0, totalWidth, 1};

  // Status bar at bottom (1 line)
  statusBarBounds_ = {0, totalHeight - 1, totalWidth, 1};

  // Content area between tab bar and status bar
  int contentTop = 1;                  // After tab bar
  int contentHeight = totalHeight - 2; // Minus tab bar and status bar

  // Explorer on left if visible
  if (explorerVisible_) {
    explorerBounds_ = {0, contentTop, explorerWidth_, contentHeight};
    mainBounds_ = {explorerWidth_ + 1, contentTop,
                   totalWidth - explorerWidth_ - 1, contentHeight};
  } else {
    explorerBounds_ = {0, 0, 0, 0};
    mainBounds_ = {0, contentTop, totalWidth, contentHeight};
  }

  // Compute layout for split tree
  panes_.clear();
  computeLayoutRecursive(*root_, mainBounds_);
}

void Layout::computeLayoutRecursive(LayoutNode &node, const Rect &bounds) {
  if (auto *leaf = std::get_if<LeafNode>(&node)) {
    Pane pane;
    pane.id = leaf->paneId;
    pane.bounds = bounds;
    pane.focused = (leaf->paneId == focusedPaneId_);
    panes_.push_back(pane);
  } else if (auto *split = std::get_if<SplitNode>(&node)) {
    Rect firstBounds, secondBounds;

    if (split->orientation == SplitOrientation::Horizontal) {
      int firstWidth = static_cast<int>(bounds.width * split->ratio);
      firstBounds = {bounds.x, bounds.y, firstWidth, bounds.height};
      secondBounds = {bounds.x + firstWidth + 1, bounds.y,
                      bounds.width - firstWidth - 1, bounds.height};
    } else {
      int firstHeight = static_cast<int>(bounds.height * split->ratio);
      firstBounds = {bounds.x, bounds.y, bounds.width, firstHeight};
      secondBounds = {bounds.x, bounds.y + firstHeight + 1, bounds.width,
                      bounds.height - firstHeight - 1};
    }

    computeLayoutRecursive(*split->first, firstBounds);
    computeLayoutRecursive(*split->second, secondBounds);
  }
}

void Layout::splitVertical() {
  splitHorizontal(); // Placeholder - swap orientation
}

void Layout::splitHorizontal() {
  // Find current leaf and replace with split
  auto *pane = findPane(focusedPaneId_);
  if (!pane)
    return;

  // Create new pane
  size_t newPaneId = nextPaneId_++;
  LeafNode newLeaf{newPaneId};

  // Find and replace the leaf node
  // For now, simple case: if root is a leaf, replace it
  if (auto *leaf = std::get_if<LeafNode>(root_.get())) {
    auto split = std::make_unique<SplitNode>();
    split->orientation = SplitOrientation::Horizontal;
    split->ratio = 0.5f;
    split->first = std::make_unique<LayoutNode>(*leaf);
    split->second = std::make_unique<LayoutNode>(newLeaf);
    root_ = std::make_unique<LayoutNode>(std::move(*split));
  }
}

void Layout::closeCurrentPane() {
  if (panes_.size() <= 1)
    return; // Keep at least one pane

  // Find parent of current pane and collapse
  // Simplified: if only one split, collapse to remaining leaf
  if (auto *split = std::get_if<SplitNode>(root_.get())) {
    auto *firstLeaf = std::get_if<LeafNode>(split->first.get());
    auto *secondLeaf = std::get_if<LeafNode>(split->second.get());

    if (firstLeaf && secondLeaf) {
      if (firstLeaf->paneId == focusedPaneId_) {
        root_ = std::move(split->second);
        focusedPaneId_ = secondLeaf->paneId;
      } else if (secondLeaf->paneId == focusedPaneId_) {
        root_ = std::move(split->first);
        focusedPaneId_ = firstLeaf->paneId;
      }
    }
  }
}

void Layout::focusNext() {
  if (panes_.empty())
    return;

  for (size_t i = 0; i < panes_.size(); ++i) {
    if (panes_[i].id == focusedPaneId_) {
      focusedPaneId_ = panes_[(i + 1) % panes_.size()].id;
      break;
    }
  }
}

void Layout::focusPrev() {
  if (panes_.empty())
    return;

  for (size_t i = 0; i < panes_.size(); ++i) {
    if (panes_[i].id == focusedPaneId_) {
      focusedPaneId_ = panes_[(i + panes_.size() - 1) % panes_.size()].id;
      break;
    }
  }
}

void Layout::focusPane(size_t paneId) {
  if (findPane(paneId)) {
    focusedPaneId_ = paneId;
  }
}

size_t Layout::focusedPaneId() const { return focusedPaneId_; }

void Layout::resizeCurrentSplit(float delta) {
  // Find parent split of current pane and adjust ratio
  if (auto *split = std::get_if<SplitNode>(root_.get())) {
    split->ratio = std::clamp(split->ratio + delta, 0.1f, 0.9f);
  }
}

void Layout::toggleExplorer() { explorerVisible_ = !explorerVisible_; }

bool Layout::isExplorerVisible() const { return explorerVisible_; }

Context Layout::currentContext() const {
  if (explorerFocused_ && explorerVisible_) {
    return Context::Explorer;
  }
  return Context::Editor;
}

void Layout::focusExplorer() {
  if (explorerVisible_) {
    explorerFocused_ = true;
  }
}

void Layout::focusEditor() { explorerFocused_ = false; }

void Layout::toggleFocus() {
  if (explorerVisible_) {
    explorerFocused_ = !explorerFocused_;
  }
}

bool Layout::isExplorerFocused() const {
  return explorerFocused_ && explorerVisible_;
}

Rect Layout::currentPaneBounds() const {
  if (auto *pane = findPane(focusedPaneId_)) {
    return pane->bounds;
  }
  return mainBounds_;
}

size_t Layout::currentBufferId() const {
  if (auto *leaf = std::get_if<LeafNode>(root_.get())) {
    return leaf->bufferId;
  }
  return 0;
}

void Layout::setCurrentBufferId(size_t bufferId) {
  // Find focused pane's leaf node and set buffer
  // Simplified for single pane
  if (auto *leaf = std::get_if<LeafNode>(root_.get())) {
    leaf->bufferId = bufferId;
  }
}

Pane *Layout::findPane(size_t id) {
  for (auto &pane : panes_) {
    if (pane.id == id)
      return &pane;
  }
  return nullptr;
}

const Pane *Layout::findPane(size_t id) const {
  for (const auto &pane : panes_) {
    if (pane.id == id)
      return &pane;
  }
  return nullptr;
}

LayoutNode *Layout::findParentOf(size_t paneId, LayoutNode &node,
                                 LayoutNode **parent) {
  if (auto *split = std::get_if<SplitNode>(&node)) {
    if (auto *firstLeaf = std::get_if<LeafNode>(split->first.get())) {
      if (firstLeaf->paneId == paneId) {
        *parent = &node;
        return split->first.get();
      }
    }
    if (auto *secondLeaf = std::get_if<LeafNode>(split->second.get())) {
      if (secondLeaf->paneId == paneId) {
        *parent = &node;
        return split->second.get();
      }
    }
    if (auto result = findParentOf(paneId, *split->first, parent))
      return result;
    if (auto result = findParentOf(paneId, *split->second, parent))
      return result;
  }
  return nullptr;
}

void Layout::renderNode(const LayoutNode &node, Renderer &renderer,
                        Workspace &workspace) {
  if (auto *leaf = std::get_if<LeafNode>(&node)) {
    auto *pane = findPane(leaf->paneId);
    if (pane) {
      editorView_->render(renderer, pane->bounds, workspace, pane->focused);
    }
  } else if (auto *split = std::get_if<SplitNode>(&node)) {
    renderNode(*split->first, renderer, workspace);
    renderNode(*split->second, renderer, workspace);

    // Draw split separator
    if (split->orientation == SplitOrientation::Horizontal) {
      // Vertical line separator
      int x =
          static_cast<int>(mainBounds_.x + mainBounds_.width * split->ratio);
      renderer.drawVLine(x, mainBounds_.y, mainBounds_.height, "|",
                         Style::normal());
    } else {
      // Horizontal line separator
      int y =
          static_cast<int>(mainBounds_.y + mainBounds_.height * split->ratio);
      renderer.drawHLine(mainBounds_.x, y, mainBounds_.width, "-",
                         Style::normal());
    }
  }
}

void Layout::renderExplorer(Renderer &renderer, Workspace &workspace) {
  explorerView_->render(renderer, explorerBounds_, workspace, explorerFocused_);
}

void Layout::renderStatusBar(Renderer &renderer, Workspace &workspace) {
  statusBarView_->render(renderer, statusBarBounds_, workspace);
}

void Layout::renderTabBar(Renderer &renderer, Workspace &workspace) {
  tabBarView_->render(renderer, tabBarBounds_, workspace);
}

// Modal methods

void Layout::showKeybindingsModal() { modalStack_.showModal("keybindings"); }

void Layout::hideModal() { modalStack_.hideAll(); }

bool Layout::isModalVisible() const { return modalStack_.hasVisibleModal(); }

bool Layout::handleModalKey(const KeyEvent &event) {
  return modalStack_.handleKey(event);
}

void Layout::updateKeybindingsModal(
    const std::vector<std::pair<std::string, std::string>> &bindings) {
  if (auto *modal = modalStack_.getModalAs<KeybindingsModal>("keybindings")) {
    modal->setBindings(bindings);
  }
}

void Layout::showCommandPalette(
    CommandRegistry &registry,
    std::function<void(const std::string &)> executeCallback) {
  auto *modal = modalStack_.getModalAs<CommandPaletteModal>("command_palette");
  if (!modal)
    return;

  // Gather all commands with descriptions
  std::vector<std::pair<std::string, std::string>> commands;
  for (const auto &name : registry.listCommands()) {
    auto *cmd = registry.getCommand(name);
    if (cmd) {
      commands.push_back({name, cmd->description});
    }
  }

  modal->setCommands(commands);
  modal->setExecuteCallback(std::move(executeCallback));
  modalStack_.showModal("command_palette");
}

void Layout::hideCommandPalette() { modalStack_.hideModal("command_palette"); }

void Layout::showGotoLine(int currentLine, int totalLines,
                          std::function<void(int)> gotoCallback) {
  auto *modal = modalStack_.getModalAs<GotoLineModal>("goto_line");
  if (!modal)
    return;

  modal->setCurrentLine(currentLine, totalLines);
  modal->setGotoCallback(std::move(gotoCallback));
  modalStack_.showModal("goto_line");
}

void Layout::hideGotoLine() { modalStack_.hideModal("goto_line"); }

void Layout::showInputPrompt(
    const std::string &title, const std::string &prompt,
    const std::string &initialValue,
    std::function<void(const std::string &)> callback) {
  auto *modal = modalStack_.getModalAs<InputPromptModal>("input_prompt");
  if (!modal)
    return;

  modal->setPrompt(prompt);
  modal->setInitialValue(initialValue);
  modal->setSubmitCallback(std::move(callback));
  modalStack_.showModal("input_prompt");
}

void Layout::hideInputPrompt() { modalStack_.hideModal("input_prompt"); }

void Layout::showTabSwitcher(
    const std::vector<std::pair<
        std::string, std::vector<std::pair<std::string, std::string>>>> &tabs,
    size_t currentTab, size_t currentBuffer,
    std::function<void(size_t, size_t)> switchCallback) {
  auto *modal = modalStack_.getModalAs<TabSwitcherModal>("tab_switcher");
  if (!modal)
    return;

  modal->setTabs(tabs, currentTab, currentBuffer);
  modal->setSwitchCallback(std::move(switchCallback));
  modalStack_.showModal("tab_switcher");
}

void Layout::hideTabSwitcher() { modalStack_.hideModal("tab_switcher"); }

void Layout::showSearchModal(
    std::function<void(const std::string &, bool, bool)> searchCallback,
    std::function<void(const std::string &, bool, bool)> findNextCallback,
    std::function<void(const std::string &, bool, bool)> findPrevCallback,
    std::function<void(const std::string &, const std::string &)>
        replaceCallback,
    std::function<void(const std::string &, const std::string &)>
        replaceAllCallback,
    std::function<void()> closeCallback) {
  auto *modal = modalStack_.getModalAs<SearchModal>("search");
  if (!modal)
    return;

  modal->setSearchCallback(std::move(searchCallback));
  modal->setFindNextCallback(std::move(findNextCallback));
  modal->setFindPrevCallback(std::move(findPrevCallback));
  modal->setReplaceCallback(std::move(replaceCallback));
  modal->setReplaceAllCallback(std::move(replaceAllCallback));
  modal->setCloseCallback(std::move(closeCallback));
  modalStack_.showModal("search");
}

void Layout::hideSearchModal() { modalStack_.hideModal("search"); }

void Layout::updateSearchMatchInfo(int currentMatch, int totalMatches) {
  if (auto *modal = modalStack_.getModalAs<SearchModal>("search")) {
    modal->setMatchInfo(currentMatch, totalMatches);
  }
}

void Layout::showGlobalSearchModal(
    std::function<void(const std::string &, bool, bool)> searchCallback,
    std::function<void(const std::string &, int, int)> openResultCallback) {
  auto *modal = modalStack_.getModalAs<GlobalSearchModal>("global_search");
  if (!modal)
    return;

  modal->setSearchCallback(std::move(searchCallback));
  modal->setOpenResultCallback(std::move(openResultCallback));
  modalStack_.showModal("global_search");
}

void Layout::hideGlobalSearchModal() { modalStack_.hideModal("global_search"); }

void Layout::setGlobalSearchResults(
    const std::vector<GlobalSearchResult> &results) {
  auto *modal = modalStack_.getModalAs<GlobalSearchModal>("global_search");
  if (modal) {
    std::vector<GlobalSearchModal::SearchResult> modalResults;
    for (const auto &r : results) {
      GlobalSearchModal::SearchResult mr;
      mr.filePath = r.filePath;
      mr.fileName = r.fileName;
      mr.line = r.line;
      mr.col = r.col;
      mr.lineContent = r.lineContent;
      mr.matchText = r.matchText;
      modalResults.push_back(mr);
    }
    modal->setResults(modalResults);
  }
}

void Layout::setGlobalSearching(bool searching) {
  if (auto *modal =
          modalStack_.getModalAs<GlobalSearchModal>("global_search")) {
    modal->setSearching(searching);
  }
}

void Layout::setShowLineNumbers(bool show) {
  if (editorView_) {
    editorView_->setShowLineNumbers(show);
  }
}

void Layout::setShowIndentation(bool show) {
  if (editorView_) {
    editorView_->setShowIndentation(show);
  }
}

void Layout::explorerUp() {
  if (explorerView_) {
    explorerView_->moveUp();
  }
}

void Layout::explorerDown() {
  if (explorerView_) {
    explorerView_->moveDown();
  }
}

void Layout::explorerToggleExpand(Workspace &workspace) {
  if (explorerView_) {
    explorerView_->toggleExpand(workspace);
  }
}

void Layout::explorerExpand(Workspace &workspace) {
  if (explorerView_) {
    explorerView_->expand(workspace);
  }
}

void Layout::explorerCollapse(Workspace &workspace) {
  if (explorerView_) {
    explorerView_->collapse(workspace);
  }
}

std::string Layout::explorerSelect(Workspace &workspace) {
  if (explorerView_) {
    return explorerView_->selectCurrent(workspace);
  }
  return "";
}

std::string Layout::explorerSelectedPath() const {
  if (explorerView_) {
    return explorerView_->selectedPath();
  }
  return "";
}

bool Layout::explorerSelectedIsDirectory() const {
  if (explorerView_) {
    return explorerView_->selectedIsDirectory();
  }
  return false;
}

void Layout::showConfirmModal(const std::string &message,
                              std::function<void(ConfirmResult)> callback) {
  auto *modal = modalStack_.getModalAs<ConfirmModal>("confirm");
  if (!modal)
    return;

  modal->setMessage(message);
  modal->setResultCallback([callback](ConfirmModal::Result result) {
    if (callback) {
      callback(static_cast<ConfirmResult>(result));
    }
  });
  modalStack_.showModal("confirm");
}

void Layout::hideConfirmModal() { modalStack_.hideModal("confirm"); }

} // namespace zacta
