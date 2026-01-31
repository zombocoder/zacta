#pragma once

#include "BaseModal.hpp"
#include <functional>
#include <string>

namespace zacta {

/**
 * Small modal for jumping to a specific line number.
 * Only accepts numeric input.
 */
class GotoLineModal : public BaseModal {
public:
  using GotoCallback = std::function<void(int lineNumber)>;

  GotoLineModal();

  // Set callback for when user confirms line number
  void setGotoCallback(GotoCallback callback);

  // Set current line for display
  void setCurrentLine(int line, int totalLines);

  // Handle keyboard input
  bool handleKey(const KeyEvent &event) override;

  // Custom rendering (smaller modal)
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset() override;

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void executeGoto();

  std::string inputText_;
  int cursorPos_{0};
  int currentLine_{1};
  int totalLines_{1};
  GotoCallback gotoCallback_;
};

} // namespace zacta
