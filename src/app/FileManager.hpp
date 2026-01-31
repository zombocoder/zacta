#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace zacta {

/**
 * Manages file tree, file operations, and global search.
 * Handles all filesystem interactions for the workspace.
 */
class FileManager {
public:
  // File tree node structure
  struct FileNode {
    std::string name;
    std::filesystem::path path;
    bool isDirectory;
    bool expanded{false};
    std::vector<FileNode> children;
  };

  // Global search result
  struct SearchResult {
    std::string filePath;
    std::string fileName;
    int line;
    int col;
    std::string lineContent;
    std::string matchText;
  };

  FileManager();
  ~FileManager();

  // Folder operations
  void openFolder(const std::string &folderPath);
  std::optional<std::filesystem::path> rootPath() const;
  bool isWorkspaceOpen() const;

  // File tree accessors
  const FileNode &fileTree() const;
  FileNode &fileTreeMutable();
  void refreshFileTree();

  // File tree navigation
  void toggleNode(FileNode &node);
  bool toggleNodeByPath(const std::filesystem::path &path);
  FileNode *findNodeByPath(const std::filesystem::path &path);

  // File operations
  bool createFile(const std::filesystem::path &path);
  bool createFolder(const std::filesystem::path &path);
  bool deleteNode(const std::filesystem::path &path);
  bool renameNode(const std::filesystem::path &oldPath,
                  const std::filesystem::path &newPath);

  // Global search
  std::vector<SearchResult> searchInFiles(const std::string &query,
                                          bool caseSensitive, bool wholeWord);

private:
  FileNode *findNodeByPathRecursive(FileNode &node,
                                    const std::filesystem::path &path);
  void buildFileTree(const std::filesystem::path &root);
  void buildFileTreeRecursive(FileNode &node);

  std::optional<std::filesystem::path> rootPath_;
  FileNode fileTree_;
};

} // namespace zacta
