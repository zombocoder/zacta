#pragma once

#include "app/BufferManager.hpp"
#include "app/FileManager.hpp"
#include "app/TabManager.hpp"
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace zacta {

class Buffer;

/**
 * Workspace facade that coordinates buffer, tab, and file managers.
 * Provides a unified API for the editor while delegating to specialized
 * managers.
 */
class Workspace {
public:
  Workspace();
  ~Workspace();

  // File/folder operations
  void open(const std::string &path);
  void openFile(const std::string &filepath);
  void openFolder(const std::string &folderPath);

  // Buffer management (delegates to BufferManager)
  std::shared_ptr<Buffer> createBuffer();
  std::shared_ptr<Buffer> currentBuffer();
  const std::shared_ptr<Buffer> currentBuffer() const;
  void closeCurrentBuffer();

  // Tab management (delegates to TabManager)
  Tab &createTab();
  void closeTab(size_t tabId);
  void switchToTab(size_t tabId);
  void nextTab();
  void prevTab();
  Tab &currentTab();
  const Tab &currentTab() const;
  const std::vector<Tab> &tabs() const;
  size_t currentTabIndex() const;

  // Workspace state
  bool hasUnsavedChanges() const;
  std::optional<std::filesystem::path> rootPath() const;
  bool isWorkspaceOpen() const;

  // File explorer data (delegates to FileManager)
  using FileNode = FileManager::FileNode;

  const FileNode &fileTree() const;
  FileNode &fileTreeMutable();
  void refreshFileTree();
  void toggleNode(FileNode &node);
  bool toggleNodeByPath(const std::filesystem::path &path);
  FileNode *findNodeByPath(const std::filesystem::path &path);

  // File operations (delegates to FileManager)
  bool createFile(const std::filesystem::path &path);
  bool createFolder(const std::filesystem::path &path);
  bool deleteNode(const std::filesystem::path &path);
  bool renameNode(const std::filesystem::path &oldPath,
                  const std::filesystem::path &newPath);

  // Global search (delegates to FileManager)
  using GlobalSearchResult = FileManager::SearchResult;
  std::vector<GlobalSearchResult>
  searchInFiles(const std::string &query, bool caseSensitive, bool wholeWord);

  // Manager access (for advanced usage)
  BufferManager &bufferManager() { return bufferManager_; }
  TabManager &tabManager() { return tabManager_; }
  FileManager &fileManager() { return fileManager_; }

private:
  BufferManager bufferManager_;
  TabManager tabManager_;
  FileManager fileManager_;
};

} // namespace zacta
