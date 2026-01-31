#pragma once

#include "BaseModal.hpp"
#include <string>
#include <utility>
#include <vector>

namespace zacta {

/**
 * Modal displaying keybindings organized by category.
 * Supports scrolling through the list with Up/Down/PageUp/PageDown.
 */
class KeybindingsModal : public BaseModal {
public:
  KeybindingsModal();

  // Set keybindings to display (key -> command pairs)
  void
  setBindings(const std::vector<std::pair<std::string, std::string>> &bindings);

  // Handle keyboard input
  bool handleKey(const KeyEvent &event) override;

  // Reset state
  void reset() override;

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  std::vector<std::pair<std::string, std::string>> bindings_;
};

} // namespace zacta
