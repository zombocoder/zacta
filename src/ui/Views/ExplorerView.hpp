#pragma once

#include "ui/Renderer.hpp"
#include <string>
#include <vector>

namespace zacta {

class Workspace;

class ExplorerView {
public:
  ExplorerView();
  ~ExplorerView();

  void render(Renderer &renderer, const Rect &bounds, Workspace &workspace,
              bool focused);

  // Navigation
  void moveUp();
  void moveDown();
  void toggleExpand(Workspace &workspace);
  void expand(Workspace &workspace);
  void collapse(Workspace &workspace);
  std::string selectCurrent(Workspace &workspace); // Returns path of selected
                                                   // file, empty if directory

  // State
  int selectedIndex() const { return selectedIndex_; }
  void setSelectedIndex(int index) { selectedIndex_ = index; }

  // Get selected node info
  std::string selectedPath() const;
  bool selectedIsDirectory() const;

private:
  struct FlatNode {
    std::string name;
    std::string path;
    bool isDirectory;
    bool expanded;
    int depth;
  };

  void flattenTree(Workspace &workspace);
  void renderNode(Renderer &renderer, const Rect &bounds, int row,
                  const FlatNode &node, bool selected);

  std::vector<FlatNode> flatNodes_;
  int selectedIndex_{0};
  int scrollOffset_{0};
};

} // namespace zacta
