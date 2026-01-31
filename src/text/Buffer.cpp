#include "text/Buffer.hpp"
#include "core/Utf8.hpp"
#include "text/Undo.hpp"
#include <algorithm>
#include <cctype>
#include <climits>
#include <fstream>
#include <sstream>

namespace zacta {

const std::string Buffer::emptyLine_;

Buffer::Buffer(size_t id) : id_(id), undoStack_(std::make_unique<UndoStack>()) {
  // Start with one empty line
  lines_.push_back("");
}

Buffer::~Buffer() = default;

std::string Buffer::name() const {
  if (filePath_) {
    return filePath_->filename().string();
  }
  return "[Untitled " + std::to_string(id_) + "]";
}

bool Buffer::load(const std::string &filepath) {
  std::ifstream file(filepath);
  if (!file.is_open()) {
    return false;
  }

  lines_.clear();
  std::string line;
  while (std::getline(file, line)) {
    // Remove carriage returns (handle CRLF)
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    lines_.push_back(line);
  }

  // Ensure at least one line
  if (lines_.empty()) {
    lines_.push_back("");
  }

  filePath_ = std::filesystem::absolute(filepath);
  dirty_ = false;
  cursorLine_ = 0;
  cursorCol_ = 0;
  undoStack_->clear();

  return true;
}

bool Buffer::save() {
  if (!filePath_)
    return false;
  return saveAs(filePath_->string());
}

bool Buffer::saveAs(const std::string &filepath) {
  std::ofstream file(filepath);
  if (!file.is_open()) {
    return false;
  }

  for (size_t i = 0; i < lines_.size(); ++i) {
    file << lines_[i];
    if (i + 1 < lines_.size()) {
      file << '\n';
    }
  }

  filePath_ = std::filesystem::absolute(filepath);
  dirty_ = false;
  return true;
}

void Buffer::setFilePath(const std::filesystem::path &path) {
  filePath_ = path;
}

bool Buffer::hasFilePath() const { return filePath_.has_value(); }

std::filesystem::path Buffer::filePath() const {
  return filePath_.value_or(std::filesystem::path{});
}

const std::string &Buffer::line(size_t index) const {
  if (index >= lines_.size()) {
    return emptyLine_;
  }
  return lines_[index];
}

const std::string &Buffer::currentLine() const {
  return line(static_cast<size_t>(cursorLine_));
}

size_t Buffer::lineCount() const { return lines_.size(); }

std::string Buffer::content() const {
  std::ostringstream oss;
  for (size_t i = 0; i < lines_.size(); ++i) {
    oss << lines_[i];
    if (i + 1 < lines_.size()) {
      oss << '\n';
    }
  }
  return oss.str();
}

void Buffer::setContent(const std::string &content) {
  lines_.clear();

  std::istringstream iss(content);
  std::string line;
  while (std::getline(iss, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    lines_.push_back(line);
  }

  if (lines_.empty()) {
    lines_.push_back("");
  }

  cursorLine_ = 0;
  cursorCol_ = 0;
  dirty_ = true;
}

void Buffer::setCursorLine(int line) {
  cursorLine_ = std::clamp(line, 0, static_cast<int>(lines_.size()) - 1);
  clampCursor();
}

void Buffer::setCursorCol(int col) {
  cursorCol_ = std::max(0, col);
  clampCursor();
}

void Buffer::moveCursor(int dx, int dy) {
  // Handle vertical movement
  if (dy != 0) {
    int newLine =
        std::clamp(cursorLine_ + dy, 0, static_cast<int>(lines_.size()) - 1);
    cursorLine_ = newLine;
    clampCursor();
  }

  // Handle horizontal movement (UTF-8 aware)
  if (dx != 0) {
    const std::string &line = currentLine();
    int newCol = cursorCol_;

    if (dx < 0) {
      // Move left by |dx| characters
      for (int i = 0; i < -dx; ++i) {
        if (newCol <= 0) {
          // Wrap to end of previous line
          if (cursorLine_ > 0) {
            cursorLine_--;
            cursorCol_ = static_cast<int>(currentLine().length());
            return;
          }
          newCol = 0;
          break;
        }
        newCol = utf8::prevCharPos(line, newCol);
      }
    } else {
      // Move right by dx characters
      for (int i = 0; i < dx; ++i) {
        if (newCol >= static_cast<int>(line.length())) {
          // Wrap to start of next line
          if (cursorLine_ < static_cast<int>(lines_.size()) - 1) {
            cursorLine_++;
            cursorCol_ = 0;
            return;
          }
          newCol = static_cast<int>(line.length());
          break;
        }
        newCol = utf8::nextCharPos(line, newCol);
      }
    }

    cursorCol_ = newCol;
  }
}

void Buffer::moveWordLeft() {
  if (cursorCol_ == 0) {
    if (cursorLine_ > 0) {
      cursorLine_--;
      cursorCol_ = static_cast<int>(currentLine().length());
    }
    return;
  }

  const std::string &line = currentLine();
  int col = cursorCol_ - 1;

  // Skip trailing whitespace
  while (col > 0 && std::isspace(static_cast<unsigned char>(
                        line[static_cast<size_t>(col)]))) {
    col--;
  }

  // Skip word characters
  while (col > 0 && !std::isspace(static_cast<unsigned char>(
                        line[static_cast<size_t>(col - 1)]))) {
    col--;
  }

  cursorCol_ = col;
}

void Buffer::moveWordRight() {
  const std::string &line = currentLine();

  if (cursorCol_ >= static_cast<int>(line.length())) {
    if (cursorLine_ < static_cast<int>(lines_.size()) - 1) {
      cursorLine_++;
      cursorCol_ = 0;
    }
    return;
  }

  int col = cursorCol_;

  // Skip current word
  while (col < static_cast<int>(line.length()) &&
         !std::isspace(
             static_cast<unsigned char>(line[static_cast<size_t>(col)]))) {
    col++;
  }

  // Skip whitespace
  while (col < static_cast<int>(line.length()) &&
         std::isspace(
             static_cast<unsigned char>(line[static_cast<size_t>(col)]))) {
    col++;
  }

  cursorCol_ = col;
}

// Selection methods

bool Buffer::hasSelection() const { return selectionActive_; }

void Buffer::startSelection() {
  if (!selectionActive_) {
    selectionActive_ = true;
    selectionStartLine_ = cursorLine_;
    selectionStartCol_ = cursorCol_;
  }
}

void Buffer::extendSelection() {
  // Selection extends from anchor to current cursor
  // This is called after cursor moves with Shift held
}

void Buffer::clearSelection() { selectionActive_ = false; }

int Buffer::selectionStartLine() const { return selectionStartLine_; }

int Buffer::selectionStartCol() const { return selectionStartCol_; }

int Buffer::selectionEndLine() const { return cursorLine_; }

int Buffer::selectionEndCol() const { return cursorCol_; }

void Buffer::getSelectionBounds(int &startLine, int &startCol, int &endLine,
                                int &endCol) const {
  if (!selectionActive_) {
    startLine = startCol = endLine = endCol = 0;
    return;
  }

  // Normalize so start comes before end
  if (selectionStartLine_ < cursorLine_ ||
      (selectionStartLine_ == cursorLine_ &&
       selectionStartCol_ <= cursorCol_)) {
    startLine = selectionStartLine_;
    startCol = selectionStartCol_;
    endLine = cursorLine_;
    endCol = cursorCol_;
  } else {
    startLine = cursorLine_;
    startCol = cursorCol_;
    endLine = selectionStartLine_;
    endCol = selectionStartCol_;
  }
}

std::string Buffer::selectedText() const {
  if (!selectionActive_)
    return "";

  int startLine, startCol, endLine, endCol;
  getSelectionBounds(startLine, startCol, endLine, endCol);

  return extractRange(startLine, startCol, endLine, endCol);
}

void Buffer::deleteSelection() {
  if (!selectionActive_)
    return;

  int startLine, startCol, endLine, endCol;
  getSelectionBounds(startLine, startCol, endLine, endCol);

  // Save cursor state before operation
  CursorState before{cursorLine_, cursorCol_};

  std::string deleted = extractRange(startLine, startCol, endLine, endCol);
  deleteRange(startLine, startCol, endLine, endCol);

  auto op =
      std::make_unique<DeleteOp>(startLine, startCol, endLine, endCol, deleted);
  op->cursorBefore = before;
  op->cursorAfter = {cursorLine_, cursorCol_};
  undoStack_->push(std::move(op));

  selectionActive_ = false;
  dirty_ = true;
}

void Buffer::insertChar(const std::string &c) { insertText(c); }

void Buffer::insertText(const std::string &text) {
  int startLine = cursorLine_;
  int startCol = cursorCol_;

  // Save cursor state before operation
  CursorState before{cursorLine_, cursorCol_};

  insertTextRaw(text);

  // Record undo operation with cursor states
  auto op = std::make_unique<InsertOp>(startLine, startCol, text);
  op->cursorBefore = before;
  op->cursorAfter = {cursorLine_, cursorCol_};
  undoStack_->push(std::move(op));

  dirty_ = true;
}

void Buffer::insertTextRaw(const std::string &text) {
  for (char c : text) {
    if (c == '\n') {
      // Split current line
      std::string &line = lines_[static_cast<size_t>(cursorLine_)];
      std::string after = line.substr(static_cast<size_t>(cursorCol_));
      line = line.substr(0, static_cast<size_t>(cursorCol_));

      cursorLine_++;
      lines_.insert(lines_.begin() + cursorLine_, after);
      cursorCol_ = 0;
    } else {
      std::string &line = lines_[static_cast<size_t>(cursorLine_)];
      line.insert(static_cast<size_t>(cursorCol_), 1, c);
      cursorCol_++;
    }
  }
}

void Buffer::insertNewline() { insertText("\n"); }

void Buffer::backspace() {
  if (cursorCol_ == 0 && cursorLine_ == 0) {
    return; // Nothing to delete
  }

  // Save cursor state before operation
  CursorState before{cursorLine_, cursorCol_};

  int startLine, startCol;
  int origEndLine = cursorLine_;
  int origEndCol = cursorCol_;

  if (cursorCol_ == 0) {
    // Join with previous line
    startLine = cursorLine_ - 1;
    startCol =
        static_cast<int>(lines_[static_cast<size_t>(startLine)].length());
  } else {
    // Delete one UTF-8 character (which may be multiple bytes)
    startLine = cursorLine_;
    const std::string &line = currentLine();
    startCol = utf8::prevCharPos(line, cursorCol_);
  }

  std::string deleted =
      extractRange(startLine, startCol, origEndLine, origEndCol);
  deleteRange(startLine, startCol, origEndLine, origEndCol);

  auto op = std::make_unique<DeleteOp>(startLine, startCol, origEndLine,
                                       origEndCol, deleted);
  op->cursorBefore = before;
  op->cursorAfter = {cursorLine_, cursorCol_};
  undoStack_->push(std::move(op));

  dirty_ = true;
}

void Buffer::deleteForward() {
  const std::string &line = currentLine();

  if (cursorCol_ >= static_cast<int>(line.length()) &&
      cursorLine_ >= static_cast<int>(lines_.size()) - 1) {
    return; // Nothing to delete
  }

  // Save cursor state before operation
  CursorState before{cursorLine_, cursorCol_};

  int startLine = cursorLine_;
  int startCol = cursorCol_;
  int endLine, endCol;

  if (cursorCol_ >= static_cast<int>(line.length())) {
    // Delete newline (join with next line)
    endLine = cursorLine_ + 1;
    endCol = 0;
  } else {
    // Delete one UTF-8 character (which may be multiple bytes)
    endLine = cursorLine_;
    endCol = utf8::nextCharPos(line, cursorCol_);
  }

  std::string deleted = extractRange(startLine, startCol, endLine, endCol);
  deleteRange(startLine, startCol, endLine, endCol);

  auto op =
      std::make_unique<DeleteOp>(startLine, startCol, endLine, endCol, deleted);
  op->cursorBefore = before;
  op->cursorAfter = {cursorLine_, cursorCol_};
  undoStack_->push(std::move(op));

  dirty_ = true;
}

void Buffer::deleteRange(int startLine, int startCol, int endLine, int endCol) {
  if (startLine == endLine) {
    // Single line deletion
    std::string &line = lines_[static_cast<size_t>(startLine)];
    line.erase(static_cast<size_t>(startCol),
               static_cast<size_t>(endCol - startCol));
  } else {
    // Multi-line deletion
    std::string &first = lines_[static_cast<size_t>(startLine)];
    std::string &last = lines_[static_cast<size_t>(endLine)];

    // Keep content before startCol and after endCol
    first = first.substr(0, static_cast<size_t>(startCol)) +
            last.substr(static_cast<size_t>(endCol));

    // Remove intermediate lines
    lines_.erase(lines_.begin() + startLine + 1, lines_.begin() + endLine + 1);
  }

  cursorLine_ = startLine;
  cursorCol_ = startCol;
  ensureValidCursor();
}

std::string Buffer::extractRange(int startLine, int startCol, int endLine,
                                 int endCol) const {
  if (startLine == endLine) {
    return lines_[static_cast<size_t>(startLine)].substr(
        static_cast<size_t>(startCol), static_cast<size_t>(endCol - startCol));
  }

  std::string result = lines_[static_cast<size_t>(startLine)].substr(
      static_cast<size_t>(startCol));
  result += '\n';

  for (int i = startLine + 1; i < endLine; ++i) {
    result += lines_[static_cast<size_t>(i)];
    result += '\n';
  }

  result += lines_[static_cast<size_t>(endLine)].substr(
      0, static_cast<size_t>(endCol));
  return result;
}

void Buffer::undo() { undoStack_->undo(*this); }

void Buffer::redo() { undoStack_->redo(*this); }

bool Buffer::canUndo() const { return undoStack_->canUndo(); }

bool Buffer::canRedo() const { return undoStack_->canRedo(); }

void Buffer::ensureValidCursor() {
  if (lines_.empty()) {
    lines_.push_back("");
  }
  clampCursor();
}

void Buffer::clampCursor() {
  cursorLine_ = std::clamp(cursorLine_, 0, static_cast<int>(lines_.size()) - 1);
  int maxCol =
      static_cast<int>(lines_[static_cast<size_t>(cursorLine_)].length());
  cursorCol_ = std::clamp(cursorCol_, 0, maxCol);
}

void Buffer::indentLines(int startLine, int endLine) {
  if (startLine < 0 || endLine >= static_cast<int>(lines_.size()))
    return;
  if (startLine > endLine)
    std::swap(startLine, endLine);

  // Begin undo group for all line indents
  undoStack_->beginGroup();

  const std::string indent = "    "; // 4 spaces

  for (int i = startLine; i <= endLine; ++i) {
    // Insert indent at start of line
    int insertLine = i;
    int insertCol = 0;

    CursorState opBefore{cursorLine_, cursorCol_};
    lines_[static_cast<size_t>(i)].insert(0, indent);

    auto op = std::make_unique<InsertOp>(insertLine, insertCol, indent);
    op->cursorBefore = opBefore;
    op->cursorAfter = {cursorLine_, cursorCol_};
    undoStack_->push(std::move(op));
  }

  undoStack_->endGroup();

  // Adjust cursor column if on an affected line
  if (cursorLine_ >= startLine && cursorLine_ <= endLine) {
    cursorCol_ += static_cast<int>(indent.length());
  }

  // Adjust selection
  if (selectionActive_) {
    if (selectionStartLine_ >= startLine && selectionStartLine_ <= endLine) {
      selectionStartCol_ += static_cast<int>(indent.length());
    }
  }

  dirty_ = true;
}

void Buffer::outdentLines(int startLine, int endLine) {
  if (startLine < 0 || endLine >= static_cast<int>(lines_.size()))
    return;
  if (startLine > endLine)
    std::swap(startLine, endLine);

  // Begin undo group for all line outdents
  undoStack_->beginGroup();

  const int indentSize = 4; // Remove up to 4 spaces

  for (int i = startLine; i <= endLine; ++i) {
    std::string &line = lines_[static_cast<size_t>(i)];

    // Count leading spaces (up to indentSize)
    int spacesToRemove = 0;
    for (int j = 0; j < indentSize && j < static_cast<int>(line.length());
         ++j) {
      if (line[static_cast<size_t>(j)] == ' ') {
        spacesToRemove++;
      } else if (line[static_cast<size_t>(j)] == '\t') {
        spacesToRemove++;
        break; // Tab counts as full indent
      } else {
        break;
      }
    }

    if (spacesToRemove > 0) {
      std::string removed = line.substr(0, static_cast<size_t>(spacesToRemove));
      CursorState opBefore{cursorLine_, cursorCol_};

      line.erase(0, static_cast<size_t>(spacesToRemove));

      auto op = std::make_unique<DeleteOp>(i, 0, i, spacesToRemove, removed);
      op->cursorBefore = opBefore;
      op->cursorAfter = {cursorLine_, cursorCol_};
      undoStack_->push(std::move(op));

      // Adjust cursor if on this line
      if (cursorLine_ == i) {
        cursorCol_ = std::max(0, cursorCol_ - spacesToRemove);
      }

      // Adjust selection start if on this line
      if (selectionActive_ && selectionStartLine_ == i) {
        selectionStartCol_ = std::max(0, selectionStartCol_ - spacesToRemove);
      }
    }
  }

  undoStack_->endGroup();
  dirty_ = true;
}

// ============================================================================
// Search
// ============================================================================

void Buffer::search(const std::string &query, bool caseSensitive,
                    bool wholeWord) {
  searchMatches_.clear();
  currentMatchIndex_ = -1;
  lastSearchQuery_ = query;
  lastSearchCaseSensitive_ = caseSensitive;
  lastSearchWholeWord_ = wholeWord;

  if (query.empty()) {
    return;
  }

  // Prepare search query (lowercase if case-insensitive)
  std::string searchQuery = query;
  if (!caseSensitive) {
    std::transform(searchQuery.begin(), searchQuery.end(), searchQuery.begin(),
                   ::tolower);
  }

  // Search through all lines
  for (int lineIdx = 0; lineIdx < static_cast<int>(lines_.size()); ++lineIdx) {
    std::string lineText = lines_[lineIdx];
    if (!caseSensitive) {
      std::transform(lineText.begin(), lineText.end(), lineText.begin(),
                     ::tolower);
    }

    size_t pos = 0;
    while ((pos = lineText.find(searchQuery, pos)) != std::string::npos) {
      bool validMatch = true;

      // Check whole word boundary
      if (wholeWord) {
        // Check character before
        if (pos > 0) {
          char before = lines_[lineIdx][pos - 1];
          if (std::isalnum(before) || before == '_') {
            validMatch = false;
          }
        }
        // Check character after
        size_t endPos = pos + query.length();
        if (validMatch && endPos < lines_[lineIdx].length()) {
          char after = lines_[lineIdx][endPos];
          if (std::isalnum(after) || after == '_') {
            validMatch = false;
          }
        }
      }

      if (validMatch) {
        SearchMatch match;
        match.line = lineIdx;
        match.col = static_cast<int>(pos);
        match.length = static_cast<int>(query.length());
        searchMatches_.push_back(match);
      }

      pos += 1; // Move past this position to find overlapping matches
    }
  }

  // Find the closest match to current cursor
  if (!searchMatches_.empty()) {
    int closestIdx = 0;
    int closestDist = INT_MAX;

    for (int i = 0; i < static_cast<int>(searchMatches_.size()); ++i) {
      const auto &match = searchMatches_[i];
      // Calculate distance (prefer matches after cursor, but also consider
      // before)
      int lineDist = match.line - cursorLine_;
      int colDist = (match.line == cursorLine_) ? (match.col - cursorCol_) : 0;

      // Prefer forward matches
      if (lineDist > 0 || (lineDist == 0 && colDist >= 0)) {
        int dist = lineDist * 10000 + colDist;
        if (dist < closestDist) {
          closestDist = dist;
          closestIdx = i;
        }
      }
    }

    // If no forward match found, use the first match
    if (closestDist == INT_MAX) {
      closestIdx = 0;
    }

    currentMatchIndex_ = closestIdx;

    // Move cursor to match
    const auto &match = searchMatches_[currentMatchIndex_];
    cursorLine_ = match.line;
    cursorCol_ = match.col;

    // Select the match
    selectionActive_ = true;
    selectionStartLine_ = match.line;
    selectionStartCol_ = match.col + match.length;
  }
}

bool Buffer::findNext() {
  if (searchMatches_.empty()) {
    return false;
  }

  // Move to next match
  currentMatchIndex_ =
      (currentMatchIndex_ + 1) % static_cast<int>(searchMatches_.size());

  const auto &match = searchMatches_[currentMatchIndex_];
  cursorLine_ = match.line;
  cursorCol_ = match.col;

  // Select the match
  selectionActive_ = true;
  selectionStartLine_ = match.line;
  selectionStartCol_ = match.col + match.length;

  return true;
}

bool Buffer::findPrev() {
  if (searchMatches_.empty()) {
    return false;
  }

  // Move to previous match
  currentMatchIndex_--;
  if (currentMatchIndex_ < 0) {
    currentMatchIndex_ = static_cast<int>(searchMatches_.size()) - 1;
  }

  const auto &match = searchMatches_[currentMatchIndex_];
  cursorLine_ = match.line;
  cursorCol_ = match.col;

  // Select the match
  selectionActive_ = true;
  selectionStartLine_ = match.line;
  selectionStartCol_ = match.col + match.length;

  return true;
}

void Buffer::replaceOne(const std::string &replacement) {
  if (searchMatches_.empty() || currentMatchIndex_ < 0 ||
      currentMatchIndex_ >= static_cast<int>(searchMatches_.size())) {
    return;
  }

  const auto &match = searchMatches_[currentMatchIndex_];

  // Delete the match
  deleteRange(match.line, match.col, match.line, match.col + match.length);

  // Insert replacement
  cursorLine_ = match.line;
  cursorCol_ = match.col;
  insertText(replacement);

  // Re-search to update matches
  search(lastSearchQuery_, lastSearchCaseSensitive_, lastSearchWholeWord_);
}

int Buffer::replaceAll(const std::string &query, const std::string &replacement,
                       bool caseSensitive, bool wholeWord) {
  // First search to get all matches
  search(query, caseSensitive, wholeWord);

  if (searchMatches_.empty()) {
    return 0;
  }

  int replacedCount = 0;

  // Replace from end to start to preserve positions
  undoStack_->beginGroup();

  for (int i = static_cast<int>(searchMatches_.size()) - 1; i >= 0; --i) {
    const auto &match = searchMatches_[i];

    // Delete the match
    deleteRange(match.line, match.col, match.line, match.col + match.length);

    // Insert replacement at match position
    cursorLine_ = match.line;
    cursorCol_ = match.col;
    insertTextRaw(replacement);

    replacedCount++;
  }

  undoStack_->endGroup();

  // Clear search state
  clearSearch();

  return replacedCount;
}

void Buffer::clearSearch() {
  searchMatches_.clear();
  currentMatchIndex_ = -1;
}

} // namespace zacta
