#pragma once

#include "BaseModal.hpp"
#include <functional>
#include <string>
#include <vector>

namespace zacta {

/**
 * Global search modal for searching across all files in the project.
 * Displays results with file names, line numbers, and content previews.
 */
class GlobalSearchModal : public BaseModal {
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

} // namespace zacta
