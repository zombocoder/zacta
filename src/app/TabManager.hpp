#pragma once

#include <memory>
#include <string>
#include <vector>

namespace zacta {

class Buffer;

/**
 * Represents a tab containing one or more buffers.
 */
struct Tab {
  size_t id;
  std::string name;
  std::vector<std::shared_ptr<Buffer>> buffers;
  size_t activeBufferIndex{0};
};

/**
 * Manages tab state and navigation.
 * Tabs contain buffers, and this manager handles tab lifecycle
 * and switching between tabs.
 */
class TabManager {
public:
  TabManager();
  ~TabManager();

  // Tab lifecycle
  Tab &createTab();
  void closeTab(size_t tabId);

  // Tab navigation
  void switchToTab(size_t tabId);
  void nextTab();
  void prevTab();

  // Tab accessors
  Tab &currentTab();
  const Tab &currentTab() const;
  const std::vector<Tab> &tabs() const;
  std::vector<Tab> &tabsMutable();
  size_t currentTabIndex() const;

private:
  std::vector<Tab> tabs_;
  size_t currentTabIndex_{0};
  size_t nextTabId_{1};
};

} // namespace zacta
