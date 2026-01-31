#include "ConfirmModal.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"
#include <algorithm>
#include <vector>

namespace zacta {

ConfirmModal::ConfirmModal() : BaseModal("Unsaved Changes") {}

void ConfirmModal::setMessage(const std::string &message) {
  message_ = message;
}

void ConfirmModal::setResultCallback(ResultCallback callback) {
  resultCallback_ = std::move(callback);
}

void ConfirmModal::reset() {
  BaseModal::reset();
  selectedOption_ = 0;
}

bool ConfirmModal::handleKey(const KeyEvent &event) {
  if (!visible_)
    return false;

  if (event.isChar()) {
    const std::string &c = event.character;
    // Shortcuts: S=Save, D=Don't Save, C/Esc=Cancel
    if (c == "s" || c == "S") {
      if (resultCallback_) {
        resultCallback_(Result::Save);
      }
      hide();
      return true;
    } else if (c == "d" || c == "D") {
      if (resultCallback_) {
        resultCallback_(Result::DontSave);
      }
      hide();
      return true;
    } else if (c == "c" || c == "C") {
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

void ConfirmModal::renderContent(Renderer &, const Rect &) {
  // Not used - we override render() directly
}

} // namespace zacta
