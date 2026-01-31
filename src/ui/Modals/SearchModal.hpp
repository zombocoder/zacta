#pragma once

#include "BaseModal.hpp"
#include <functional>
#include <string>

namespace zacta {

/**
 * Search and Replace modal for in-buffer searching.
 * Supports case-sensitive and whole-word matching.
 */
class SearchModal : public BaseModal {
public:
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

  // Handle keyboard input
  bool handleKey(const KeyEvent &event) override;

  // Custom rendering
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset() override;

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

} // namespace zacta
