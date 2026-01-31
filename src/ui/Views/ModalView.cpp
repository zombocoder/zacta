#include "ui/Views/ModalView.hpp"
#include "core/Config.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"
#include <algorithm>
#include <set>

namespace zacta {

using namespace config;
using namespace strings;

ModalView::ModalView(const std::string &title) : title_(title) {}

void ModalView::render(Renderer &renderer, int screenWidth, int screenHeight) {
  if (!visible_)
    return;

  // Calculate modal size
  int modalWidth = std::clamp(screenWidth * modal::WIDTH_PERCENT / 100,
                              modal::MIN_WIDTH, modal::MAX_WIDTH);
  int modalHeight = std::clamp(screenHeight * modal::HEIGHT_PERCENT / 100,
                               modal::MIN_HEIGHT, modal::MAX_HEIGHT);

  Rect bounds =
      calculateBounds(screenWidth, screenHeight, modalWidth, modalHeight);

  // Draw modal background - fill entire area row by row to ensure coverage
  Style bgStyle;
  bgStyle.bg = theme::modal::background();
  bgStyle.fg = theme::modal::foreground();

  // Explicitly clear each row of the modal to prevent bleeding
  std::string fullRow(bounds.width, ' ');
  for (int row = 0; row < bounds.height; ++row) {
    renderer.drawText(bounds.x, bounds.y + row, fullRow, bgStyle);
  }

  // Draw border
  Style borderStyle;
  borderStyle.fg = theme::modal::border();
  borderStyle.bg = theme::modal::background();
  renderer.drawBox(bounds, borderStyle);

  // Draw title bar
  Style titleStyle;
  titleStyle.fg = theme::modal::titleFg();
  titleStyle.bg = theme::modal::titleBg();
  titleStyle.bold = true;

  std::string titleBar = " " + title_ + " ";
  int titleX =
      bounds.x + (bounds.width - static_cast<int>(titleBar.length())) / 2;
  renderer.drawText(titleX, bounds.y, titleBar, titleStyle);

  // Draw close hint
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::modal::background();
  renderer.drawText(bounds.x + modal::PADDING_X, bounds.y + bounds.height - 1,
                    hints::MODAL_CLOSE, hintStyle);

  // Render content in inner area
  Rect contentArea = {bounds.x + modal::PADDING_X, bounds.y + modal::PADDING_Y,
                      bounds.width - modal::CONTENT_INSET,
                      bounds.height - modal::CONTENT_INSET};
  renderContent(renderer, contentArea);
}

bool ModalView::handleKey(const KeyEvent &event) {
  if (event.key == Key::Escape) {
    hide();
    return true;
  }
  return false;
}

Rect ModalView::calculateBounds(int screenWidth, int screenHeight,
                                int modalWidth, int modalHeight) {
  int x = (screenWidth - modalWidth) / 2;
  int y = (screenHeight - modalHeight) / 2;
  return {x, y, modalWidth, modalHeight};
}

// KeybindingsModal implementation

KeybindingsModal::KeybindingsModal() : ModalView(titles::KEYBINDINGS) {}

void KeybindingsModal::setBindings(
    const std::vector<std::pair<std::string, std::string>> &bindings) {
  bindings_ = bindings;
}

bool KeybindingsModal::handleKey(const KeyEvent &event) {
  // Handle scrolling
  if (event.key == Key::Up ||
      (event.key == Key::Char && event.character == 'k')) {
    if (scrollOffset_ > 0)
      scrollOffset_--;
    return true;
  }
  if (event.key == Key::Down ||
      (event.key == Key::Char && event.character == 'j')) {
    scrollOffset_++;
    return true;
  }
  if (event.key == Key::PageUp) {
    scrollOffset_ = std::max(0, scrollOffset_ - modal::PAGE_SCROLL_LINES);
    return true;
  }
  if (event.key == Key::PageDown) {
    scrollOffset_ += modal::PAGE_SCROLL_LINES;
    return true;
  }

  // F1 also closes the modal
  if (event.key == Key::F1) {
    hide();
    return true;
  }

  return ModalView::handleKey(event);
}

void KeybindingsModal::renderContent(Renderer &renderer,
                                     const Rect &contentArea) {
  Style headerStyle;
  headerStyle.fg = theme::modal::keybindings::header();
  headerStyle.bold = true;

  Style keyStyle;
  keyStyle.fg = theme::modal::keybindings::key();

  Style cmdStyle;
  cmdStyle.fg = theme::modal::keybindings::command();

  Style sectionStyle;
  sectionStyle.fg = theme::modal::keybindings::section();
  sectionStyle.bold = true;

  // Group bindings by category
  struct Section {
    std::string name;
    std::vector<std::pair<std::string, std::string>> bindings;
  };

  std::vector<Section> sections = {
      {categories::APPLICATION, {}}, {categories::FILE, {}},
      {categories::TAB, {}},         {categories::PANE, {}},
      {categories::NAVIGATION, {}},  {categories::EDITING, {}},
      {categories::EXPLORER, {}},    {categories::OTHER, {}}};

  for (const auto &[key, cmd] : bindings_) {
    if (cmd.find("app.") == 0)
      sections[0].bindings.push_back({key, cmd});
    else if (cmd.find("file.") == 0)
      sections[1].bindings.push_back({key, cmd});
    else if (cmd.find("tab.") == 0)
      sections[2].bindings.push_back({key, cmd});
    else if (cmd.find("pane.") == 0 || cmd.find("explorer.toggle") == 0)
      sections[3].bindings.push_back({key, cmd});
    else if (cmd.find("cursor.") == 0)
      sections[4].bindings.push_back({key, cmd});
    else if (cmd.find("edit.") == 0)
      sections[5].bindings.push_back({key, cmd});
    else if (cmd.find("explorer.") == 0)
      sections[6].bindings.push_back({key, cmd});
    else
      sections[7].bindings.push_back({key, cmd});
  }

  int row = 0;
  int visibleRows = contentArea.height;

  auto drawRow = [&](const std::string &text, const Style &style) {
    if (row >= scrollOffset_ && row < scrollOffset_ + visibleRows) {
      int y = contentArea.y + (row - scrollOffset_);
      renderer.drawText(contentArea.x, y, text, style);
    }
    row++;
  };

  auto drawBinding = [&](const std::string &key, const std::string &cmd) {
    if (row >= scrollOffset_ && row < scrollOffset_ + visibleRows) {
      int y = contentArea.y + (row - scrollOffset_);
      // Key column
      std::string keyPadded = key;
      if (keyPadded.length() < keybindings::KEY_COLUMN_WIDTH)
        keyPadded += std::string(
            keybindings::KEY_COLUMN_WIDTH - keyPadded.length(), ' ');
      renderer.drawText(contentArea.x + modal::PADDING_X, y, keyPadded,
                        keyStyle);
      // Command column
      renderer.drawText(contentArea.x + keybindings::CMD_COLUMN_OFFSET, y, cmd,
                        cmdStyle);
    }
    row++;
  };

  for (const auto &section : sections) {
    if (section.bindings.empty())
      continue;

    drawRow("", Style::normal()); // Blank line
    drawRow(section.name, sectionStyle);
    drawRow(std::string(section.name.length(), '-'), sectionStyle);

    for (const auto &[key, cmd] : section.bindings) {
      drawBinding(key, cmd);
    }
  }

  // Clamp scroll offset
  int maxScroll = std::max(0, row - visibleRows);
  scrollOffset_ = std::min(scrollOffset_, maxScroll);
}

// CommandPaletteModal implementation

CommandPaletteModal::CommandPaletteModal()
    : ModalView(titles::COMMAND_PALETTE) {}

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
    // No match positions when no search
    for (size_t i = 0; i < allCommands_.size(); ++i) {
      matchPositions_.push_back({});
    }
  } else {
    // Convert search to lowercase for case-insensitive matching
    std::string searchLower = inputText_;
    std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(),
                   ::tolower);

    for (const auto &[name, desc] : allCommands_) {
      std::string nameLower = name;
      std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(),
                     ::tolower);

      // Fuzzy match: check if all characters appear in order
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
      // Adjust scroll to keep selection visible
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

  // Text input
  if (event.key == Key::Backspace) {
    if (!inputText_.empty() && cursorPos_ > 0) {
      inputText_.erase(cursorPos_ - 1, 1);
      cursorPos_--;
      updateFilteredCommands();
    }
    return true;
  }
  if (event.key == Key::Delete) {
    if (cursorPos_ < static_cast<int>(inputText_.size())) {
      inputText_.erase(cursorPos_, 1);
      updateFilteredCommands();
    }
    return true;
  }
  if (event.key == Key::Home) {
    cursorPos_ = 0;
    return true;
  }
  if (event.key == Key::End) {
    cursorPos_ = static_cast<int>(inputText_.size());
    return true;
  }
  if (event.key == Key::Left) {
    if (cursorPos_ > 0)
      cursorPos_--;
    return true;
  }
  if (event.key == Key::Right) {
    if (cursorPos_ < static_cast<int>(inputText_.size()))
      cursorPos_++;
    return true;
  }

  // Character input (only without modifiers, except Shift which is normal for
  // uppercase)
  if (event.key == Key::Char && event.character >= ascii::PRINTABLE_MIN &&
      event.character <= ascii::PRINTABLE_MAX &&
      !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    inputText_.insert(cursorPos_, 1, static_cast<char>(event.character));
    cursorPos_++;
    selectedIndex_ = 0; // Reset to first result
    scrollOffset_ = 0;
    updateFilteredCommands();
    return true;
  }

  // Tab for autocomplete (select first match)
  if (event.key == Key::Tab) {
    if (!filteredCommands_.empty()) {
      inputText_ = filteredCommands_[0].first;
      cursorPos_ = static_cast<int>(inputText_.size());
      updateFilteredCommands();
    }
    return true;
  }

  return ModalView::handleKey(event);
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

  // Draw modal background - fill entire area row by row to ensure coverage
  Style bgStyle;
  bgStyle.bg = theme::palette::background();
  bgStyle.fg = theme::modal::foreground();

  // Explicitly clear each row of the modal to prevent bleeding
  std::string fullRow(static_cast<size_t>(modalWidth), ' ');
  for (int row = 0; row < modalHeight; ++row) {
    renderer.drawText(x, y + row, fullRow, bgStyle);
  }

  // Draw border manually to ensure correct width
  Style borderStyle;
  borderStyle.fg = theme::palette::border();
  borderStyle.bg = theme::palette::background();

  // Top border
  std::string topBorder =
      "+" + std::string(static_cast<size_t>(modalWidth - 2), '-') + "+";
  renderer.drawText(x, y, topBorder, borderStyle);

  // Side borders
  for (int row = 1; row < modalHeight - 1; ++row) {
    renderer.drawChar(x, y + row, '|', borderStyle);
    renderer.drawChar(x + modalWidth - 1, y + row, '|', borderStyle);
  }

  // Bottom border - just draw corners, the middle is cleared by background
  renderer.drawChar(x, y + modalHeight - 1, '+', borderStyle);
  renderer.drawChar(x + modalWidth - 1, y + modalHeight - 1, '+', borderStyle);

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

  // Draw input background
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

  // Clear ALL visible rows first to prevent content bleeding through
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

    // Draw row background (selected or normal)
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

    // Draw description (truncated)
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
    // Show "more above" indicator
    renderer.drawText(contentArea.x + contentArea.width - 3, contentArea.y,
                      prompts::SCROLL_UP, scrollStyle);
  }
  if (scrollOffset_ + visibleRows < totalCommands) {
    // Show "more below" indicator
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

// GotoLineModal implementation

GotoLineModal::GotoLineModal() : ModalView(titles::GOTO_LINE) {}

void GotoLineModal::setGotoCallback(GotoCallback callback) {
  gotoCallback_ = std::move(callback);
}

void GotoLineModal::setCurrentLine(int line, int totalLines) {
  currentLine_ = line;
  totalLines_ = totalLines;
}

void GotoLineModal::reset() {
  inputText_.clear();
  cursorPos_ = 0;
}

void GotoLineModal::executeGoto() {
  if (inputText_.empty()) {
    hide();
    return;
  }

  try {
    int lineNumber = std::stoi(inputText_);
    if (lineNumber < 1)
      lineNumber = 1;
    if (lineNumber > totalLines_)
      lineNumber = totalLines_;

    hide();
    if (gotoCallback_) {
      gotoCallback_(lineNumber);
    }
  } catch (...) {
    // Invalid number, just hide
    hide();
  }
}

bool GotoLineModal::handleKey(const KeyEvent &event) {
  // Execute on Enter
  if (event.key == Key::Enter) {
    executeGoto();
    return true;
  }

  // Text input - only accept digits
  if (event.key == Key::Backspace) {
    if (!inputText_.empty() && cursorPos_ > 0) {
      inputText_.erase(cursorPos_ - 1, 1);
      cursorPos_--;
    }
    return true;
  }

  if (event.key == Key::Delete) {
    if (cursorPos_ < static_cast<int>(inputText_.size())) {
      inputText_.erase(cursorPos_, 1);
    }
    return true;
  }

  if (event.key == Key::Home) {
    cursorPos_ = 0;
    return true;
  }

  if (event.key == Key::End) {
    cursorPos_ = static_cast<int>(inputText_.size());
    return true;
  }

  if (event.key == Key::Left) {
    if (cursorPos_ > 0)
      cursorPos_--;
    return true;
  }

  if (event.key == Key::Right) {
    if (cursorPos_ < static_cast<int>(inputText_.size()))
      cursorPos_++;
    return true;
  }

  // Only accept digit characters
  if (event.key == Key::Char && event.character >= '0' &&
      event.character <= '9' && !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    // Limit input length
    if (inputText_.length() < 10) {
      inputText_.insert(cursorPos_, 1, static_cast<char>(event.character));
      cursorPos_++;
    }
    return true;
  }

  return ModalView::handleKey(event);
}

void GotoLineModal::render(Renderer &renderer, int screenWidth,
                           int screenHeight) {
  if (!visible_)
    return;

  // Small modal for goto line
  int modalWidth = 40;
  int modalHeight = 5;

  int x = (screenWidth - modalWidth) / 2;
  int y = screenHeight / 3;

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

  // Top border
  std::string topBorder =
      "+" + std::string(static_cast<size_t>(modalWidth - 2), '-') + "+";
  renderer.drawText(x, y, topBorder, borderStyle);

  // Side borders
  for (int row = 1; row < modalHeight - 1; ++row) {
    renderer.drawChar(x, y + row, '|', borderStyle);
    renderer.drawChar(x + modalWidth - 1, y + row, '|', borderStyle);
  }

  // Bottom border corners only
  renderer.drawChar(x, y + modalHeight - 1, '+', borderStyle);
  renderer.drawChar(x + modalWidth - 1, y + modalHeight - 1, '+', borderStyle);

  // Draw title
  Style titleStyle;
  titleStyle.fg = theme::palette::titleFg();
  titleStyle.bg = theme::palette::titleBg();
  titleStyle.bold = true;
  std::string titleBar = " " + title_ + " ";
  int titleX = x + (modalWidth - static_cast<int>(titleBar.length())) / 2;
  renderer.drawText(titleX, y, titleBar, titleStyle);

  // Draw prompt and input
  int inputY = y + 2;
  Style promptStyle;
  promptStyle.fg = theme::palette::prompt();
  promptStyle.bg = theme::palette::background();

  std::string prompt = "Line (1-" + std::to_string(totalLines_) + "): ";
  renderer.drawText(x + 2, inputY, prompt, promptStyle);

  // Draw input field background
  int inputX = x + 2 + static_cast<int>(prompt.length());
  int inputWidth = modalWidth - 4 - static_cast<int>(prompt.length());

  Style inputStyle;
  inputStyle.bg = theme::palette::inputBg();
  inputStyle.fg = theme::palette::inputFg();

  std::string inputBg(static_cast<size_t>(inputWidth), ' ');
  renderer.drawText(inputX, inputY, inputBg, inputStyle);

  // Draw input text
  renderer.drawText(inputX, inputY, inputText_, inputStyle);

  // Draw cursor
  int cursorX = inputX + cursorPos_;
  Style cursorStyle;
  cursorStyle.bg = theme::palette::cursorBg();
  cursorStyle.fg = theme::palette::cursorFg();
  char cursorChar = (cursorPos_ < static_cast<int>(inputText_.size()))
                        ? inputText_[cursorPos_]
                        : ' ';
  renderer.drawChar(cursorX, inputY, cursorChar, cursorStyle);

  // Draw hint
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();
  renderer.drawText(x + 2, y + modalHeight - 1, " Enter Go  Esc Cancel ",
                    hintStyle);
}

void GotoLineModal::renderContent(Renderer &renderer, const Rect &contentArea) {
  // Not used - we override render() directly
}

// ============================================================================
// TabSwitcherModal
// ============================================================================

TabSwitcherModal::TabSwitcherModal()
    : ModalView(strings::titles::COMMAND_PALETTE) { // Reuse title for now
  title_ = "Switch Tab";
}

void TabSwitcherModal::setTabs(
    const std::vector<std::pair<
        std::string, std::vector<std::pair<std::string, std::string>>>> &tabs,
    size_t currentTab, size_t currentBuffer) {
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

  // Handle printable characters for filtering
  if (event.key == Key::Char && event.character >= 32 &&
      event.character < 127) {
    inputText_.insert(static_cast<size_t>(cursorPos_), 1, event.character);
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
    renderer.drawChar(x, y + row, '|', borderStyle);
    renderer.drawChar(x + modalWidth - 1, y + row, '|', borderStyle);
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
  char cursorChar = (cursorPos_ < static_cast<int>(inputText_.size()))
                        ? inputText_[static_cast<size_t>(cursorPos_)]
                        : ' ';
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

void TabSwitcherModal::renderContent(Renderer &renderer,
                                     const Rect &contentArea) {
  // Not used - we override render() directly
}

// ============================================================================
// InputPromptModal
// ============================================================================

InputPromptModal::InputPromptModal() : ModalView("Input") {}

void InputPromptModal::setPrompt(const std::string &prompt) {
  prompt_ = prompt;
}

void InputPromptModal::setInitialValue(const std::string &value) {
  inputText_ = value;
  cursorPos_ = static_cast<int>(value.length());
}

void InputPromptModal::setSubmitCallback(SubmitCallback callback) {
  submitCallback_ = std::move(callback);
}

void InputPromptModal::reset() {
  inputText_.clear();
  cursorPos_ = 0;
}

void InputPromptModal::submit() {
  if (submitCallback_) {
    submitCallback_(inputText_);
  }
  hide();
}

bool InputPromptModal::handleKey(const KeyEvent &event) {
  if (!visible_)
    return false;

  if (event.key == Key::Escape) {
    hide();
    return true;
  }

  if (event.key == Key::Enter) {
    if (!inputText_.empty()) {
      submit();
    }
    return true;
  }

  if (event.key == Key::Backspace) {
    if (cursorPos_ > 0 && !inputText_.empty()) {
      inputText_.erase(static_cast<size_t>(cursorPos_ - 1), 1);
      cursorPos_--;
    }
    return true;
  }

  if (event.key == Key::Delete) {
    if (cursorPos_ < static_cast<int>(inputText_.size())) {
      inputText_.erase(static_cast<size_t>(cursorPos_), 1);
    }
    return true;
  }

  if (event.key == Key::Left) {
    if (cursorPos_ > 0)
      cursorPos_--;
    return true;
  }

  if (event.key == Key::Right) {
    if (cursorPos_ < static_cast<int>(inputText_.size()))
      cursorPos_++;
    return true;
  }

  if (event.key == Key::Home) {
    cursorPos_ = 0;
    return true;
  }

  if (event.key == Key::End) {
    cursorPos_ = static_cast<int>(inputText_.size());
    return true;
  }

  // Handle printable characters
  if (event.key == Key::Char && event.character >= 32 &&
      event.character < 127) {
    inputText_.insert(static_cast<size_t>(cursorPos_), 1, event.character);
    cursorPos_++;
    return true;
  }

  return true; // Consume all other keys when modal is visible
}

void InputPromptModal::render(Renderer &renderer, int screenWidth,
                              int screenHeight) {
  if (!visible_)
    return;

  // Make modal wider to fit long paths
  int modalWidth = std::min(80, screenWidth - 4);
  int modalHeight = 5;

  int x = (screenWidth - modalWidth) / 2;
  int y = screenHeight / 3;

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
    renderer.drawChar(x, y + row, '|', borderStyle);
    renderer.drawChar(x + modalWidth - 1, y + row, '|', borderStyle);
  }

  renderer.drawChar(x, y + modalHeight - 1, '+', borderStyle);
  renderer.drawChar(x + modalWidth - 1, y + modalHeight - 1, '+', borderStyle);
  for (int col = 1; col < modalWidth - 1; ++col) {
    renderer.drawChar(x + col, y + modalHeight - 1, '-', borderStyle);
  }

  // Draw title
  Style titleStyle;
  titleStyle.fg = theme::palette::titleFg();
  titleStyle.bg = theme::palette::titleBg();
  titleStyle.bold = true;

  std::string titleBar = " " + title_ + " ";
  int titleX = x + (modalWidth - static_cast<int>(titleBar.length())) / 2;
  renderer.drawText(titleX, y, titleBar, titleStyle);

  // Draw prompt and input
  int inputY = y + 2;
  Style promptStyle;
  promptStyle.fg = theme::palette::prompt();
  promptStyle.bg = theme::palette::background();

  renderer.drawText(x + 2, inputY, prompt_, promptStyle);

  // Draw input field background
  int inputX = x + 2 + static_cast<int>(prompt_.length());
  int inputWidth = modalWidth - 4 - static_cast<int>(prompt_.length());

  Style inputStyle;
  inputStyle.bg = theme::palette::inputBg();
  inputStyle.fg = theme::palette::inputFg();

  std::string inputBg(static_cast<size_t>(inputWidth), ' ');
  renderer.drawText(inputX, inputY, inputBg, inputStyle);

  // Draw input text (truncate if needed)
  std::string displayText = inputText_;
  if (static_cast<int>(displayText.length()) > inputWidth) {
    displayText = displayText.substr(0, static_cast<size_t>(inputWidth));
  }
  renderer.drawText(inputX, inputY, displayText, inputStyle);

  // Draw cursor
  int cursorX = inputX + std::min(cursorPos_, inputWidth - 1);
  Style cursorStyle;
  cursorStyle.bg = theme::palette::cursorBg();
  cursorStyle.fg = theme::palette::cursorFg();
  char cursorChar = (cursorPos_ < static_cast<int>(inputText_.size()))
                        ? inputText_[static_cast<size_t>(cursorPos_)]
                        : ' ';
  renderer.drawChar(cursorX, inputY, cursorChar, cursorStyle);

  // Draw hint
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();
  renderer.drawText(x + 2, y + modalHeight - 1, " Enter Submit  Esc Cancel ",
                    hintStyle);
}

void InputPromptModal::renderContent(Renderer &renderer,
                                     const Rect &contentArea) {
  // Not used - we override render() directly
}

// ============================================================================
// SearchModal
// ============================================================================

SearchModal::SearchModal() : ModalView("Find and Replace") {}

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

  // Enter to find next or execute search
  if (event.key == Key::Enter) {
    if (hasModifier(event.mods, Modifier::Shift)) {
      findPrev();
    } else {
      findNext();
    }
    return true;
  }

  // Ctrl+H to toggle replace
  if (event.key == Key::Char && event.character == 'h' &&
      hasModifier(event.mods, Modifier::Ctrl)) {
    showReplace_ = !showReplace_;
    if (showReplace_ && focusedField_ == FocusField::Search) {
      focusedField_ = FocusField::Replace;
    }
    return true;
  }

  // Ctrl+Enter or Ctrl+R to replace one
  if (showReplace_ && event.key == Key::Char && event.character == 'r' &&
      hasModifier(event.mods, Modifier::Ctrl)) {
    replaceOne();
    return true;
  }

  // Ctrl+Shift+R or Ctrl+A to replace all (using 'a' since Shift doesn't work
  // reliably)
  if (showReplace_ && event.key == Key::Char && event.character == 'a' &&
      hasModifier(event.mods, Modifier::Ctrl)) {
    replaceAll();
    return true;
  }

  // Toggle case sensitivity with Alt+C
  if (event.key == Key::Char && event.character == 'c' &&
      hasModifier(event.mods, Modifier::Alt)) {
    caseSensitive_ = !caseSensitive_;
    if (!searchText_.empty())
      executeSearch();
    return true;
  }

  // Toggle whole word with Alt+W
  if (event.key == Key::Char && event.character == 'w' &&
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

  // Handle printable characters
  if (event.key == Key::Char && event.character >= 32 &&
      event.character < 127 && !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    currentText.insert(static_cast<size_t>(currentCursor), 1, event.character);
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
    renderer.drawChar(x, y + row, '|', borderStyle);
    renderer.drawChar(x + modalWidth - 1, y + row, '|', borderStyle);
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
    char cursorChar = (searchCursorPos_ < static_cast<int>(searchText_.size()))
                          ? searchText_[static_cast<size_t>(searchCursorPos_)]
                          : ' ';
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
      char cursorChar =
          (replaceCursorPos_ < static_cast<int>(replaceText_.size()))
              ? replaceText_[static_cast<size_t>(replaceCursorPos_)]
              : ' ';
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

void SearchModal::renderContent(Renderer &renderer, const Rect &contentArea) {
  // Not used - we override render() directly
}

// ============================================================================
// GlobalSearchModal
// ============================================================================

GlobalSearchModal::GlobalSearchModal() : ModalView("Search in Files") {}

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
  if (event.key == Key::Char && event.character == 'c' &&
      hasModifier(event.mods, Modifier::Alt)) {
    caseSensitive_ = !caseSensitive_;
    return true;
  }

  // Toggle whole word with Alt+W
  if (event.key == Key::Char && event.character == 'w' &&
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

  // Handle printable characters
  if (event.key == Key::Char && event.character >= 32 &&
      event.character < 127 && !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    searchText_.insert(static_cast<size_t>(cursorPos_), 1, event.character);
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
    renderer.drawChar(x, y + row, '|', borderStyle);
    renderer.drawChar(x + modalWidth - 1, y + row, '|', borderStyle);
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
  char cursorChar = (cursorPos_ < static_cast<int>(searchText_.size()))
                        ? searchText_[static_cast<size_t>(cursorPos_)]
                        : ' ';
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

  Style lineNumStyle;
  lineNumStyle.fg = theme::palette::descFg();
  lineNumStyle.bg = theme::palette::normalBg();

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
          "..." + fileInfo.substr(fileInfo.length() - maxFileInfoLen + 3);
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

void GlobalSearchModal::renderContent(Renderer &renderer,
                                      const Rect &contentArea) {
  // Not used - we override render() directly
}

// ========================================================================
// ConfirmModal Implementation
// ========================================================================

ConfirmModal::ConfirmModal() : ModalView("Unsaved Changes") {}

void ConfirmModal::setMessage(const std::string &message) {
  message_ = message;
}

void ConfirmModal::setResultCallback(ResultCallback callback) {
  resultCallback_ = std::move(callback);
}

void ConfirmModal::reset() { selectedOption_ = 0; }

bool ConfirmModal::handleKey(const KeyEvent &event) {
  if (!visible_)
    return false;

  if (event.isChar()) {
    char c = event.character;
    // Shortcuts: S=Save, D=Don't Save, C/Esc=Cancel
    if (c == 's' || c == 'S') {
      if (resultCallback_) {
        resultCallback_(Result::Save);
      }
      hide();
      return true;
    } else if (c == 'd' || c == 'D') {
      if (resultCallback_) {
        resultCallback_(Result::DontSave);
      }
      hide();
      return true;
    } else if (c == 'c' || c == 'C') {
      if (resultCallback_) {
        resultCallback_(Result::Cancel);
      }
      hide();
      return true;
    }
  } else {
    switch (event.key) {
    case Key::Left:
      selectedOption_ = (selectedOption_ + 2) % 3;
      return true;

    case Key::Right:
      selectedOption_ = (selectedOption_ + 1) % 3;
      return true;

    case Key::Enter:
      if (resultCallback_) {
        resultCallback_(static_cast<Result>(selectedOption_));
      }
      hide();
      return true;

    case Key::Escape:
      if (resultCallback_) {
        resultCallback_(Result::Cancel);
      }
      hide();
      return true;

    default:
      break;
    }
  }

  return true; // Consume all keys when modal is visible
}

void ConfirmModal::render(Renderer &renderer, int screenWidth,
                          int screenHeight) {
  if (!visible_)
    return;

  // Calculate modal size - smaller for confirm dialog
  int modalWidth = std::min(50, screenWidth - 4);
  int modalHeight = 7;

  int x = (screenWidth - modalWidth) / 2;
  int y = (screenHeight - modalHeight) / 2;

  // Draw background
  Style bgStyle;
  bgStyle.bg = theme::modal::background();
  bgStyle.fg = theme::modal::foreground();

  std::string fullRow(static_cast<size_t>(modalWidth), ' ');
  for (int row = 0; row < modalHeight; ++row) {
    renderer.drawText(x, y + row, fullRow, bgStyle);
  }

  // Draw border
  Style borderStyle;
  borderStyle.fg = theme::modal::border();
  borderStyle.bg = theme::modal::background();
  Rect bounds{x, y, modalWidth, modalHeight};
  renderer.drawBox(bounds, borderStyle);

  // Draw title
  Style titleStyle;
  titleStyle.fg = theme::modal::titleFg();
  titleStyle.bg = theme::modal::titleBg();
  titleStyle.bold = true;
  renderer.drawText(x + 2, y, " " + title_ + " ", titleStyle);

  // Draw message
  Style textStyle;
  textStyle.fg = theme::modal::foreground();
  textStyle.bg = theme::modal::background();

  // Truncate message if needed
  std::string msg = message_;
  if (static_cast<int>(msg.length()) > modalWidth - 4) {
    msg = msg.substr(0, static_cast<size_t>(modalWidth - 7)) + "...";
  }
  renderer.drawText(x + 2, y + 2, msg, textStyle);

  // Draw buttons
  int buttonY = y + 4;
  int buttonWidth = 14;
  int totalButtonsWidth = buttonWidth * 3 + 4; // 3 buttons + 2 spaces between
  int buttonStartX = x + (modalWidth - totalButtonsWidth) / 2;

  std::vector<std::string> buttons = {"[S]ave", "[D]on't Save", "[C]ancel"};

  for (int i = 0; i < 3; ++i) {
    Style btnStyle;
    btnStyle.bg = theme::modal::background();

    if (i == selectedOption_) {
      btnStyle.reverse = true;
      btnStyle.bold = true;
    }

    // Center the button text
    std::string btn = buttons[static_cast<size_t>(i)];
    int padding = (buttonWidth - static_cast<int>(btn.length())) / 2;
    std::string paddedBtn =
        std::string(static_cast<size_t>(padding), ' ') + btn +
        std::string(static_cast<size_t>(buttonWidth - padding -
                                        static_cast<int>(btn.length())),
                    ' ');

    renderer.drawText(buttonStartX + i * (buttonWidth + 2), buttonY, paddedBtn,
                      btnStyle);
  }
}

void ConfirmModal::renderContent(Renderer &renderer, const Rect &contentArea) {
  // Not used - we override render() directly
}

} // namespace zacta
