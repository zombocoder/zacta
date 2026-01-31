#include "ui/Views/ExplorerView.hpp"
#include "app/Workspace.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include <algorithm>
#include <functional>

namespace zacta {

ExplorerView::ExplorerView() = default;
ExplorerView::~ExplorerView() = default;

void ExplorerView::render(Renderer &renderer, const Rect &bounds,
                          Workspace &workspace, bool focused) {
  // Title bar
  Style titleStyle;
  titleStyle.bold = true;
  titleStyle.reverse = true;
  if (focused) {
    titleStyle.fg = Color::Cyan;
  }

  std::string title = strings::explorer::HEADER;

  // Pad title to fill width
  if (static_cast<int>(title.length()) < bounds.width) {
    title += std::string(
        static_cast<size_t>(bounds.width - static_cast<int>(title.length())),
        ' ');
  }
  renderer.drawText(bounds.x, bounds.y,
                    title.substr(0, static_cast<size_t>(bounds.width)),
                    titleStyle);

  int contentHeight = bounds.height - 1; // Minus title

  if (!workspace.isWorkspaceOpen()) {
    // Fill entire content area first
    for (int i = 1; i < bounds.height; ++i) {
      renderer.drawText(bounds.x, bounds.y + i,
                        std::string(static_cast<size_t>(bounds.width), ' '),
                        Style::normal());
    }

    // Then draw the "No folder open" message on top
    Style dimStyle;
    dimStyle.fg = theme::explorer::dimText();
    renderer.drawText(bounds.x + 1, bounds.y + 2, strings::explorer::NO_FOLDER,
                      dimStyle);
    return;
  }

  // Flatten tree for display
  flattenTree(workspace);

  // Ensure selected index is valid
  if (!flatNodes_.empty()) {
    selectedIndex_ =
        std::clamp(selectedIndex_, 0, static_cast<int>(flatNodes_.size()) - 1);
  }

  // Ensure selected item is visible
  if (selectedIndex_ < scrollOffset_) {
    scrollOffset_ = selectedIndex_;
  } else if (selectedIndex_ >= scrollOffset_ + contentHeight) {
    scrollOffset_ = selectedIndex_ - contentHeight + 1;
  }

  // Render visible nodes
  for (int i = 0; i < contentHeight; ++i) {
    int nodeIdx = scrollOffset_ + i;
    if (nodeIdx < static_cast<int>(flatNodes_.size())) {
      bool selected = (nodeIdx == selectedIndex_);
      renderNode(renderer, bounds, i + 1,
                 flatNodes_[static_cast<size_t>(nodeIdx)], selected);
    } else {
      // Fill empty rows beyond content
      renderer.drawText(bounds.x, bounds.y + i + 1,
                        std::string(static_cast<size_t>(bounds.width), ' '),
                        Style::normal());
    }
  }
}

void ExplorerView::moveUp() {
  if (selectedIndex_ > 0) {
    selectedIndex_--;
  }
}

void ExplorerView::moveDown() {
  if (selectedIndex_ < static_cast<int>(flatNodes_.size()) - 1) {
    selectedIndex_++;
  }
}

std::string ExplorerView::selectedPath() const {
  if (flatNodes_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(flatNodes_.size())) {
    return "";
  }
  return flatNodes_[static_cast<size_t>(selectedIndex_)].path;
}

bool ExplorerView::selectedIsDirectory() const {
  if (flatNodes_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(flatNodes_.size())) {
    return false;
  }
  return flatNodes_[static_cast<size_t>(selectedIndex_)].isDirectory;
}

void ExplorerView::toggleExpand(Workspace &workspace) {
  if (flatNodes_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(flatNodes_.size())) {
    return;
  }

  const FlatNode &node = flatNodes_[static_cast<size_t>(selectedIndex_)];
  if (node.isDirectory) {
    workspace.toggleNodeByPath(node.path);
  }
}

void ExplorerView::expand(Workspace &workspace) {
  if (flatNodes_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(flatNodes_.size())) {
    return;
  }

  const FlatNode &node = flatNodes_[static_cast<size_t>(selectedIndex_)];
  if (node.isDirectory && !node.expanded) {
    workspace.toggleNodeByPath(node.path);
  }
}

void ExplorerView::collapse(Workspace &workspace) {
  if (flatNodes_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(flatNodes_.size())) {
    return;
  }

  const FlatNode &node = flatNodes_[static_cast<size_t>(selectedIndex_)];
  if (node.isDirectory && node.expanded) {
    workspace.toggleNodeByPath(node.path);
  }
}

std::string ExplorerView::selectCurrent(Workspace &workspace) {
  if (flatNodes_.empty() || selectedIndex_ < 0 ||
      selectedIndex_ >= static_cast<int>(flatNodes_.size())) {
    return "";
  }

  const FlatNode &node = flatNodes_[static_cast<size_t>(selectedIndex_)];
  if (node.isDirectory) {
    // Toggle directory expansion
    workspace.toggleNodeByPath(node.path);
    return "";
  } else {
    // Return the file path to be opened
    return node.path;
  }
}

void ExplorerView::flattenTree(Workspace &workspace) {
  flatNodes_.clear();

  std::function<void(const Workspace::FileNode &, int)> flatten =
      [&](const Workspace::FileNode &node, int depth) {
        FlatNode flat;
        flat.name = node.name;
        flat.path = node.path.string();
        flat.isDirectory = node.isDirectory;
        flat.expanded = node.expanded;
        flat.depth = depth;
        flatNodes_.push_back(flat);

        if (node.isDirectory && node.expanded) {
          for (const auto &child : node.children) {
            flatten(child, depth + 1);
          }
        }
      };

  // Include root folder as the first item in the tree
  const auto &root = workspace.fileTree();
  flatten(root, 0);
}

void ExplorerView::renderNode(Renderer &renderer, const Rect &bounds, int row,
                              const FlatNode &node, bool selected) {
  Style style;
  if (selected) {
    style.reverse = true;
  }

  if (node.isDirectory) {
    style.bold = true;
    style.fg = Color::Cyan;
  }

  // Build display string with indentation
  std::string indent(static_cast<size_t>(node.depth * 2), ' ');
  std::string icon = node.isDirectory ? (node.expanded ? "v " : "> ") : "  ";
  std::string display = indent + icon + node.name;

  // Truncate if too long
  if (static_cast<int>(display.length()) > bounds.width) {
    display = display.substr(0, static_cast<size_t>(bounds.width - 1)) + "~";
  }

  // Pad to fill width for selection highlight
  if (selected && static_cast<int>(display.length()) < bounds.width) {
    display += std::string(
        static_cast<size_t>(bounds.width - static_cast<int>(display.length())),
        ' ');
  }

  renderer.drawText(bounds.x, bounds.y + row, display, style);
}

} // namespace zacta
