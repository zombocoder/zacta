#pragma once

#include "ui/Renderer.hpp"
#include <string>

namespace zacta {

struct KeyEvent;

/**
 * Mixin class providing common text input field functionality.
 * Use via inheritance to add text input handling to modals.
 *
 * Handles: Backspace, Delete, Home, End, Left, Right, character input
 */
class InputFieldMixin {
public:
  virtual ~InputFieldMixin() = default;

protected:
  /**
   * Handle text input keys.
   * @param event The key event
   * @param text The text string to modify
   * @param cursorPos The cursor position (will be updated)
   * @return true if the key was handled, false otherwise
   */
  bool handleTextInput(const KeyEvent &event, std::string &text,
                       int &cursorPos);

  /**
   * Handle cursor movement keys only (no text modification).
   * @param event The key event
   * @param text The text string (for bounds checking)
   * @param cursorPos The cursor position (will be updated)
   * @return true if the key was handled, false otherwise
   */
  bool handleCursorMovement(const KeyEvent &event, const std::string &text,
                            int &cursorPos);

  /**
   * Render an input field with cursor.
   * @param renderer The renderer
   * @param x X position
   * @param y Y position
   * @param width Field width
   * @param text The text to display
   * @param cursorPos Current cursor position
   * @param focused Whether this field is focused (shows cursor)
   * @param style Style for the text
   */
  void renderInputField(Renderer &renderer, int x, int y, int width,
                        const std::string &text, int cursorPos, bool focused,
                        const Style &style);

  /**
   * Render an input field with label/prompt.
   * @param renderer The renderer
   * @param x X position
   * @param y Y position
   * @param width Total width
   * @param prompt The prompt/label text
   * @param text The input text
   * @param cursorPos Current cursor position
   * @param focused Whether this field is focused
   * @param promptStyle Style for the prompt
   * @param inputStyle Style for the input text
   */
  void renderInputFieldWithPrompt(Renderer &renderer, int x, int y, int width,
                                  const std::string &prompt,
                                  const std::string &text, int cursorPos,
                                  bool focused, const Style &promptStyle,
                                  const Style &inputStyle);
};

} // namespace zacta
