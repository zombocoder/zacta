#pragma once

#include "ui/Renderer.hpp"
#include <string>

namespace zacta {

class Workspace;

class StatusBarView {
public:
  StatusBarView();
  ~StatusBarView();

  void render(Renderer &renderer, const Rect &bounds, Workspace &workspace);

  void setMessage(const std::string &message, bool isError = false);
  void clearMessage();

private:
  std::string message_;
  bool isError_{false};
};

} // namespace zacta
