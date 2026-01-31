#pragma once

#include "ui/Renderer.hpp"
#include <functional>
#include <string>
#include <vector>

namespace zacta {

class EditorApp;
class CommandRegistry;

// Base class for modal dialogs
class ModalView {
public:
  ModalView(const std::string &title);
  virtual ~ModalView() = default;

  virtual void render(Renderer &renderer, int screenWidth, int screenHeight);
  virtual bool handleKey(const struct KeyEvent &event);

  bool isVisible() const { return visible_; }
  void show() { visible_ = true; }
  void hide() { visible_ = false; }
  void toggle() { visible_ = !visible_; }

  const std::string &title() const { return title_; }

protected:
  virtual void renderContent(Renderer &renderer, const Rect &contentArea) = 0;

  // Helper to calculate centered modal bounds
  Rect calculateBounds(int screenWidth, int screenHeight, int modalWidth,
                       int modalHeight);

  std::string title_;
  bool visible_{false};
  int scrollOffset_{0};
};

// Keybindings help modal
class KeybindingsModal : public ModalView {
public:
  KeybindingsModal();

  void
  setBindings(const std::vector<std::pair<std::string, std::string>> &bindings);
  bool handleKey(const struct KeyEvent &event) override;

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  std::vector<std::pair<std::string, std::string>> bindings_; // key -> command
};

// Command palette modal with input and autocomplete
class CommandPaletteModal : public ModalView {
public:
  using ExecuteCallback = std::function<void(const std::string &)>;

  CommandPaletteModal();

  // Set available commands (name -> description)
  void
  setCommands(const std::vector<std::pair<std::string, std::string>> &commands);

  // Set callback for command execution
  void setExecuteCallback(ExecuteCallback callback);

  // Override to handle input
  bool handleKey(const struct KeyEvent &event) override;
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset();

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void updateFilteredCommands();
  void executeSelected();

  std::string inputText_;
  int cursorPos_{0};
  int selectedIndex_{0};
  std::vector<std::pair<std::string, std::string>>
      allCommands_; // name -> description
  std::vector<std::pair<std::string, std::string>>
      filteredCommands_; // filtered results
  std::vector<std::vector<size_t>>
      matchPositions_; // positions of matched chars
  ExecuteCallback executeCallback_;
};

// Go to Line modal with number input
class GotoLineModal : public ModalView {
public:
  using GotoCallback = std::function<void(int lineNumber)>;

  GotoLineModal();

  // Set callback for when user confirms line number
  void setGotoCallback(GotoCallback callback);

  // Set current line for display
  void setCurrentLine(int line, int totalLines);

  // Override to handle input
  bool handleKey(const struct KeyEvent &event) override;
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset();

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void executeGoto();

  std::string inputText_;
  int cursorPos_{0};
  int currentLine_{1};
  int totalLines_{1};
  GotoCallback gotoCallback_;
};

// Tab/buffer switcher modal
class TabSwitcherModal : public ModalView {
public:
  using SwitchCallback =
      std::function<void(size_t tabIndex, size_t bufferIndex)>;

  TabSwitcherModal();

  // Set the list of tabs with their buffers
  // Each entry: {tab name, [{buffer name, buffer path}, ...]}
  void setTabs(
      const std::vector<std::pair<
          std::string, std::vector<std::pair<std::string, std::string>>>> &tabs,
      size_t currentTab, size_t currentBuffer);

  // Set callback for when user selects a tab/buffer
  void setSwitchCallback(SwitchCallback callback);

  // Override to handle input
  bool handleKey(const struct KeyEvent &event) override;
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset();

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void switchToSelected();
  void updateFilteredItems();

  struct BufferItem {
    std::string name;
    std::string path;
    size_t tabIndex;
    size_t bufferIndex;
  };

  std::string inputText_;
  int cursorPos_{0};
  int selectedIndex_{0};
  std::vector<BufferItem> allItems_;
  std::vector<BufferItem> filteredItems_;
  SwitchCallback switchCallback_;
};

// Generic input prompt modal for text input (file names, etc.)
class InputPromptModal : public ModalView {
public:
  using SubmitCallback = std::function<void(const std::string &)>;

  InputPromptModal();

