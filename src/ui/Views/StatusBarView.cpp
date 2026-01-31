#include "ui/Views/StatusBarView.hpp"
#include "app/Workspace.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "text/Buffer.hpp"

namespace zacta {

StatusBarView::StatusBarView() = default;
StatusBarView::~StatusBarView() = default;

void StatusBarView::render(Renderer &renderer, const Rect &bounds,
                           Workspace &workspace) {
  Style style;
  style.reverse = true;

  // Fill background
  std::string background(static_cast<size_t>(bounds.width), ' ');
  renderer.drawText(bounds.x, bounds.y, background, style);

  // Left side: filename and dirty indicator
  std::string left;
  auto buffer = workspace.currentBuffer();
  if (buffer) {
    left = buffer->name();
    if (buffer->isDirty()) {
      left += strings::editor::DIRTY_INDICATOR;
    }
  } else {
    left = strings::statusbar::NO_FILE;
  }

  // Right side: cursor position
  std::string right;
  if (buffer) {
    right = strings::statusbar::LINE_PREFIX +
            std::to_string(buffer->cursorLine() + 1) +
            strings::statusbar::COL_PREFIX +
            std::to_string(buffer->cursorCol() + 1);
  }

  // Tab info
  std::string tabInfo = strings::statusbar::TAB_PREFIX +
                        std::to_string(workspace.currentTabIndex() + 1) +
                        strings::statusbar::TAB_SEPARATOR +
                        std::to_string(workspace.tabs().size());

  // Draw left-aligned text
  renderer.drawText(bounds.x + 1, bounds.y, left, style);

  // Draw right-aligned text
  int rightX = bounds.x + bounds.width - static_cast<int>(right.length()) -
               static_cast<int>(tabInfo.length()) - 2;
  renderer.drawText(rightX, bounds.y, right, style);
  renderer.drawText(bounds.x + bounds.width -
                        static_cast<int>(tabInfo.length()) - 1,
                    bounds.y, tabInfo, style);

  // Show message if present (overrides normal status)
  if (!message_.empty()) {
    Style msgStyle = style;
    if (isError_) {
      msgStyle.fg = theme::statusbar::error();
    } else {
      msgStyle.fg = theme::statusbar::success();
    }
    renderer.drawText(bounds.x + 1, bounds.y, message_, msgStyle);
  }
}

void StatusBarView::setMessage(const std::string &message, bool isError) {
  message_ = message;
  isError_ = isError;
}

void StatusBarView::clearMessage() {
  message_.clear();
  isError_ = false;
}

} // namespace zacta
