#include "TabSwitcherModal.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"
#include <algorithm>

namespace zacta {

using namespace strings;

TabSwitcherModal::TabSwitcherModal() : BaseModal("Switch Tab") {}

void TabSwitcherModal::setTabs(
    const std::vector<std::pair<
        std::string, std::vector<std::pair<std::string, std::string>>>> &tabs,
    size_t, size_t) {
  allItems_.clear();
  for (size_t t = 0; t < tabs.size(); ++t) {
    const auto &[tabName, buffers] = tabs[t];
    for (size_t b = 0; b < buffers.size(); ++b) {
      BufferItem item;
      item.name = buffers[b].first;
      item.path = buffers[b].second;
      item.tabIndex = t;
      item.bufferIndex = b;
      allItems_.push_back(item);
    }
  }
  updateFilteredItems();
}

void TabSwitcherModal::setSwitchCallback(SwitchCallback callback) {
  switchCallback_ = std::move(callback);
}

void TabSwitcherModal::reset() {
  BaseModal::reset();
  inputText_.clear();
  cursorPos_ = 0;
  selectedIndex_ = 0;
  updateFilteredItems();
}

void TabSwitcherModal::updateFilteredItems() {
  filteredItems_.clear();

  if (inputText_.empty()) {
    filteredItems_ = allItems_;
  } else {
    std::string lowerInput = inputText_;
    std::transform(lowerInput.begin(), lowerInput.end(), lowerInput.begin(),
                   ::tolower);

    for (const auto &item : allItems_) {
      std::string lowerName = item.name;
      std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(),
                     ::tolower);
      std::string lowerPath = item.path;
      std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(),
                     ::tolower);

      if (lowerName.find(lowerInput) != std::string::npos ||
          lowerPath.find(lowerInput) != std::string::npos) {
        filteredItems_.push_back(item);
      }
    }
  }

  if (selectedIndex_ >= static_cast<int>(filteredItems_.size())) {
    selectedIndex_ = std::max(0, static_cast<int>(filteredItems_.size()) - 1);
  }
}

void TabSwitcherModal::switchToSelected() {
  if (filteredItems_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(filteredItems_.size())) {
    return;
  }

  const auto &item = filteredItems_[static_cast<size_t>(selectedIndex_)];
  if (switchCallback_) {
    switchCallback_(item.tabIndex, item.bufferIndex);
  }
  hide();
}

bool TabSwitcherModal::handleKey(const KeyEvent &event) {
  if (!visible_)
    return false;

  if (event.key == Key::Escape) {
    hide();
    return true;
  }

  if (event.key == Key::Enter) {
    switchToSelected();
    return true;
  }

  if (event.key == Key::Up) {
    if (selectedIndex_ > 0)
      selectedIndex_--;
    return true;
  }

  if (event.key == Key::Down) {
    if (selectedIndex_ < static_cast<int>(filteredItems_.size()) - 1)
      selectedIndex_++;
    return true;
  }

  if (event.key == Key::Backspace) {
    if (cursorPos_ > 0 && !inputText_.empty()) {
      inputText_.erase(static_cast<size_t>(cursorPos_ - 1), 1);
      cursorPos_--;
      updateFilteredItems();
    }
    return true;
  }

  // Handle printable characters for filtering (including UTF-8 multi-byte)
  if (event.key == Key::Char && !event.character.empty()) {
    inputText_.insert(static_cast<size_t>(cursorPos_), event.character);
    cursorPos_++;
    updateFilteredItems();
    return true;
  }

  return true;
}

void TabSwitcherModal::render(Renderer &renderer, int screenWidth,
                              int screenHeight) {
  if (!visible_)
    return;

  int modalWidth = 60;
  int modalHeight = 15;

  int x = (screenWidth - modalWidth) / 2;
  int y = (screenHeight - modalHeight) / 3;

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

  std::string titleBar = " " + title_ + " ";
  int titleX = x + (modalWidth - static_cast<int>(titleBar.length())) / 2;
  renderer.drawText(titleX, y, titleBar, titleStyle);

  // Draw input field
  int inputY = y + 1;
  Style inputBgStyle;
  inputBgStyle.bg = theme::palette::inputBg();
  inputBgStyle.fg = theme::palette::inputFg();

  std::string inputBg(static_cast<size_t>(modalWidth - 4), ' ');
  renderer.drawText(x + 2, inputY, inputBg, inputBgStyle);

  // Draw prompt and input text
  Style promptStyle;
  promptStyle.fg = theme::palette::prompt();
  promptStyle.bg = theme::palette::inputBg();
  renderer.drawText(x + 2, inputY, "> ", promptStyle);
  renderer.drawText(x + 4, inputY, inputText_, inputBgStyle);

  // Draw cursor
  int cursorX = x + 4 + cursorPos_;
  Style cursorStyle;
  cursorStyle.bg = theme::palette::cursorBg();
  cursorStyle.fg = theme::palette::cursorFg();
  std::string cursorChar =
      (cursorPos_ < static_cast<int>(inputText_.size()))
          ? std::string(1, inputText_[static_cast<size_t>(cursorPos_)])
          : " ";
  renderer.drawChar(cursorX, inputY, cursorChar, cursorStyle);

  // Draw list of buffers
  int listY = y + 3;
  int listHeight = modalHeight - 5;

  for (int i = 0; i < listHeight && i < static_cast<int>(filteredItems_.size());
       ++i) {
    const auto &item = filteredItems_[static_cast<size_t>(i)];
    bool isSelected = (i == selectedIndex_);

    Style itemStyle;
    if (isSelected) {
      itemStyle.bg = theme::palette::selectedBg();
      itemStyle.fg = theme::palette::selectedFg();
    } else {
      itemStyle.bg = theme::palette::normalBg();
      itemStyle.fg = theme::palette::normalFg();
    }

    // Clear the row
    std::string rowBg(static_cast<size_t>(modalWidth - 4), ' ');
    renderer.drawText(x + 2, listY + i, rowBg, itemStyle);

    // Draw buffer name
    std::string display = item.name;
    if (!item.path.empty() && item.path != item.name) {
      display += "  " + item.path;
    }
    if (static_cast<int>(display.length()) > modalWidth - 6) {
      display = display.substr(0, static_cast<size_t>(modalWidth - 9)) + "...";
    }
    renderer.drawText(x + 3, listY + i, display, itemStyle);
  }

  // Draw hint
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();
  renderer.drawText(x + 2, y + modalHeight - 1, " Enter Switch  Esc Close ",
                    hintStyle);
}

void TabSwitcherModal::renderContent(Renderer &, const Rect &) {
  // Not used - we override render() directly
}

} // namespace zacta
