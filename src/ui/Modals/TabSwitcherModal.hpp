#pragma once

#include "BaseModal.hpp"
#include "InputFieldMixin.hpp"
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace zacta {

/**
 * Modal for switching between open tabs/buffers.
 * Supports filtering by name/path and keyboard navigation.
 */
class TabSwitcherModal : public BaseModal, protected InputFieldMixin {
public:
  using SwitchCallback =
      std::function<void(size_t tabIndex, size_t bufferIndex)>;

  TabSwitcherModal();

  // Set the list of tabs with their buffers
  // Each entry: {tab name, [{buffer name, buffer path}, ...]}
  void setTabs(
      const std::vector<std::pair<
          std::string, std::vector<std::pair<std::string, std::string>>>> &tabs,
      size_t currentTab, size_t currentBuffer);

  // Set callback for when user selects a tab/buffer
  void setSwitchCallback(SwitchCallback callback);

  // Handle keyboard input
  bool handleKey(const KeyEvent &event) override;

  // Custom rendering
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset() override;

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void switchToSelected();
  void updateFilteredItems();

  struct BufferItem {
    std::string name;
    std::string path;
    size_t tabIndex;
    size_t bufferIndex;
  };

  std::string inputText_;
  int cursorPos_{0};
  int selectedIndex_{0};
  std::vector<BufferItem> allItems_;
  std::vector<BufferItem> filteredItems_;
  SwitchCallback switchCallback_;
};

} // namespace zacta
