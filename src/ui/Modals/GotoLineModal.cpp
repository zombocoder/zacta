#include "GotoLineModal.hpp"
#include "core/Config.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"

namespace zacta {

using namespace config;
using namespace strings;

GotoLineModal::GotoLineModal() : BaseModal(titles::GOTO_LINE) {}

void GotoLineModal::setGotoCallback(GotoCallback callback) {
  gotoCallback_ = std::move(callback);
}

void GotoLineModal::setCurrentLine(int line, int totalLines) {
  currentLine_ = line;
  totalLines_ = totalLines;
}

void GotoLineModal::reset() {
  BaseModal::reset();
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

  // Backspace
  if (event.key == Key::Backspace) {
    if (!inputText_.empty() && cursorPos_ > 0) {
      inputText_.erase(static_cast<size_t>(cursorPos_ - 1), 1);
      cursorPos_--;
    }
    return true;
  }

  // Delete
  if (event.key == Key::Delete) {
    if (cursorPos_ < static_cast<int>(inputText_.size())) {
      inputText_.erase(static_cast<size_t>(cursorPos_), 1);
    }
    return true;
  }

  // Cursor movement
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
  if (event.key == Key::Char && event.character.size() == 1 &&
      event.character[0] >= '0' && event.character[0] <= '9' &&
      !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    // Limit input length
    if (inputText_.length() < 10) {
      inputText_.insert(static_cast<size_t>(cursorPos_), event.character);
      cursorPos_++;
    }
    return true;
  }

  return BaseModal::handleKey(event);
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
  std::string cursorChar =
      (cursorPos_ < static_cast<int>(inputText_.size()))
          ? std::string(1, inputText_[static_cast<size_t>(cursorPos_)])
          : " ";
  renderer.drawChar(cursorX, inputY, cursorChar, cursorStyle);

  // Draw hint
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();
  renderer.drawText(x + 2, y + modalHeight - 1, " Enter Go  Esc Cancel ",
                    hintStyle);
}

void GotoLineModal::renderContent(Renderer &, const Rect &) {
  // Not used - we override render() directly
}

} // namespace zacta
