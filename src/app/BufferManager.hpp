#pragma once

#include <memory>
#include <vector>

namespace zacta {

class Buffer;
struct Tab;

/**
 * Manages buffer lifecycle and lookup.
 * Buffers are stored within tabs, but BufferManager handles creation,
 * lookup, and dirty state tracking across all tabs.
 */
class BufferManager {
public:
  BufferManager();
  ~BufferManager();

  // Create a new buffer and add it to the given tab
  std::shared_ptr<Buffer> createBuffer(Tab &tab);

  // Get current buffer from the given tab
  std::shared_ptr<Buffer> currentBuffer(Tab &tab);
  std::shared_ptr<Buffer> currentBuffer(const Tab &tab) const;

  // Close the current buffer in the given tab
  void closeCurrentBuffer(Tab &tab);

  // Check if any buffer in any of the provided tabs has unsaved changes
  bool hasUnsavedChanges(const std::vector<Tab> &tabs) const;

private:
  size_t nextBufferId_{1};
};

} // namespace zacta