  // Set the prompt message
  void setPrompt(const std::string &prompt);

  // Set initial value
  void setInitialValue(const std::string &value);

  // Set callback for when user submits
  void setSubmitCallback(SubmitCallback callback);

  // Override to handle input
  bool handleKey(const struct KeyEvent &event) override;
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset();

  // Get current input value
  const std::string &value() const { return inputText_; }

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void submit();

  std::string prompt_;
  std::string inputText_;
  int cursorPos_{0};
  SubmitCallback submitCallback_;
};

// Search and Replace modal
class SearchModal : public ModalView {
public:
  // Callbacks for search operations
  using SearchCallback = std::function<void(
      const std::string &query, bool caseSensitive, bool wholeWord)>;
  using ReplaceCallback = std::function<void(const std::string &query,
                                             const std::string &replacement)>;
  using ReplaceAllCallback = std::function<void(
      const std::string &query, const std::string &replacement)>;
  using CloseCallback = std::function<void()>;

  SearchModal();

  // Set callbacks
  void setSearchCallback(SearchCallback callback);
  void setFindNextCallback(SearchCallback callback);
  void setFindPrevCallback(SearchCallback callback);
  void setReplaceCallback(ReplaceCallback callback);
  void setReplaceAllCallback(ReplaceAllCallback callback);
  void setCloseCallback(CloseCallback callback);

  // Set match info for display
  void setMatchInfo(int currentMatch, int totalMatches);

  // Override to handle input
  bool handleKey(const struct KeyEvent &event) override;
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset();

  // Get current search query
  const std::string &query() const { return searchText_; }

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  enum class FocusField { Search, Replace };

  void executeSearch();
  void findNext();
  void findPrev();
  void replaceOne();
  void replaceAll();

  std::string searchText_;
  std::string replaceText_;
  int searchCursorPos_{0};
  int replaceCursorPos_{0};
  FocusField focusedField_{FocusField::Search};
  bool showReplace_{false};
  bool caseSensitive_{false};
  bool wholeWord_{false};
  int currentMatch_{0};
  int totalMatches_{0};

  SearchCallback searchCallback_;
  SearchCallback findNextCallback_;
  SearchCallback findPrevCallback_;
  ReplaceCallback replaceCallback_;
  ReplaceAllCallback replaceAllCallback_;
  CloseCallback closeCallback_;
};

// Global search modal (search across all files in project)
class GlobalSearchModal : public ModalView {
public:
  struct SearchResult {
    std::string filePath;
    std::string fileName;
    int line;
    int col;
    std::string lineContent;
    std::string matchText;
  };

  using SearchCallback = std::function<void(
      const std::string &query, bool caseSensitive, bool wholeWord)>;
  using OpenResultCallback =
      std::function<void(const std::string &filePath, int line, int col)>;

  GlobalSearchModal();

  // Set callbacks
  void setSearchCallback(SearchCallback callback);
  void setOpenResultCallback(OpenResultCallback callback);

  // Set search results
  void setResults(const std::vector<SearchResult> &results);
  void setSearching(bool searching);

  // Override to handle input
  bool handleKey(const struct KeyEvent &event) override;
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset();

  // Get current search query
  const std::string &query() const { return searchText_; }

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void executeSearch();
  void openSelectedResult();

  std::string searchText_;
  int cursorPos_{0};
  int selectedIndex_{0};
  bool caseSensitive_{false};
  bool wholeWord_{false};
  bool searching_{false};
  std::vector<SearchResult> results_;

  SearchCallback searchCallback_;
  OpenResultCallback openResultCallback_;
};

// Confirmation dialog modal (Save/Don't Save/Cancel)
class ConfirmModal : public ModalView {
public:
  enum class Result { Save, DontSave, Cancel };

  using ResultCallback = std::function<void(Result)>;

  ConfirmModal();

  // Set the message to display
  void setMessage(const std::string &message);

  // Set callback for when user makes a choice
  void setResultCallback(ResultCallback callback);

  // Override to handle input
  bool handleKey(const struct KeyEvent &event) override;
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset();

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  std::string message_;
  int selectedOption_{0}; // 0=Save, 1=Don't Save, 2=Cancel
  ResultCallback resultCallback_;
};

} // namespace zacta
