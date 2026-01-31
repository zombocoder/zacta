#include "InputFieldMixin.hpp"
#include "core/Config.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"

namespace zacta {

using namespace config;

bool InputFieldMixin::handleTextInput(const KeyEvent &event, std::string &text,
                                      int &cursorPos) {
  // Backspace - delete character before cursor
  if (event.key == Key::Backspace) {
    if (!text.empty() && cursorPos > 0) {
      text.erase(static_cast<size_t>(cursorPos - 1), 1);
      cursorPos--;
    }
    return true;
  }

  // Delete - delete character at cursor
  if (event.key == Key::Delete) {
    if (cursorPos < static_cast<int>(text.size())) {
      text.erase(static_cast<size_t>(cursorPos), 1);
    }
    return true;
  }

  // Cursor movement
  if (handleCursorMovement(event, text, cursorPos)) {
    return true;
  }

  // Character input (only without Ctrl/Alt modifiers)
  // Accept all non-empty character strings (including UTF-8 multi-byte)
  if (event.key == Key::Char && !event.character.empty() &&
      !hasModifier(event.mods, Modifier::Ctrl) &&
      !hasModifier(event.mods, Modifier::Alt)) {
    text.insert(static_cast<size_t>(cursorPos), event.character);
    cursorPos++;
    return true;
  }

  return false;
}

bool InputFieldMixin::handleCursorMovement(const KeyEvent &event,
                                           const std::string &text,
                                           int &cursorPos) {
  // Home - move to start
  if (event.key == Key::Home) {
    cursorPos = 0;
    return true;
  }

  // End - move to end
  if (event.key == Key::End) {
    cursorPos = static_cast<int>(text.size());
    return true;
  }

  // Left - move one character left
  if (event.key == Key::Left) {
    if (cursorPos > 0)
      cursorPos--;
    return true;
  }

  // Right - move one character right
  if (event.key == Key::Right) {
    if (cursorPos < static_cast<int>(text.size()))
      cursorPos++;
    return true;
  }

  return false;
}

void InputFieldMixin::renderInputField(Renderer &renderer, int x, int y,
                                       int width, const std::string &text,
                                       int cursorPos, bool focused,
                                       const Style &style) {
  // Calculate visible portion of text if it's longer than width
  int visibleStart = 0;
  int visibleWidth = width;

  if (static_cast<int>(text.size()) > width) {
    // Scroll to keep cursor visible
    if (cursorPos > width - 1) {
      visibleStart = cursorPos - width + 1;
    }
  }

  // Draw text portion
  std::string visibleText = text.substr(static_cast<size_t>(visibleStart),
                                        static_cast<size_t>(visibleWidth));

  // Pad with spaces to fill width
  while (static_cast<int>(visibleText.size()) < width) {
    visibleText += ' ';
  }

  renderer.drawText(x, y, visibleText, style);

  // Draw cursor if focused
  if (focused) {
    int cursorX = x + cursorPos - visibleStart;
    if (cursorX >= x && cursorX < x + width) {
      Style cursorStyle = style;
      cursorStyle.reverse = true;

      char cursorChar = ' ';
      if (cursorPos < static_cast<int>(text.size())) {
        cursorChar = text[static_cast<size_t>(cursorPos)];
      }
      renderer.drawText(cursorX, y, std::string(1, cursorChar), cursorStyle);
    }
  }
}

void InputFieldMixin::renderInputFieldWithPrompt(
    Renderer &renderer, int x, int y, int width, const std::string &prompt,
    const std::string &text, int cursorPos, bool focused,
    const Style &promptStyle, const Style &inputStyle) {
  // Draw prompt
  renderer.drawText(x, y, prompt, promptStyle);

  // Draw input field after prompt
  int inputX = x + static_cast<int>(prompt.size());
  int inputWidth = width - static_cast<int>(prompt.size());

  if (inputWidth > 0) {
    renderInputField(renderer, inputX, y, inputWidth, text, cursorPos, focused,
                     inputStyle);
  }
}

} // namespace zacta
