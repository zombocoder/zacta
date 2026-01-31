#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace zacta {

class UndoStack;

class Buffer {
public:
  explicit Buffer(size_t id);
  ~Buffer();

  Buffer(const Buffer &) = delete;
  Buffer &operator=(const Buffer &) = delete;

  // Identity
  size_t id() const { return id_; }
  std::string name() const;

  // File operations
  bool load(const std::string &filepath);
  bool save();
  bool saveAs(const std::string &filepath);
  void setFilePath(const std::filesystem::path &path);
  bool hasFilePath() const;
  std::filesystem::path filePath() const;

  // Content access
  const std::string &line(size_t index) const;
  const std::string &currentLine() const;
  size_t lineCount() const;
  std::string content() const;
  void setContent(const std::string &content);

  // Cursor
  int cursorLine() const { return cursorLine_; }
  int cursorCol() const { return cursorCol_; }
  void setCursorLine(int line);
  void setCursorCol(int col);
  void moveCursor(int dx, int dy);
  void moveWordLeft();
  void moveWordRight();

  // Selection
  bool hasSelection() const;
  void startSelection();  // Start selection at current cursor
  void extendSelection(); // Mark that we're extending (cursor moved with shift)
  void clearSelection();
  int selectionStartLine() const;
  int selectionStartCol() const;
  int selectionEndLine() const;
  int selectionEndCol() const;
  void getSelectionBounds(int &startLine, int &startCol, int &endLine,
                          int &endCol) const;
  std::string selectedText() const;
  void deleteSelection();

  // Editing
  void insertChar(const std::string &c); // Accepts single character (including
                                         // UTF-8 multi-byte)
  void insertText(const std::string &text);
  void insertTextRaw(const std::string &text); // Without undo
  void insertNewline();
  void backspace();
  void deleteForward();
  void deleteRange(int startLine, int startCol, int endLine, int endCol);

  // Block indentation
  void indentLines(int startLine, int endLine);
  void outdentLines(int startLine, int endLine);

  // Undo/Redo
  void undo();
  void redo();
  bool canUndo() const;
  bool canRedo() const;

  // State
  bool isDirty() const { return dirty_; }
  void setDirty(bool dirty) { dirty_ = dirty; }

  // Search
  struct SearchMatch {
    int line;
    int col;
    int length;
  };

  void search(const std::string &query, bool caseSensitive, bool wholeWord);
  bool findNext();
  bool findPrev();
  void replaceOne(const std::string &replacement);
  int replaceAll(const std::string &query, const std::string &replacement,
                 bool caseSensitive, bool wholeWord);
  void clearSearch();
  int currentMatchIndex() const { return currentMatchIndex_; }
  int totalMatches() const { return static_cast<int>(searchMatches_.size()); }
  const std::vector<SearchMatch> &searchMatches() const {
    return searchMatches_;
  }

private:
  void ensureValidCursor();
  void clampCursor();
  std::string extractRange(int startLine, int startCol, int endLine,
                           int endCol) const;

  size_t id_;
  std::vector<std::string> lines_;
  int cursorLine_{0};
  int cursorCol_{0};

  // Selection state
  bool selectionActive_{false};
  int selectionStartLine_{0};
  int selectionStartCol_{0};

  std::optional<std::filesystem::path> filePath_;
  bool dirty_{false};

  std::unique_ptr<UndoStack> undoStack_;

  // Search state
  std::vector<SearchMatch> searchMatches_;
  int currentMatchIndex_{-1};
  std::string lastSearchQuery_;
  bool lastSearchCaseSensitive_{false};
  bool lastSearchWholeWord_{false};

  static const std::string emptyLine_;
};

} // namespace zacta
