#include "CommandPaletteModal.hpp"
#include "core/Config.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"
#include <algorithm>
#include <set>

namespace zacta {

using namespace config;
using namespace strings;

CommandPaletteModal::CommandPaletteModal()
    : BaseModal(titles::COMMAND_PALETTE) {}

void CommandPaletteModal::setCommands(
    const std::vector<std::pair<std::string, std::string>> &commands) {
  allCommands_ = commands;
  // Sort commands alphabetically
  std::sort(allCommands_.begin(), allCommands_.end(),
            [](const auto &a, const auto &b) { return a.first < b.first; });
  updateFilteredCommands();
}

void CommandPaletteModal::setExecuteCallback(ExecuteCallback callback) {
  executeCallback_ = std::move(callback);
}

void CommandPaletteModal::reset() {
  BaseModal::reset();
  inputText_.clear();
  cursorPos_ = 0;
  selectedIndex_ = 0;
  scrollOffset_ = 0;
  updateFilteredCommands();
}

void CommandPaletteModal::updateFilteredCommands() {
  filteredCommands_.clear();
  matchPositions_.clear();

  if (inputText_.empty()) {
    filteredCommands_ = allCommands_;
    matchPositions_.resize(allCommands_.size());
  } else {
    // Fuzzy match - characters must appear in order
    std::string searchLower = inputText_;
    std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(),
                   ::tolower);

    for (const auto &[name, desc] : allCommands_) {
      std::string nameLower = name;
      std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(),
                     ::tolower);

      std::vector<size_t> positions;
      size_t searchIdx = 0;
      for (size_t i = 0; i < nameLower.size() && searchIdx < searchLower.size();
           ++i) {
        if (nameLower[i] == searchLower[searchIdx]) {
          positions.push_back(i);
          searchIdx++;
        }
      }
      bool matches = (searchIdx == searchLower.size());

      if (matches) {
        filteredCommands_.push_back({name, desc});
        matchPositions_.push_back(positions);
      }
    }
  }

  // Reset selection if out of bounds
  if (selectedIndex_ >= static_cast<int>(filteredCommands_.size())) {
    selectedIndex_ =
        std::max(0, static_cast<int>(filteredCommands_.size()) - 1);
  }
}

void CommandPaletteModal::executeSelected() {
  if (selectedIndex_ >= 0 &&
      selectedIndex_ < static_cast<int>(filteredCommands_.size())) {
    std::string command = filteredCommands_[selectedIndex_].first;
    hide();
    if (executeCallback_) {
      executeCallback_(command);
    }
  }
}

bool CommandPaletteModal::handleKey(const KeyEvent &event) {
  // Navigation
  if (event.key == Key::Up) {
    if (selectedIndex_ > 0) {
      selectedIndex_--;
      if (selectedIndex_ < scrollOffset_) {
        scrollOffset_ = selectedIndex_;
      }
    }
    return true;
  }
  if (event.key == Key::Down) {
    if (selectedIndex_ < static_cast<int>(filteredCommands_.size()) - 1) {
      selectedIndex_++;
    }
    return true;
  }
  if (event.key == Key::PageUp) {
    selectedIndex_ = std::max(0, selectedIndex_ - modal::PAGE_SCROLL_LINES);
    return true;
  }
  if (event.key == Key::PageDown) {
    selectedIndex_ = std::min(static_cast<int>(filteredCommands_.size()) - 1,
                              selectedIndex_ + modal::PAGE_SCROLL_LINES);
    return true;
  }

  // Execute selected command
  if (event.key == Key::Enter) {
    executeSelected();
    return true;
  }

  // Tab for autocomplete
  if (event.key == Key::Tab) {
    if (!filteredCommands_.empty()) {
      inputText_ = filteredCommands_[0].first;
      cursorPos_ = static_cast<int>(inputText_.size());
      updateFilteredCommands();
    }
    return true;
  }

  // Text input - use mixin but update filtered commands
  if (handleTextInput(event, inputText_, cursorPos_)) {
    selectedIndex_ = 0;
    scrollOffset_ = 0;
    updateFilteredCommands();
    return true;
  }

  return BaseModal::handleKey(event);
}

