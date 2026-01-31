#pragma once

#include "BaseModal.hpp"
#include <functional>
#include <string>

namespace zacta {

/**
 * Confirmation dialog modal with Save/Don't Save/Cancel options.
 * Used for prompting users about unsaved changes.
 */
class ConfirmModal : public BaseModal {
public:
  enum class Result { Save, DontSave, Cancel };

  using ResultCallback = std::function<void(Result)>;

  ConfirmModal();

  // Set the message to display
  void setMessage(const std::string &message);

  // Set callback for when user makes a choice
  void setResultCallback(ResultCallback callback);

  // Handle keyboard input
  bool handleKey(const KeyEvent &event) override;

  // Custom rendering
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset() override;

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  std::string message_;
  int selectedOption_{0}; // 0=Save, 1=Don't Save, 2=Cancel
  ResultCallback resultCallback_;
};

} // namespace zacta
