#pragma once

#include "ui/Modals/ModalStack.hpp"
#include "ui/Renderer.hpp"
#include <functional>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace zacta {

class Workspace;
class EditorView;
class ExplorerView;
class StatusBarView;
class TabBarView;
class CommandRegistry;
struct KeyEvent;

// Forward declare modal classes for typed access
class KeybindingsModal;
class CommandPaletteModal;
class GotoLineModal;
class InputPromptModal;
class TabSwitcherModal;
class SearchModal;
class GlobalSearchModal;
class ConfirmModal;

enum class SplitOrientation {
  Horizontal, // Left-Right split
  Vertical    // Top-Bottom split
};

enum class Context { Global, Editor, Explorer, Prompt };

// Forward declarations for tree nodes
struct LeafNode;
struct SplitNode;

using LayoutNode = std::variant<LeafNode, SplitNode>;

struct LeafNode {
  size_t paneId;
  size_t bufferId{0}; // Associated buffer, 0 = none
};

struct SplitNode {
  SplitOrientation orientation;
  float ratio{0.5f}; // Ratio of first child
  std::unique_ptr<LayoutNode> first;
  std::unique_ptr<LayoutNode> second;
};

struct Pane {
  size_t id;
  Rect bounds;
  bool focused{false};
};

class Layout {
public:
  Layout();
  ~Layout();

  // Rendering
  void render(Renderer &renderer, Workspace &workspace);

  // Layout management
  void splitVertical();
  void splitHorizontal();
  void closeCurrentPane();

  // Focus management
  void focusNext();
  void focusPrev();
  void focusPane(size_t paneId);
  size_t focusedPaneId() const;

  // Resize
  void resizeCurrentSplit(float delta);

  // Explorer panel
  void toggleExplorer();
  bool isExplorerVisible() const;

  // Context and focus
  Context currentContext() const;
  void focusExplorer();
  void focusEditor();
  void toggleFocus();
  bool isExplorerFocused() const;

  // Pane info
  Rect currentPaneBounds() const;
  size_t currentBufferId() const;
  void setCurrentBufferId(size_t bufferId);

  // Modal support
  void showKeybindingsModal();
  void hideModal();
  bool isModalVisible() const;
  bool handleModalKey(const KeyEvent &event);
  void updateKeybindingsModal(
      const std::vector<std::pair<std::string, std::string>> &bindings);

  // Command palette
  void
  showCommandPalette(CommandRegistry &registry,
                     std::function<void(const std::string &)> executeCallback);
  void hideCommandPalette();

  // Go to line
  void showGotoLine(int currentLine, int totalLines,
                    std::function<void(int)> gotoCallback);
  void hideGotoLine();

  // Input prompt
  void showInputPrompt(const std::string &title, const std::string &prompt,
                       const std::string &initialValue,
                       std::function<void(const std::string &)> callback);
  void hideInputPrompt();

  // Tab switcher
  void showTabSwitcher(
      const std::vector<std::pair<
          std::string, std::vector<std::pair<std::string, std::string>>>> &tabs,
      size_t currentTab, size_t currentBuffer,
      std::function<void(size_t, size_t)> switchCallback);
  void hideTabSwitcher();

  // Search modal
  void showSearchModal(
      std::function<void(const std::string &, bool, bool)> searchCallback,
      std::function<void(const std::string &, bool, bool)> findNextCallback,
      std::function<void(const std::string &, bool, bool)> findPrevCallback,
      std::function<void(const std::string &, const std::string &)>
          replaceCallback,
      std::function<void(const std::string &, const std::string &)>
          replaceAllCallback,
      std::function<void()> closeCallback);
  void hideSearchModal();
  void updateSearchMatchInfo(int currentMatch, int totalMatches);

  // Global search modal
  struct GlobalSearchResult {
    std::string filePath;
    std::string fileName;
    int line;
    int col;
    std::string lineContent;
    std::string matchText;
  };

  void showGlobalSearchModal(
      std::function<void(const std::string &, bool, bool)> searchCallback,
      std::function<void(const std::string &, int, int)> openResultCallback);
  void hideGlobalSearchModal();
  void setGlobalSearchResults(const std::vector<GlobalSearchResult> &results);
  void setGlobalSearching(bool searching);

  // Confirm modal (for unsaved changes)
  enum class ConfirmResult { Save, DontSave, Cancel };
  void showConfirmModal(const std::string &message,
                        std::function<void(ConfirmResult)> callback);
  void hideConfirmModal();

  // Editor options
  void setShowLineNumbers(bool show);
  void setShowIndentation(bool show);

  // Explorer navigation
  void explorerUp();
  void explorerDown();
  void explorerToggleExpand(Workspace &workspace);
  void explorerExpand(Workspace &workspace);
  void explorerCollapse(Workspace &workspace);
  std::string
  explorerSelect(Workspace &workspace); // Returns file path to open, or empty
  std::string explorerSelectedPath() const;
  bool explorerSelectedIsDirectory() const;

private:
  void computeLayout(int totalWidth, int totalHeight);
  void computeLayoutRecursive(LayoutNode &node, const Rect &bounds);
  Pane *findPane(size_t id);
  const Pane *findPane(size_t id) const;
  LayoutNode *findParentOf(size_t paneId, LayoutNode &node,
                           LayoutNode **parent);

  void renderNode(const LayoutNode &node, Renderer &renderer,
                  Workspace &workspace);
  void renderTabBar(Renderer &renderer, Workspace &workspace);
  void renderExplorer(Renderer &renderer, Workspace &workspace);
  void renderStatusBar(Renderer &renderer, Workspace &workspace);

  std::unique_ptr<LayoutNode> root_;
  std::vector<Pane> panes_;
  size_t focusedPaneId_{1};
  size_t nextPaneId_{1};

  bool explorerVisible_{true};
  bool explorerFocused_{false};
  int explorerWidth_{30};

  std::unique_ptr<EditorView> editorView_;
  std::unique_ptr<ExplorerView> explorerView_;
  std::unique_ptr<StatusBarView> statusBarView_;
  std::unique_ptr<TabBarView> tabBarView_;

  // Modal management via ModalStack
  ModalStack modalStack_;

  Rect tabBarBounds_;
  Rect explorerBounds_;
  Rect mainBounds_;
  Rect statusBarBounds_;
};

} // namespace zacta
