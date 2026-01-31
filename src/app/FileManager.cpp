#include "app/FileManager.hpp"
#include "core/Config.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <functional>

namespace zacta {

FileManager::FileManager() = default;
FileManager::~FileManager() = default;

void FileManager::openFolder(const std::string &folderPath) {
  rootPath_ = std::filesystem::absolute(folderPath);
  buildFileTree(*rootPath_);
}

std::optional<std::filesystem::path> FileManager::rootPath() const {
  return rootPath_;
}

bool FileManager::isWorkspaceOpen() const { return rootPath_.has_value(); }

const FileManager::FileNode &FileManager::fileTree() const { return fileTree_; }

FileManager::FileNode &FileManager::fileTreeMutable() { return fileTree_; }

void FileManager::refreshFileTree() {
  if (rootPath_) {
    buildFileTree(*rootPath_);
  }
}

void FileManager::toggleNode(FileNode &node) {
  if (!node.isDirectory)
    return;

  node.expanded = !node.expanded;
  if (node.expanded && node.children.empty()) {
    buildFileTreeRecursive(node);
  }
}

bool FileManager::toggleNodeByPath(const std::filesystem::path &path) {
  FileNode *node = findNodeByPath(path);
  if (node && node->isDirectory) {
    toggleNode(*node);
    return true;
  }
  return false;
}

FileManager::FileNode *
FileManager::findNodeByPath(const std::filesystem::path &path) {
  return findNodeByPathRecursive(fileTree_, path);
}

FileManager::FileNode *
FileManager::findNodeByPathRecursive(FileNode &node,
                                     const std::filesystem::path &path) {
  if (node.path == path) {
    return &node;
  }
  for (auto &child : node.children) {
    if (FileNode *found = findNodeByPathRecursive(child, path)) {
      return found;
    }
  }
  return nullptr;
}

void FileManager::buildFileTree(const std::filesystem::path &root) {
  fileTree_.name = root.filename().string();
  fileTree_.path = root;
  fileTree_.isDirectory = true;
  fileTree_.expanded = true;
  fileTree_.children.clear();

  buildFileTreeRecursive(fileTree_);
}

void FileManager::buildFileTreeRecursive(FileNode &node) {
  if (!node.isDirectory)
    return;

  try {
    for (const auto &entry : std::filesystem::directory_iterator(node.path)) {
      // Skip hidden files
      if (entry.path().filename().string()[0] == '.')
        continue;

      FileNode child;
      child.name = entry.path().filename().string();
      child.path = entry.path();
      child.isDirectory = entry.is_directory();
      child.expanded = false;

      node.children.push_back(std::move(child));
    }

    // Sort: directories first, then alphabetically
    std::sort(node.children.begin(), node.children.end(),
              [](const FileNode &a, const FileNode &b) {
                if (a.isDirectory != b.isDirectory) {
                  return a.isDirectory > b.isDirectory;
                }
                return a.name < b.name;
              });
  } catch (const std::filesystem::filesystem_error &) {
    // Permission denied or other error - leave children empty
  }
}

bool FileManager::createFile(const std::filesystem::path &path) {
  try {
    // Create parent directories if needed
    if (path.has_parent_path()) {
      std::filesystem::create_directories(path.parent_path());
    }

    // Create empty file
    std::ofstream file(path);
    if (file.is_open()) {
      file.close();
      refreshFileTree();
      return true;
    }
  } catch (const std::filesystem::filesystem_error &) {
  }
  return false;
}

bool FileManager::createFolder(const std::filesystem::path &path) {
  try {
    if (std::filesystem::create_directories(path)) {
      refreshFileTree();
      return true;
    }
  } catch (const std::filesystem::filesystem_error &) {
  }
  return false;
}

bool FileManager::deleteNode(const std::filesystem::path &path) {
  try {
    if (std::filesystem::exists(path)) {
      std::filesystem::remove_all(path);
      refreshFileTree();
      return true;
    }
  } catch (const std::filesystem::filesystem_error &) {
  }
  return false;
}

bool FileManager::renameNode(const std::filesystem::path &oldPath,
                             const std::filesystem::path &newPath) {
  try {
    if (std::filesystem::exists(oldPath)) {
      std::filesystem::rename(oldPath, newPath);
      refreshFileTree();
      return true;
    }
  } catch (const std::filesystem::filesystem_error &) {
  }
  return false;
}

std::vector<FileManager::SearchResult>
FileManager::searchInFiles(const std::string &query, bool caseSensitive,
                           bool wholeWord) {
  std::vector<SearchResult> results;

  if (query.empty() || !rootPath_) {
    return results;
  }

  // Prepare search query
  std::string searchQuery = query;
  if (!caseSensitive) {
    std::transform(searchQuery.begin(), searchQuery.end(), searchQuery.begin(),
                   ::tolower);
  }

  // Recursively search files
  std::function<void(const std::filesystem::path &)> searchDir =
      [&](const std::filesystem::path &dir) {
        try {
          for (const auto &entry : std::filesystem::directory_iterator(dir)) {
            // Skip hidden files and common non-text directories
            std::string name = entry.path().filename().string();
            if (name[0] == '.' || name == "node_modules" || name == "build" ||
                name == "target" || name == "__pycache__" || name == ".git") {
              continue;
            }

            if (entry.is_directory()) {
              searchDir(entry.path());
            } else if (entry.is_regular_file()) {
              // Check file extension for text files
              std::string ext = entry.path().extension().string();
              const auto &textExts = config::files::textExtensions();

              bool isTextFile = false;
              for (const auto &textExt : textExts) {
                if (ext == textExt ||
                    (ext.empty() && entry.path().filename().string().find(
                                        '.') == std::string::npos)) {
                  isTextFile = true;
                  break;
                }
              }

              if (!isTextFile)
                continue;

              // Search in file
              std::ifstream file(entry.path());
              if (!file.is_open())
                continue;

              std::string line;
              int lineNum = 0;
              while (std::getline(file, line)) {
                std::string searchLine = line;
                if (!caseSensitive) {
                  std::transform(searchLine.begin(), searchLine.end(),
                                 searchLine.begin(), ::tolower);
                }

                size_t pos = 0;
                while ((pos = searchLine.find(searchQuery, pos)) !=
                       std::string::npos) {
                  bool validMatch = true;

                  // Check whole word boundary
                  if (wholeWord) {
                    if (pos > 0) {
                      char before = line[pos - 1];
                      if (std::isalnum(before) || before == '_') {
                        validMatch = false;
                      }
                    }
                    size_t endPos = pos + query.length();
                    if (validMatch && endPos < line.length()) {
                      char after = line[endPos];
                      if (std::isalnum(after) || after == '_') {
                        validMatch = false;
                      }
                    }
                  }

                  if (validMatch) {
                    SearchResult result;
                    result.filePath = entry.path().string();
                    result.fileName = entry.path().filename().string();
                    result.line = lineNum;
                    result.col = static_cast<int>(pos);
                    result.lineContent = line;
                    result.matchText = line.substr(pos, query.length());
                    results.push_back(result);

                    // Limit results
                    if (results.size() > 1000) {
                      return;
                    }
                  }

                  pos += 1;
                }
                lineNum++;
              }
            }
          }
        } catch (const std::filesystem::filesystem_error &) {
          // Skip directories we can't read
        }
      };

  searchDir(*rootPath_);
  return results;
}

} // namespace zacta