void CommandPaletteModal::render(Renderer &renderer, int screenWidth,
                                 int screenHeight) {
  if (!visible_)
    return;

  // Command palette is narrower and positioned near top
  int modalWidth = std::clamp(screenWidth * palette::WIDTH_PERCENT / 100,
                              palette::MIN_WIDTH, palette::MAX_WIDTH);
  int modalHeight = std::clamp(screenHeight * palette::HEIGHT_PERCENT / 100,
                               palette::MIN_HEIGHT, palette::MAX_HEIGHT);

  int x = (screenWidth - modalWidth) / 2;
  int y = screenHeight / palette::Y_POSITION_DIVISOR;

  Rect bounds = {x, y, modalWidth, modalHeight};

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

  renderer.drawChar(x, y + modalHeight - 1, "+", borderStyle);
  renderer.drawChar(x + modalWidth - 1, y + modalHeight - 1, "+", borderStyle);

  // Draw title
  Style titleStyle;
  titleStyle.fg = theme::palette::titleFg();
  titleStyle.bg = theme::palette::titleBg();
  titleStyle.bold = true;
  std::string titleBar = " " + title_ + " ";
  int titleX =
      bounds.x + (bounds.width - static_cast<int>(titleBar.length())) / 2;
  renderer.drawText(titleX, bounds.y, titleBar, titleStyle);

  // Draw input field
  int inputY = bounds.y + modal::PADDING_Y;
  Style inputBgStyle;
  inputBgStyle.bg = theme::palette::inputBg();
  inputBgStyle.fg = theme::palette::inputFg();

  std::string inputBg(bounds.width - modal::CONTENT_INSET, ' ');
  renderer.drawText(bounds.x + modal::PADDING_X, inputY, inputBg, inputBgStyle);

  // Draw prompt
  Style promptStyle;
  promptStyle.fg = theme::palette::prompt();
  promptStyle.bg = theme::palette::inputBg();
  renderer.drawText(bounds.x + modal::PADDING_X, inputY, prompts::INPUT_PROMPT,
                    promptStyle);

  // Draw input text
  int maxInputWidth =
      bounds.width - (modal::CONTENT_INSET + palette::INPUT_PADDING);
  std::string displayText = inputText_;
  if (static_cast<int>(displayText.length()) > maxInputWidth) {
    displayText = displayText.substr(displayText.length() - maxInputWidth);
  }
  renderer.drawText(bounds.x + palette::INPUT_PADDING, inputY, displayText,
                    inputBgStyle);

  // Draw cursor
  int cursorX =
      bounds.x + palette::INPUT_PADDING + std::min(cursorPos_, maxInputWidth);
  Style cursorStyle;
  cursorStyle.bg = theme::palette::cursorBg();
  cursorStyle.fg = theme::palette::cursorFg();
  char cursorChar = (cursorPos_ < static_cast<int>(inputText_.size()))
                        ? inputText_[cursorPos_]
                        : ' ';
  renderer.drawText(cursorX, inputY, std::string(1, cursorChar), cursorStyle);

  // Render content (command list)
  Rect contentArea = {
      bounds.x + modal::PADDING_X, bounds.y + modal::CONTENT_INSET,
      bounds.width - modal::CONTENT_INSET,
      bounds.height - (modal::CONTENT_INSET + modal::PADDING_Y)};
  renderContent(renderer, contentArea);

  // Draw hint
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();
  renderer.drawText(bounds.x + modal::PADDING_X, bounds.y + bounds.height - 1,
                    hints::PALETTE_NAV, hintStyle);
}

