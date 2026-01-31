#pragma once

#include "IModal.hpp"
#include "ui/Renderer.hpp"
#include <string>

namespace zacta {

/**
 * Base class for modal dialogs with shared rendering utilities.
 * Provides common functionality for border drawing, backgrounds, and titles.
 */
class BaseModal : public IModal {
public:
  explicit BaseModal(const std::string &title);
  virtual ~BaseModal() = default;

  // IModal interface - visibility
  bool isVisible() const override { return visible_; }
  void show() override { visible_ = true; }
  void hide() override { visible_ = false; }
  void toggle() { visible_ = !visible_; }
  const std::string &title() const override { return title_; }

  // Default render implementation with border/background/title
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Default Escape key handling
  bool handleKey(const KeyEvent &event) override;

  // Default reset (subclasses should override and call base)
  void reset() override {}

protected:
  // Pure virtual - subclasses implement content rendering
  virtual void renderContent(Renderer &renderer, const Rect &contentArea) = 0;

  // Rendering helpers for subclasses
  void renderBackground(Renderer &renderer, const Rect &bounds);
  void renderBorder(Renderer &renderer, const Rect &bounds);
  void renderTitle(Renderer &renderer, const Rect &bounds);
  void renderHint(Renderer &renderer, const Rect &bounds,
                  const std::string &hint);

  // Calculate centered modal bounds
  Rect calculateBounds(int screenWidth, int screenHeight, int modalWidth,
                       int modalHeight);

  // Calculate modal bounds with custom size percentages
  Rect calculateCustomBounds(int screenWidth, int screenHeight,
                             int widthPercent, int heightPercent, int minWidth,
                             int maxWidth, int minHeight, int maxHeight);

  std::string title_;
  bool visible_{false};
  int scrollOffset_{0};
};

} // namespace zacta
