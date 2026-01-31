#include "GlobalSearchModal.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"
#include <algorithm>

namespace zacta {

GlobalSearchModal::GlobalSearchModal() : BaseModal("Search in Files") {}

void GlobalSearchModal::setSearchCallback(SearchCallback callback) {
  searchCallback_ = std::move(callback);
}

void GlobalSearchModal::setOpenResultCallback(OpenResultCallback callback) {
  openResultCallback_ = std::move(callback);
}

void GlobalSearchModal::setResults(const std::vector<SearchResult> &results) {
  results_ = results;
  searching_ = false;
  if (selectedIndex_ >= static_cast<int>(results_.size())) {
    selectedIndex_ = std::max(0, static_cast<int>(results_.size()) - 1);
  }
}

void GlobalSearchModal::setSearching(bool searching) {
  searching_ = searching;
  if (searching) {
    results_.clear();
    selectedIndex_ = 0;
  }
}

void GlobalSearchModal::reset() {
  BaseModal::reset();
  searchText_.clear();
  cursorPos_ = 0;
  selectedIndex_ = 0;
  results_.clear();
  searching_ = false;
}

void GlobalSearchModal::executeSearch() {
  if (!searchText_.empty() && searchCallback_) {
    searching_ = true;
    results_.clear();
    searchCallback_(searchText_, caseSensitive_, wholeWord_);
  }
}

void GlobalSearchModal::openSelectedResult() {
  if (results_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(results_.size())) {
    return;
  }

  const auto &result = results_[static_cast<size_t>(selectedIndex_)];
  if (openResultCallback_) {
    openResultCallback_(result.filePath, result.line, result.col);
  }
  hide();
}

bool GlobalSearchModal::handleKey(const KeyEvent &event) {
  if (!visible_)
    return false;

  // Escape to close
  if (event.key == Key::Escape) {
    hide();
    return true;
  }

  // Enter to search or open selected result
  if (event.key == Key::Enter) {
    if (results_.empty() && !searchText_.empty()) {
      executeSearch();
    } else {
      openSelectedResult();
    }
    return true;
  }

  // Navigation in results
  if (event.key == Key::Up) {
    if (selectedIndex_ > 0) {
      selectedIndex_--;
    }
    return true;
  }

  if (event.key == Key::Down) {
    if (selectedIndex_ < static_cast<int>(results_.size()) - 1) {
      selectedIndex_++;
    }
    return true;
  }

  if (event.key == Key::PageUp) {
    selectedIndex_ = std::max(0, selectedIndex_ - 10);
    return true;
  }

  if (event.key == Key::PageDown) {
    selectedIndex_ =
        std::min(static_cast<int>(results_.size()) - 1, selectedIndex_ + 10);
    return true;
  }

  // Toggle case sensitivity with Alt+C
  if (event.key == Key::Char && event.character == "c" &&
      hasModifier(event.mods, Modifier::Alt)) {
    caseSensitive_ = !caseSensitive_;
    return true;
  }

  // Toggle whole word with Alt+W
  if (event.key == Key::Char && event.character == "w" &&
      hasModifier(event.mods, Modifier::Alt)) {
    wholeWord_ = !wholeWord_;
    return true;
  }

  // Text editing
  if (event.key == Key::Backspace) {
    if (cursorPos_ > 0 && !searchText_.empty()) {
      searchText_.erase(static_cast<size_t>(cursorPos_ - 1), 1);
      cursorPos_--;
      results_.clear(); // Clear results when query changes
    }
    return true;
  }

  if (event.key == Key::Delete) {
    if (cursorPos_ < static_cast<int>(searchText_.size())) {
      searchText_.erase(static_cast<size_t>(cursorPos_), 1);
      results_.clear();
    }
    return true;
  }

  if (event.key == Key::Left) {
    if (cursorPos_ > 0)
      cursorPos_--;
    return true;
  }

  if (event.key == Key::Right) {
    if (cursorPos_ < static_cast<int>(searchText_.size()))
      cursorPos_++;
    return true;
  }

  if (event.key == Key::Home) {
    cursorPos_ = 0;
    return true;
  }

  if (event.key == Key::End) {
    cursorPos_ = static_cast<int>(searchText_.size());
    return true;
  }

  // Handle printable characters (including UTF-8 multi-byte)
  if (event.key == Key::Char && !event.character.empty() &&
      !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    searchText_.insert(static_cast<size_t>(cursorPos_), event.character);
    cursorPos_++;
    results_.clear(); // Clear results when query changes
    return true;
  }

  return true; // Consume all other keys
}

void GlobalSearchModal::render(Renderer &renderer, int screenWidth,
                               int screenHeight) {
  if (!visible_)
    return;

  int modalWidth = std::min(100, screenWidth - 10);
  int modalHeight = std::min(30, screenHeight - 6);

  int x = (screenWidth - modalWidth) / 2;
  int y = 2; // Near top of screen

  // Draw modal background
  Style bgStyle;
  bgStyle.bg = theme::palette::background();
  bgStyle.fg = theme::modal::foreground();

  std::string fullRow(static_cast<size_t>(modalWidth), ' ');
  for (int row = 0; row < modalHeight; ++row) {
    renderer.drawText(x, y + row, fullRow, bgStyle);
  }

  // Draw border
  Style borderStyle;
  borderStyle.fg = theme::palette::border();
  borderStyle.bg = theme::palette::background();

  std::string topBorder =
      "+" + std::string(static_cast<size_t>(modalWidth - 2), '-') + "+";
  renderer.drawText(x, y, topBorder, borderStyle);

  for (int row = 1; row < modalHeight - 1; ++row) {
    renderer.drawChar(x, y + row, "|", borderStyle);
    renderer.drawChar(x + modalWidth - 1, y + row, "|", borderStyle);
  }

  std::string bottomBorder =
      "+" + std::string(static_cast<size_t>(modalWidth - 2), '-') + "+";
  renderer.drawText(x, y + modalHeight - 1, bottomBorder, borderStyle);

  // Draw title
  Style titleStyle;
  titleStyle.fg = theme::palette::titleFg();
  titleStyle.bg = theme::palette::titleBg();
  titleStyle.bold = true;

  std::string titleText = " Search in Files ";
  int titleX = x + (modalWidth - static_cast<int>(titleText.length())) / 2;
  renderer.drawText(titleX, y, titleText, titleStyle);

  // Draw search field
  int searchY = y + 1;
  Style labelStyle;
  labelStyle.fg = theme::palette::prompt();
  labelStyle.bg = theme::palette::background();

  renderer.drawText(x + 2, searchY, "Search: ", labelStyle);

  // Search input field
  int inputX = x + 10;
  int inputWidth = modalWidth - 13;

  Style inputStyle;
  inputStyle.bg = theme::palette::inputBg();
  inputStyle.fg = theme::palette::inputFg();

  std::string inputBg(static_cast<size_t>(inputWidth), ' ');
  renderer.drawText(inputX, searchY, inputBg, inputStyle);
  renderer.drawText(inputX, searchY,
                    searchText_.substr(0, static_cast<size_t>(inputWidth)),
                    inputStyle);

  // Draw cursor
  int cursorX = inputX + std::min(cursorPos_, inputWidth - 1);
  Style cursorStyle;
  cursorStyle.bg = theme::palette::cursorBg();
  cursorStyle.fg = theme::palette::cursorFg();
  std::string cursorChar =
      (cursorPos_ < static_cast<int>(searchText_.size()))
          ? std::string(1, searchText_[static_cast<size_t>(cursorPos_)])
          : " ";
  renderer.drawChar(cursorX, searchY, cursorChar, cursorStyle);

  // Draw options row
  int optionsY = y + 2;
  Style optionStyle;
  optionStyle.fg = theme::palette::descFg();
  optionStyle.bg = theme::palette::background();

  Style activeOptionStyle;
  activeOptionStyle.fg = theme::palette::selectedFg();
  activeOptionStyle.bg = theme::palette::background();
  activeOptionStyle.bold = true;

  // Case sensitive toggle
  std::string caseLabel = caseSensitive_ ? "[x] Case" : "[ ] Case";
  renderer.drawText(x + 2, optionsY, caseLabel,
                    caseSensitive_ ? activeOptionStyle : optionStyle);

  // Whole word toggle
  std::string wordLabel = wholeWord_ ? "[x] Word" : "[ ] Word";
  renderer.drawText(x + 14, optionsY, wordLabel,
                    wholeWord_ ? activeOptionStyle : optionStyle);

  // Results count
  if (!results_.empty()) {
    std::string countStr = std::to_string(results_.size()) + " results";
    Style countStyle;
    countStyle.fg = theme::palette::descFg();
    countStyle.bg = theme::palette::background();
    renderer.drawText(x + modalWidth - static_cast<int>(countStr.length()) - 3,
                      optionsY, countStr, countStyle);
  } else if (searching_) {
    Style searchingStyle;
    searchingStyle.fg = theme::palette::descFg();
    searchingStyle.bg = theme::palette::background();
    renderer.drawText(x + modalWidth - 15, optionsY, "Searching...",
                      searchingStyle);
  }

  // Draw separator
  int separatorY = y + 3;
  std::string separator(static_cast<size_t>(modalWidth - 2), '-');
  renderer.drawText(x + 1, separatorY, separator, borderStyle);

  // Draw results
  int resultsY = y + 4;
  int resultsHeight = modalHeight - 6;

  // Adjust scroll to keep selection visible
  int scrollOffset = 0;
  if (selectedIndex_ >= resultsHeight) {
    scrollOffset = selectedIndex_ - resultsHeight + 1;
  }

  Style normalStyle;
  normalStyle.fg = theme::palette::normalFg();
  normalStyle.bg = theme::palette::normalBg();

  Style selectedStyle;
  selectedStyle.fg = theme::palette::selectedFg();
  selectedStyle.bg = theme::palette::selectedBg();

  Style fileStyle;
  fileStyle.fg = theme::palette::matchFg();
  fileStyle.bg = theme::palette::normalBg();

  for (int i = 0; i < resultsHeight &&
                  (i + scrollOffset) < static_cast<int>(results_.size());
       ++i) {
    int resultIdx = i + scrollOffset;
    const auto &result = results_[static_cast<size_t>(resultIdx)];
    bool isSelected = (resultIdx == selectedIndex_);

    int rowY = resultsY + i;
    Style rowStyle = isSelected ? selectedStyle : normalStyle;

    // Clear row
    renderer.drawText(x + 1, rowY,
                      std::string(static_cast<size_t>(modalWidth - 2), ' '),
                      rowStyle);

    // Selection indicator
    if (isSelected) {
      renderer.drawText(x + 1, rowY, "> ", rowStyle);
    }

    // File name and line number
    std::string fileInfo =
        result.fileName + ":" + std::to_string(result.line + 1);
    int maxFileInfoLen = 30;
    if (static_cast<int>(fileInfo.length()) > maxFileInfoLen) {
      fileInfo =
          "..." + fileInfo.substr(fileInfo.length() -
                                  static_cast<size_t>(maxFileInfoLen) + 3);
    }

    Style fileInfoStyle = isSelected ? selectedStyle : fileStyle;
    renderer.drawText(x + 3, rowY, fileInfo, fileInfoStyle);

    // Line content (truncated)
    int contentX = x + 3 + maxFileInfoLen + 2;
    int contentMaxLen = modalWidth - contentX - 2;
    if (contentMaxLen > 0) {
      std::string content = result.lineContent;
      // Trim leading whitespace
      size_t start = content.find_first_not_of(" \t");
      if (start != std::string::npos) {
        content = content.substr(start);
      }
      if (static_cast<int>(content.length()) > contentMaxLen) {
        content =
            content.substr(0, static_cast<size_t>(contentMaxLen - 3)) + "...";
      }
      renderer.drawText(contentX, rowY, content, rowStyle);
    }
  }

  // Show "no results" message if empty and not searching
  if (results_.empty() && !searching_ && !searchText_.empty()) {
    Style emptyStyle;
    emptyStyle.fg = theme::palette::descFg();
    emptyStyle.bg = theme::palette::normalBg();
    renderer.drawText(x + 3, resultsY + 1, "No results found", emptyStyle);
  } else if (searchText_.empty()) {
    Style emptyStyle;
    emptyStyle.fg = theme::palette::descFg();
    emptyStyle.bg = theme::palette::normalBg();
    renderer.drawText(x + 3, resultsY + 1, "Enter search term and press Enter",
                      emptyStyle);
  }

  // Draw hints
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();

  std::string hints = " Enter Search/Open  Up/Down Navigate  Alt+C Case  Alt+W "
                      "Word  Esc Close ";
  renderer.drawText(x + 2, y + modalHeight - 1, hints, hintStyle);
}

void GlobalSearchModal::renderContent(Renderer &, const Rect &) {
  // Not used - we override render() directly
}

} // namespace zacta