void CommandPaletteModal::renderContent(Renderer &renderer,
                                        const Rect &contentArea) {
  Style normalStyle;
  normalStyle.fg = theme::palette::normalFg();
  normalStyle.bg = theme::palette::normalBg();

  Style selectedStyle;
  selectedStyle.fg = theme::palette::selectedFg();
  selectedStyle.bg = theme::palette::selectedBg();
  selectedStyle.bold = true;

  Style matchStyle;
  matchStyle.fg = theme::palette::matchFg();
  matchStyle.bg = theme::palette::normalBg();
  matchStyle.bold = true;
  matchStyle.underline = true;

  Style selectedMatchStyle;
  selectedMatchStyle.fg = theme::palette::selectedMatchFg();
  selectedMatchStyle.bg = theme::palette::selectedBg();
  selectedMatchStyle.bold = true;
  selectedMatchStyle.underline = true;

  Style descStyle;
  descStyle.fg = theme::palette::descFg();
  descStyle.bg = theme::palette::normalBg();

  Style selectedDescStyle;
  selectedDescStyle.fg = theme::palette::selectedDescFg();
  selectedDescStyle.bg = theme::palette::selectedBg();

  Style indicatorStyle;
  indicatorStyle.fg = theme::palette::indicator();
  indicatorStyle.bg = theme::palette::selectedBg();
  indicatorStyle.bold = true;

  int visibleRows = contentArea.height;

  // Adjust scroll to keep selection visible
  if (selectedIndex_ < scrollOffset_) {
    scrollOffset_ = selectedIndex_;
  } else if (selectedIndex_ >= scrollOffset_ + visibleRows) {
    scrollOffset_ = selectedIndex_ - visibleRows + 1;
  }

  // Clear visible rows
  std::string clearRow(contentArea.width, ' ');
  for (int row = 0; row < visibleRows; ++row) {
    renderer.drawText(contentArea.x, contentArea.y + row, clearRow,
                      normalStyle);
  }

  int row = 0;
  for (int i = scrollOffset_;
       i < static_cast<int>(filteredCommands_.size()) && row < visibleRows;
       ++i, ++row) {
    int y = contentArea.y + row;
    bool isSelected = (i == selectedIndex_);

    const auto &[name, desc] = filteredCommands_[i];
    const auto &positions = (i < static_cast<int>(matchPositions_.size()))
                                ? matchPositions_[i]
                                : std::vector<size_t>{};

    // Draw row background
    Style bgStyle = isSelected ? selectedStyle : normalStyle;
    renderer.drawText(contentArea.x, y, clearRow, bgStyle);

    // Draw selection indicator
    if (isSelected) {
      renderer.drawText(contentArea.x, y, prompts::SELECTION_INDICATOR,
                        indicatorStyle);
    }

    // Draw command name with highlighted matches
    int nameX = contentArea.x + palette::INDICATOR_WIDTH;
    std::set<size_t> matchSet(positions.begin(), positions.end());

    for (size_t charIdx = 0; charIdx < name.size(); ++charIdx) {
      Style charStyle = bgStyle;
      if (matchSet.count(charIdx)) {
        charStyle = isSelected ? selectedMatchStyle : matchStyle;
      }
      renderer.drawText(nameX + static_cast<int>(charIdx), y,
                        std::string(1, name[charIdx]), charStyle);
    }

    // Draw description
    int descX = contentArea.x + palette::DESC_COLUMN_OFFSET;
    if (descX < contentArea.x + contentArea.width - 2) {
      int maxDescLen = contentArea.x + contentArea.width - descX - 1;
      std::string truncDesc = desc;
      if (static_cast<int>(truncDesc.length()) > maxDescLen) {
        truncDesc = truncDesc.substr(0, maxDescLen - 3) + "...";
      }
      Style dStyle = isSelected ? selectedDescStyle : descStyle;
      renderer.drawText(descX, y, truncDesc, dStyle);
    }
  }

  // Show "no results" message if empty
  if (filteredCommands_.empty()) {
    Style emptyStyle;
    emptyStyle.fg = theme::palette::descFg();
    emptyStyle.bg = theme::palette::normalBg();
    renderer.drawText(contentArea.x + palette::INDICATOR_WIDTH,
                      contentArea.y + 1, hints::NO_RESULTS, emptyStyle);
  }

  // Show scroll indicators
  Style scrollStyle;
  scrollStyle.fg = theme::palette::scrollHint();
  scrollStyle.bg = theme::palette::normalBg();

  int totalCommands = static_cast<int>(filteredCommands_.size());
  if (scrollOffset_ > 0) {
    renderer.drawText(contentArea.x + contentArea.width - 3, contentArea.y,
                      prompts::SCROLL_UP, scrollStyle);
  }
  if (scrollOffset_ + visibleRows < totalCommands) {
    renderer.drawText(contentArea.x + contentArea.width - 3,
                      contentArea.y + visibleRows - 1, prompts::SCROLL_DOWN,
                      scrollStyle);
  }

  // Show count
  std::string countStr =
      std::to_string(selectedIndex_ + 1) + "/" + std::to_string(totalCommands);
  renderer.drawText(contentArea.x + contentArea.width -
                        static_cast<int>(countStr.length()) - 1,
                    contentArea.y - 1, countStr, scrollStyle);
}

} // namespace zacta
