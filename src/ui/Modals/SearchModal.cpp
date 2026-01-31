#include "SearchModal.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"

namespace zacta {

SearchModal::SearchModal() : BaseModal("Find and Replace") {}

void SearchModal::setSearchCallback(SearchCallback callback) {
  searchCallback_ = std::move(callback);
}

void SearchModal::setFindNextCallback(SearchCallback callback) {
  findNextCallback_ = std::move(callback);
}

void SearchModal::setFindPrevCallback(SearchCallback callback) {
  findPrevCallback_ = std::move(callback);
}

void SearchModal::setReplaceCallback(ReplaceCallback callback) {
  replaceCallback_ = std::move(callback);
}

void SearchModal::setReplaceAllCallback(ReplaceAllCallback callback) {
  replaceAllCallback_ = std::move(callback);
}

void SearchModal::setCloseCallback(CloseCallback callback) {
  closeCallback_ = std::move(callback);
}

void SearchModal::setMatchInfo(int currentMatch, int totalMatches) {
  currentMatch_ = currentMatch;
  totalMatches_ = totalMatches;
}

void SearchModal::reset() {
  BaseModal::reset();
  searchText_.clear();
  replaceText_.clear();
  searchCursorPos_ = 0;
  replaceCursorPos_ = 0;
  focusedField_ = FocusField::Search;
  currentMatch_ = 0;
  totalMatches_ = 0;
}

void SearchModal::executeSearch() {
  if (!searchText_.empty() && searchCallback_) {
    searchCallback_(searchText_, caseSensitive_, wholeWord_);
  }
}

void SearchModal::findNext() {
  if (!searchText_.empty() && findNextCallback_) {
    findNextCallback_(searchText_, caseSensitive_, wholeWord_);
  }
}

void SearchModal::findPrev() {
  if (!searchText_.empty() && findPrevCallback_) {
    findPrevCallback_(searchText_, caseSensitive_, wholeWord_);
  }
}

void SearchModal::replaceOne() {
  if (!searchText_.empty() && replaceCallback_) {
    replaceCallback_(searchText_, replaceText_);
  }
}

void SearchModal::replaceAll() {
  if (!searchText_.empty() && replaceAllCallback_) {
    replaceAllCallback_(searchText_, replaceText_);
  }
}

bool SearchModal::handleKey(const KeyEvent &event) {
  if (!visible_)
    return false;

  // Escape to close
  if (event.key == Key::Escape) {
    hide();
    if (closeCallback_)
      closeCallback_();
    return true;
  }

  // Tab to toggle replace field visibility or switch focus
  if (event.key == Key::Tab) {
    if (!showReplace_) {
      showReplace_ = true;
      focusedField_ = FocusField::Replace;
    } else {
      focusedField_ = (focusedField_ == FocusField::Search)
                          ? FocusField::Replace
                          : FocusField::Search;
    }
    return true;
  }

  // Enter to find next or find prev with shift
  if (event.key == Key::Enter) {
    if (hasModifier(event.mods, Modifier::Shift)) {
      findPrev();
    } else {
      findNext();
    }
    return true;
  }

  // Ctrl+H to toggle replace
  if (event.key == Key::Char && event.character == "h" &&
      hasModifier(event.mods, Modifier::Ctrl)) {
    showReplace_ = !showReplace_;
    if (showReplace_ && focusedField_ == FocusField::Search) {
      focusedField_ = FocusField::Replace;
    }
    return true;
  }

  // Ctrl+R to replace one
  if (showReplace_ && event.key == Key::Char && event.character == "r" &&
      hasModifier(event.mods, Modifier::Ctrl)) {
    replaceOne();
    return true;
  }

  // Ctrl+A to replace all
  if (showReplace_ && event.key == Key::Char && event.character == "a" &&
      hasModifier(event.mods, Modifier::Ctrl)) {
    replaceAll();
    return true;
  }

  // Toggle case sensitivity with Alt+C
  if (event.key == Key::Char && event.character == "c" &&
      hasModifier(event.mods, Modifier::Alt)) {
    caseSensitive_ = !caseSensitive_;
    if (!searchText_.empty())
      executeSearch();
    return true;
  }

  // Toggle whole word with Alt+W
  if (event.key == Key::Char && event.character == "w" &&
      hasModifier(event.mods, Modifier::Alt)) {
    wholeWord_ = !wholeWord_;
    if (!searchText_.empty())
      executeSearch();
    return true;
  }

  // Get current text and cursor based on focused field
  std::string &currentText =
      (focusedField_ == FocusField::Search) ? searchText_ : replaceText_;
  int &currentCursor = (focusedField_ == FocusField::Search)
                           ? searchCursorPos_
                           : replaceCursorPos_;

  // Text editing
  if (event.key == Key::Backspace) {
    if (currentCursor > 0 && !currentText.empty()) {
      currentText.erase(static_cast<size_t>(currentCursor - 1), 1);
      currentCursor--;
      if (focusedField_ == FocusField::Search && !searchText_.empty()) {
        executeSearch();
      }
    }
    return true;
  }

  if (event.key == Key::Delete) {
    if (currentCursor < static_cast<int>(currentText.size())) {
      currentText.erase(static_cast<size_t>(currentCursor), 1);
      if (focusedField_ == FocusField::Search && !searchText_.empty()) {
        executeSearch();
      }
    }
    return true;
  }

  if (event.key == Key::Left) {
    if (currentCursor > 0)
      currentCursor--;
    return true;
  }

  if (event.key == Key::Right) {
    if (currentCursor < static_cast<int>(currentText.size()))
      currentCursor++;
    return true;
  }

  if (event.key == Key::Home) {
    currentCursor = 0;
    return true;
  }

  if (event.key == Key::End) {
    currentCursor = static_cast<int>(currentText.size());
    return true;
  }

  // Up/Down to switch between search and replace fields
  if (event.key == Key::Up && showReplace_ &&
      focusedField_ == FocusField::Replace) {
    focusedField_ = FocusField::Search;
    return true;
  }

  if (event.key == Key::Down && showReplace_ &&
      focusedField_ == FocusField::Search) {
    focusedField_ = FocusField::Replace;
    return true;
  }

  // Handle printable characters (including UTF-8 multi-byte)
  if (event.key == Key::Char && !event.character.empty() &&
      !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    currentText.insert(static_cast<size_t>(currentCursor), event.character);
    currentCursor++;
    if (focusedField_ == FocusField::Search) {
      executeSearch();
    }
    return true;
  }

  return true; // Consume all other keys
}

void SearchModal::render(Renderer &renderer, int screenWidth,
                         int screenHeight) {
  if (!visible_)
    return;

  int modalWidth = 60;
  int modalHeight = showReplace_ ? 8 : 5;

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

  std::string titleText = showReplace_ ? " Find and Replace " : " Find ";
  int titleX = x + (modalWidth - static_cast<int>(titleText.length())) / 2;
  renderer.drawText(titleX, y, titleText, titleStyle);

  // Draw search field
  int searchY = y + 1;
  Style labelStyle;
  labelStyle.fg = theme::palette::prompt();
  labelStyle.bg = theme::palette::background();

  renderer.drawText(x + 2, searchY, "Find:    ", labelStyle);

  // Search input field
  int inputX = x + 11;
  int inputWidth = modalWidth - 14;

  Style inputStyle;
  inputStyle.bg = (focusedField_ == FocusField::Search)
                      ? theme::palette::inputBg()
                      : theme::palette::normalBg();
  inputStyle.fg = theme::palette::inputFg();

  std::string inputBg(static_cast<size_t>(inputWidth), ' ');
  renderer.drawText(inputX, searchY, inputBg, inputStyle);
  renderer.drawText(inputX, searchY,
                    searchText_.substr(0, static_cast<size_t>(inputWidth)),
                    inputStyle);

  // Draw cursor for search field
  if (focusedField_ == FocusField::Search) {
    int cursorX = inputX + std::min(searchCursorPos_, inputWidth - 1);
    Style cursorStyle;
    cursorStyle.bg = theme::palette::cursorBg();
    cursorStyle.fg = theme::palette::cursorFg();
    std::string cursorChar =
        (searchCursorPos_ < static_cast<int>(searchText_.size()))
            ? std::string(1, searchText_[static_cast<size_t>(searchCursorPos_)])
            : " ";
    renderer.drawChar(cursorX, searchY, cursorChar, cursorStyle);
  }

  // Draw match count
  if (totalMatches_ > 0) {
    Style matchStyle;
    matchStyle.fg = theme::palette::descFg();
    matchStyle.bg = theme::palette::background();
    std::string matchInfo =
        std::to_string(currentMatch_) + "/" + std::to_string(totalMatches_);
    renderer.drawText(x + modalWidth - static_cast<int>(matchInfo.length()) - 3,
                      searchY, matchInfo, matchStyle);
  } else if (!searchText_.empty()) {
    Style noMatchStyle;
    noMatchStyle.fg = Color(200, 80, 80); // Red for no matches
    noMatchStyle.bg = theme::palette::background();
    renderer.drawText(x + modalWidth - 12, searchY, "No matches", noMatchStyle);
  }

  // Draw replace field if visible
  if (showReplace_) {
    int replaceY = y + 2;
    renderer.drawText(x + 2, replaceY, "Replace: ", labelStyle);

    Style replaceInputStyle;
    replaceInputStyle.bg = (focusedField_ == FocusField::Replace)
                               ? theme::palette::inputBg()
                               : theme::palette::normalBg();
    replaceInputStyle.fg = theme::palette::inputFg();

    renderer.drawText(inputX, replaceY, inputBg, replaceInputStyle);
    renderer.drawText(inputX, replaceY,
                      replaceText_.substr(0, static_cast<size_t>(inputWidth)),
                      replaceInputStyle);

    // Draw cursor for replace field
    if (focusedField_ == FocusField::Replace) {
      int cursorX = inputX + std::min(replaceCursorPos_, inputWidth - 1);
      Style cursorStyle;
      cursorStyle.bg = theme::palette::cursorBg();
      cursorStyle.fg = theme::palette::cursorFg();
      std::string cursorChar =
          (replaceCursorPos_ < static_cast<int>(replaceText_.size()))
              ? std::string(
                    1, replaceText_[static_cast<size_t>(replaceCursorPos_)])
              : " ";
      renderer.drawChar(cursorX, replaceY, cursorChar, cursorStyle);
    }
  }

  // Draw options row
  int optionsY = showReplace_ ? y + 4 : y + 2;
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

  // Draw hints
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();

  std::string hints;
  if (showReplace_) {
    hints = " Enter Next  ^R Replace  ^A All  Tab Switch  Esc Close ";
  } else {
    hints = " Enter Next  Shift+Enter Prev  Tab Replace  Esc Close ";
  }
  renderer.drawText(x + 2, y + modalHeight - 1, hints, hintStyle);
}

void SearchModal::renderContent(Renderer &, const Rect &) {
  // Not used - we override render() directly
}

} // namespace zacta
