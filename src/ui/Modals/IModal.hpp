#pragma once

#include <string>

namespace zacta {

class Renderer;
struct KeyEvent;

/**
 * Interface for all modal dialogs.
 * Modals are overlay windows that capture user input.
 */
class IModal {
public:
  virtual ~IModal() = default;

  // Render the modal
  virtual void render(Renderer &renderer, int screenWidth,
                      int screenHeight) = 0;

  // Handle keyboard input, returns true if consumed
  virtual bool handleKey(const KeyEvent &event) = 0;

  // Visibility management
  virtual bool isVisible() const = 0;
  virtual void show() = 0;
  virtual void hide() = 0;

  // Reset modal state (called when showing)
  virtual void reset() = 0;

  // Get modal title
  virtual const std::string &title() const = 0;
};

} // namespace zacta
