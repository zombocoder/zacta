#include "app/BufferManager.hpp"
#include "app/TabManager.hpp"
#include "text/Buffer.hpp"

namespace zacta {

BufferManager::BufferManager() = default;
BufferManager::~BufferManager() = default;

std::shared_ptr<Buffer> BufferManager::createBuffer(Tab &tab) {
  auto buffer = std::make_shared<Buffer>(nextBufferId_++);
  tab.buffers.push_back(buffer);
  tab.activeBufferIndex = tab.buffers.size() - 1;
  return buffer;
}

std::shared_ptr<Buffer> BufferManager::currentBuffer(Tab &tab) {
  if (tab.buffers.empty())
    return nullptr;
  return tab.buffers[tab.activeBufferIndex];
}

std::shared_ptr<Buffer> BufferManager::currentBuffer(const Tab &tab) const {
  if (tab.buffers.empty())
    return nullptr;
  return tab.buffers[tab.activeBufferIndex];
}

void BufferManager::closeCurrentBuffer(Tab &tab) {
  if (tab.buffers.empty())
    return;

  tab.buffers.erase(tab.buffers.begin() +
                    static_cast<long>(tab.activeBufferIndex));

  if (tab.buffers.empty()) {
    tab.activeBufferIndex = 0;
  } else if (tab.activeBufferIndex >= tab.buffers.size()) {
    tab.activeBufferIndex = tab.buffers.size() - 1;
  }
}

bool BufferManager::hasUnsavedChanges(const std::vector<Tab> &tabs) const {
  for (const auto &tab : tabs) {
    for (const auto &buffer : tab.buffers) {
      if (buffer && buffer->isDirty()) {
        return true;
      }
    }
  }
  return false;
}

} // namespace zacta
