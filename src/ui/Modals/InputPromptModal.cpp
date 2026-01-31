#include "InputPromptModal.hpp"
#include "core/Config.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"

namespace zacta {

using namespace config;

InputPromptModal::InputPromptModal() : BaseModal("Input") {}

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
  BaseModal::reset();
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

  // Use mixin for text input handling
  if (handleTextInput(event, inputText_, cursorPos_)) {
    return true;
  }

  return false;
}

void InputPromptModal::render(Renderer &renderer, int screenWidth,
                              int screenHeight) {
  if (!visible_)
    return;

  // Medium-sized modal
  int modalWidth = 80;
  int modalHeight = 5;

  int x = (screenWidth - modalWidth) / 2;
  int y = screenHeight / 3;

  // Draw background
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

  // Draw prompt and input
  int inputY = y + 2;
  Style promptStyle;
  promptStyle.fg = theme::palette::prompt();
  promptStyle.bg = theme::palette::background();

  renderer.drawText(x + 2, inputY, prompt_, promptStyle);

  // Draw input field
  int inputX = x + 2 + static_cast<int>(prompt_.length());
  int inputWidth = modalWidth - 4 - static_cast<int>(prompt_.length());

  Style inputStyle;
  inputStyle.bg = theme::palette::inputBg();
  inputStyle.fg = theme::palette::inputFg();

  // Calculate visible portion of text if it's longer than input width
  int visibleStart = 0;
  if (cursorPos_ > inputWidth - 1) {
    visibleStart = cursorPos_ - inputWidth + 1;
  }

  std::string inputBg(static_cast<size_t>(inputWidth), ' ');
  renderer.drawText(inputX, inputY, inputBg, inputStyle);

  std::string visibleText = inputText_.substr(static_cast<size_t>(visibleStart),
                                              static_cast<size_t>(inputWidth));
  renderer.drawText(inputX, inputY, visibleText, inputStyle);

  // Draw cursor
  int cursorScreenX = inputX + cursorPos_ - visibleStart;
  if (cursorScreenX >= inputX && cursorScreenX < inputX + inputWidth) {
    Style cursorStyle;
    cursorStyle.bg = theme::palette::cursorBg();
    cursorStyle.fg = theme::palette::cursorFg();
    std::string cursorChar =
        (cursorPos_ < static_cast<int>(inputText_.size()))
            ? std::string(1, inputText_[static_cast<size_t>(cursorPos_)])
            : " ";
    renderer.drawChar(cursorScreenX, inputY, cursorChar, cursorStyle);
  }

  // Draw hint
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::palette::background();
  renderer.drawText(x + 2, y + modalHeight - 1, " Enter Submit  Esc Cancel ",
                    hintStyle);
}

void InputPromptModal::renderContent(Renderer &, const Rect &) {
  // Not used - we override render() directly
}

} // namespace zacta
