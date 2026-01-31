#pragma once

#include "BaseModal.hpp"
#include "InputFieldMixin.hpp"
#include <functional>
#include <string>

namespace zacta {

/**
 * Generic input prompt modal for text input (file names, paths, etc.).
 * Supports customizable prompt and initial value.
 */
class InputPromptModal : public BaseModal, protected InputFieldMixin {
public:
  using SubmitCallback = std::function<void(const std::string &)>;

  InputPromptModal();

  // Set the prompt message
  void setPrompt(const std::string &prompt);

  // Set initial value
  void setInitialValue(const std::string &value);

  // Set callback for when user submits
  void setSubmitCallback(SubmitCallback callback);

  // Handle keyboard input
  bool handleKey(const KeyEvent &event) override;

  // Custom rendering
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset() override;

  // Get current input value
  const std::string &value() const { return inputText_; }

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void submit();

  std::string prompt_;
  std::string inputText_;
  int cursorPos_{0};
  SubmitCallback submitCallback_;
};

} // namespace zacta
