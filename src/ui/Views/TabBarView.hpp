#pragma once

#include "ui/Renderer.hpp"

namespace zacta {

class Workspace;

class TabBarView {
public:
  TabBarView();
  ~TabBarView();

  void render(Renderer &renderer, const Rect &bounds, Workspace &workspace);

  // Tab bar height (always 1 line)
  static constexpr int HEIGHT = 1;

private:
  void renderTab(Renderer &renderer, int x, int y, const std::string &name,
                 bool active, bool dirty, int maxWidth);
};

} // namespace zacta
