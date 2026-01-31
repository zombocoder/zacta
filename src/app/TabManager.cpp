#include "app/TabManager.hpp"
#include <algorithm>

namespace zacta {

TabManager::TabManager() = default;
TabManager::~TabManager() = default;

Tab &TabManager::createTab() {
  Tab tab;
  tab.id = nextTabId_++;
  tab.name = "Tab " + std::to_string(tab.id);
  tabs_.push_back(std::move(tab));
  currentTabIndex_ = tabs_.size() - 1;
  return tabs_.back();
}

void TabManager::closeTab(size_t tabId) {
  auto it = std::find_if(tabs_.begin(), tabs_.end(),
                         [tabId](const Tab &t) { return t.id == tabId; });

  if (it == tabs_.end())
    return;

  size_t index = static_cast<size_t>(std::distance(tabs_.begin(), it));
  tabs_.erase(it);

  if (tabs_.empty()) {
    // Will be handled by caller to create a new tab
    currentTabIndex_ = 0;
  } else if (currentTabIndex_ >= tabs_.size()) {
    currentTabIndex_ = tabs_.size() - 1;
  } else if (currentTabIndex_ > index) {
    currentTabIndex_--;
  }
}

void TabManager::switchToTab(size_t tabId) {
  for (size_t i = 0; i < tabs_.size(); ++i) {
    if (tabs_[i].id == tabId) {
      currentTabIndex_ = i;
      return;
    }
  }
}

void TabManager::nextTab() {
  if (tabs_.empty())
    return;
  currentTabIndex_ = (currentTabIndex_ + 1) % tabs_.size();
}

void TabManager::prevTab() {
  if (tabs_.empty())
    return;
  currentTabIndex_ = (currentTabIndex_ + tabs_.size() - 1) % tabs_.size();
}

Tab &TabManager::currentTab() { return tabs_[currentTabIndex_]; }

const Tab &TabManager::currentTab() const { return tabs_[currentTabIndex_]; }

const std::vector<Tab> &TabManager::tabs() const { return tabs_; }

std::vector<Tab> &TabManager::tabsMutable() { return tabs_; }

size_t TabManager::currentTabIndex() const { return currentTabIndex_; }

} // namespace zacta
