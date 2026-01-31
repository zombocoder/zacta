#include "app/Workspace.hpp"
#include "text/Buffer.hpp"

namespace zacta {

Workspace::Workspace() {
  // Create initial empty tab with an empty buffer
  createTab();
}

Workspace::~Workspace() = default;

void Workspace::open(const std::string &path) {
  std::filesystem::path fsPath(path);

  if (std::filesystem::is_directory(fsPath)) {
    openFolder(path);
  } else if (std::filesystem::exists(fsPath)) {
    openFile(path);
  } else {
    // Create new file - check if we can reuse current empty buffer
    auto current = currentBuffer();
    if (current && !current->hasFilePath() && !current->isDirty() &&
        current->lineCount() == 1 && current->line(0).empty()) {
      current->setFilePath(fsPath);
      return;
    }

    auto buffer = createBuffer();
    buffer->setFilePath(fsPath);
  }
}

void Workspace::openFile(const std::string &filepath) {
  std::filesystem::path absPath = std::filesystem::absolute(filepath);

  // Check if file is already open in any buffer - switch to it if so
  const auto &allTabs = tabManager_.tabs();
  for (size_t t = 0; t < allTabs.size(); ++t) {
    const auto &tab = allTabs[t];
    for (size_t b = 0; b < tab.buffers.size(); ++b) {
      const auto &buf = tab.buffers[b];
      if (buf && buf->hasFilePath() && buf->filePath() == absPath) {
        // File is already open - switch to it
        tabManager_.switchToTab(tab.id);
        tabManager_.currentTab().activeBufferIndex = b;
        return;
      }
    }
  }

  // Check if current buffer is empty and untitled - reuse it
  auto current = currentBuffer();
  if (current && !current->hasFilePath() && !current->isDirty() &&
      current->lineCount() == 1 && current->line(0).empty()) {
    current->load(filepath);
    return;
  }

  // Otherwise create a new buffer
  auto buffer = createBuffer();
  buffer->load(filepath);
}

void Workspace::openFolder(const std::string &folderPath) {
  fileManager_.openFolder(folderPath);
}

// Buffer management - delegate to BufferManager

std::shared_ptr<Buffer> Workspace::createBuffer() {
  return bufferManager_.createBuffer(tabManager_.currentTab());
}

std::shared_ptr<Buffer> Workspace::currentBuffer() {
  return bufferManager_.currentBuffer(tabManager_.currentTab());
}

const std::shared_ptr<Buffer> Workspace::currentBuffer() const {
  return bufferManager_.currentBuffer(tabManager_.currentTab());
}

void Workspace::closeCurrentBuffer() {
  bufferManager_.closeCurrentBuffer(tabManager_.currentTab());
}

// Tab management - delegate to TabManager

Tab &Workspace::createTab() {
  Tab &tab = tabManager_.createTab();
  // Create an empty buffer for the new tab
  bufferManager_.createBuffer(tab);
  return tab;
}

void Workspace::closeTab(size_t tabId) {
  tabManager_.closeTab(tabId);

  // If all tabs closed, TabManager leaves tabs_ empty - create a new one
  if (tabManager_.tabs().empty()) {
    createTab();
  }
}

void Workspace::switchToTab(size_t tabId) { tabManager_.switchToTab(tabId); }

void Workspace::nextTab() { tabManager_.nextTab(); }

void Workspace::prevTab() { tabManager_.prevTab(); }

Tab &Workspace::currentTab() { return tabManager_.currentTab(); }

const Tab &Workspace::currentTab() const { return tabManager_.currentTab(); }

const std::vector<Tab> &Workspace::tabs() const { return tabManager_.tabs(); }

size_t Workspace::currentTabIndex() const {
  return tabManager_.currentTabIndex();
}

// Workspace state

bool Workspace::hasUnsavedChanges() const {
  return bufferManager_.hasUnsavedChanges(tabManager_.tabs());
}

std::optional<std::filesystem::path> Workspace::rootPath() const {
  return fileManager_.rootPath();
}

bool Workspace::isWorkspaceOpen() const {
  return fileManager_.isWorkspaceOpen();
}

// File tree - delegate to FileManager

const Workspace::FileNode &Workspace::fileTree() const {
  return fileManager_.fileTree();
}

Workspace::FileNode &Workspace::fileTreeMutable() {
  return fileManager_.fileTreeMutable();
}

void Workspace::refreshFileTree() { fileManager_.refreshFileTree(); }

void Workspace::toggleNode(FileNode &node) { fileManager_.toggleNode(node); }

bool Workspace::toggleNodeByPath(const std::filesystem::path &path) {
  return fileManager_.toggleNodeByPath(path);
}

Workspace::FileNode *
Workspace::findNodeByPath(const std::filesystem::path &path) {
  return fileManager_.findNodeByPath(path);
}

// File operations - delegate to FileManager

bool Workspace::createFile(const std::filesystem::path &path) {
  return fileManager_.createFile(path);
}

bool Workspace::createFolder(const std::filesystem::path &path) {
  return fileManager_.createFolder(path);
}

bool Workspace::deleteNode(const std::filesystem::path &path) {
  return fileManager_.deleteNode(path);
}

bool Workspace::renameNode(const std::filesystem::path &oldPath,
                           const std::filesystem::path &newPath) {
  return fileManager_.renameNode(oldPath, newPath);
}

// Global search - delegate to FileManager

std::vector<Workspace::GlobalSearchResult>
Workspace::searchInFiles(const std::string &query, bool caseSensitive,
                         bool wholeWord) {
  return fileManager_.searchInFiles(query, caseSensitive, wholeWord);
}

} // namespace zacta
