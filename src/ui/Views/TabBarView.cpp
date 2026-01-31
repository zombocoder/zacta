#include "ui/Views/TabBarView.hpp"
#include "app/Workspace.hpp"
#include "core/Theme.hpp"
#include "text/Buffer.hpp"
#include <algorithm>

namespace zacta {

TabBarView::TabBarView() = default;
TabBarView::~TabBarView() = default;

void TabBarView::render(Renderer &renderer, const Rect &bounds,
                        Workspace &workspace) {
  // Fill background
  Style bgStyle;
  bgStyle.bg = Color::rgb(40, 40, 40);
  renderer.fillRect(bounds, " ", bgStyle);

  const auto &tabs = workspace.tabs();
  if (tabs.empty())
    return;

  size_t currentIdx = workspace.currentTabIndex();
  int x = bounds.x;

  for (size_t i = 0; i < tabs.size(); ++i) {
    const auto &tab = tabs[i];
    bool isActive = (i == currentIdx);

    // Get buffer name and dirty state
    std::string name = "Empty";
    bool dirty = false;

    if (!tab.buffers.empty() && tab.activeBufferIndex < tab.buffers.size()) {
      const auto &buffer = tab.buffers[tab.activeBufferIndex];
      if (buffer) {
        name = buffer->name();
        dirty = buffer->isDirty();
      }
    }

    // Calculate tab width (name + padding + possible dirty indicator)
    int tabWidth =
        static_cast<int>(name.length()) + 4; // 2 spaces padding on each side
    if (dirty)
      tabWidth += 2; // " *"

    // Don't render if we're past the bounds
    if (x + tabWidth > bounds.x + bounds.width) {
      // Show overflow indicator
      Style overflowStyle;
      overflowStyle.fg = Color::rgb(150, 150, 150);
      overflowStyle.bg = Color::rgb(40, 40, 40);
      renderer.drawText(bounds.x + bounds.width - 3, bounds.y, "...",
                        overflowStyle);
      break;
    }

    renderTab(renderer, x, bounds.y, name, isActive, dirty, tabWidth);
    x += tabWidth;

    // Separator between tabs
    if (i < tabs.size() - 1 && x < bounds.x + bounds.width) {
      Style sepStyle;
      sepStyle.fg = Color::rgb(80, 80, 80);
      sepStyle.bg = Color::rgb(40, 40, 40);
      renderer.drawChar(x, bounds.y, "|", sepStyle);
      x += 1;
    }
  }

  // Fill remaining space
  if (x < bounds.x + bounds.width) {
    int remaining = bounds.x + bounds.width - x;
    Style fillStyle;
    fillStyle.bg = Color::rgb(40, 40, 40);
    renderer.drawText(x, bounds.y,
                      std::string(static_cast<size_t>(remaining), ' '),
                      fillStyle);
  }
}

void TabBarView::renderTab(Renderer &renderer, int x, int y,
                           const std::string &name, bool active, bool dirty,
                           int maxWidth) {
  Style style;

  if (active) {
    // Active tab - highlighted
    style.fg = Color::rgb(255, 255, 255);
    style.bg = Color::rgb(60, 60, 60);
    style.bold = true;
  } else {
    // Inactive tab
    style.fg = Color::rgb(180, 180, 180);
    style.bg = Color::rgb(40, 40, 40);
  }

  // Build tab text: " name " or " name * "
  std::string tabText = " " + name;
  if (dirty) {
    tabText += " *";
  }
  tabText += " ";

  // Truncate if necessary
  if (static_cast<int>(tabText.length()) > maxWidth) {
    tabText = tabText.substr(0, static_cast<size_t>(maxWidth - 1)) + "~";
  }

  renderer.drawText(x, y, tabText, style);
}

} // namespace zacta
