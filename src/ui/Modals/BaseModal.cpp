#include "BaseModal.hpp"
#include "core/Config.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"
#include <algorithm>

namespace zacta {

using namespace config;
using namespace strings;

BaseModal::BaseModal(const std::string &title) : title_(title) {}

void BaseModal::render(Renderer &renderer, int screenWidth, int screenHeight) {
  if (!visible_)
    return;

  // Calculate modal size using default config percentages
  int modalWidth = std::clamp(screenWidth * modal::WIDTH_PERCENT / 100,
                              modal::MIN_WIDTH, modal::MAX_WIDTH);
  int modalHeight = std::clamp(screenHeight * modal::HEIGHT_PERCENT / 100,
                               modal::MIN_HEIGHT, modal::MAX_HEIGHT);

  Rect bounds =
      calculateBounds(screenWidth, screenHeight, modalWidth, modalHeight);

  // Draw modal chrome
  renderBackground(renderer, bounds);
  renderBorder(renderer, bounds);
  renderTitle(renderer, bounds);
  renderHint(renderer, bounds, hints::MODAL_CLOSE);

  // Render content in inner area
  Rect contentArea = {bounds.x + modal::PADDING_X, bounds.y + modal::PADDING_Y,
                      bounds.width - modal::CONTENT_INSET,
                      bounds.height - modal::CONTENT_INSET};
  renderContent(renderer, contentArea);
}

bool BaseModal::handleKey(const KeyEvent &event) {
  if (event.key == Key::Escape) {
    hide();
    return true;
  }
  return false;
}

void BaseModal::renderBackground(Renderer &renderer, const Rect &bounds) {
  Style bgStyle;
  bgStyle.bg = theme::modal::background();
  bgStyle.fg = theme::modal::foreground();

  // Fill entire modal area row by row
  std::string fullRow(static_cast<size_t>(bounds.width), ' ');
  for (int row = 0; row < bounds.height; ++row) {
    renderer.drawText(bounds.x, bounds.y + row, fullRow, bgStyle);
  }
}

void BaseModal::renderBorder(Renderer &renderer, const Rect &bounds) {
  Style borderStyle;
  borderStyle.fg = theme::modal::border();
  borderStyle.bg = theme::modal::background();
  renderer.drawBox(bounds, borderStyle);
}

void BaseModal::renderTitle(Renderer &renderer, const Rect &bounds) {
  Style titleStyle;
  titleStyle.fg = theme::modal::titleFg();
  titleStyle.bg = theme::modal::titleBg();
  titleStyle.bold = true;

  std::string titleBar = " " + title_ + " ";
  int titleX =
      bounds.x + (bounds.width - static_cast<int>(titleBar.length())) / 2;
  renderer.drawText(titleX, bounds.y, titleBar, titleStyle);
}

void BaseModal::renderHint(Renderer &renderer, const Rect &bounds,
                           const std::string &hint) {
  Style hintStyle;
  hintStyle.fg = theme::modal::hint();
  hintStyle.bg = theme::modal::background();
  renderer.drawText(bounds.x + modal::PADDING_X, bounds.y + bounds.height - 1,
                    hint, hintStyle);
}

Rect BaseModal::calculateBounds(int screenWidth, int screenHeight,
                                int modalWidth, int modalHeight) {
  int x = (screenWidth - modalWidth) / 2;
  int y = (screenHeight - modalHeight) / 2;
  return {x, y, modalWidth, modalHeight};
}

Rect BaseModal::calculateCustomBounds(int screenWidth, int screenHeight,
                                      int widthPercent, int heightPercent,
                                      int minWidth, int maxWidth, int minHeight,
                                      int maxHeight) {
  int modalWidth =
      std::clamp(screenWidth * widthPercent / 100, minWidth, maxWidth);
  int modalHeight =
      std::clamp(screenHeight * heightPercent / 100, minHeight, maxHeight);
  return calculateBounds(screenWidth, screenHeight, modalWidth, modalHeight);
}

} // namespace zacta
