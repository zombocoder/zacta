#include "text/Undo.hpp"
#include "text/Buffer.hpp"

namespace zacta {

// InsertOp implementation
InsertOp::InsertOp(int line, int col, const std::string &text)
    : line_(line), col_(col), text_(text) {}

void InsertOp::undo(Buffer &buffer) {
  // Delete the inserted text
  int endLine = line_;
  int endCol = col_;

  // Calculate end position after insert
  for (char c : text_) {
    if (c == '\n') {
      endLine++;
      endCol = 0;
    } else {
      endCol++;
    }
  }

  buffer.deleteRange(line_, col_, endLine, endCol);

  // Restore cursor to before position
  buffer.setCursorLine(cursorBefore.line);
  buffer.setCursorCol(cursorBefore.col);
}

void InsertOp::redo(Buffer &buffer) {
  buffer.setCursorLine(line_);
  buffer.setCursorCol(col_);
  buffer.insertTextRaw(text_);

  // Restore cursor to after position
  buffer.setCursorLine(cursorAfter.line);
  buffer.setCursorCol(cursorAfter.col);
}

std::string InsertOp::description() const {
  if (text_.length() == 1 && text_[0] == '\n') {
    return "Insert newline";
  }
  return "Insert: " + text_.substr(0, 20) + (text_.length() > 20 ? "..." : "");
}

bool InsertOp::canMerge(const InsertOp &other) const {
  // Can merge if other insert is right after this one
  // and no newlines involved (word boundaries break merging)
  if (text_.find('\n') != std::string::npos)
    return false;
  if (other.text_.find('\n') != std::string::npos)
    return false;

  // Don't merge if typing a space after non-space (word boundary)
  if (!text_.empty() && text_.back() != ' ' && other.text_ == " ")
    return false;

  int expectedLine = line_;
  int expectedCol = col_ + static_cast<int>(text_.length());

  return other.line_ == expectedLine && other.col_ == expectedCol;
}

void InsertOp::merge(const InsertOp &other) {
  text_ += other.text_;
  cursorAfter = other.cursorAfter;
}

// DeleteOp implementation
DeleteOp::DeleteOp(int startLine, int startCol, int endLine, int endCol,
                   const std::string &deletedText)
    : startLine_(startLine), startCol_(startCol), endLine_(endLine),
      endCol_(endCol), deletedText_(deletedText) {}

void DeleteOp::undo(Buffer &buffer) {
  // Re-insert the deleted text
  buffer.setCursorLine(startLine_);
  buffer.setCursorCol(startCol_);
  buffer.insertTextRaw(deletedText_);

  // Restore cursor to before position
  buffer.setCursorLine(cursorBefore.line);
  buffer.setCursorCol(cursorBefore.col);
}

void DeleteOp::redo(Buffer &buffer) {
  buffer.deleteRange(startLine_, startCol_, endLine_, endCol_);

  // Restore cursor to after position
  buffer.setCursorLine(cursorAfter.line);
  buffer.setCursorCol(cursorAfter.col);
}

std::string DeleteOp::description() const {
  if (deletedText_.length() == 1 && deletedText_[0] == '\n') {
    return "Delete newline";
  }
  return "Delete: " + deletedText_.substr(0, 20) +
         (deletedText_.length() > 20 ? "..." : "");
}

bool DeleteOp::canMergeBackspace(const DeleteOp &other) const {
  // Can merge consecutive backspaces (deleting backwards)
  // Other delete should be immediately before this one
  if (deletedText_.find('\n') != std::string::npos)
    return false;
  if (other.deletedText_.find('\n') != std::string::npos)
    return false;

  // For backspace: other's end position should match our start position
  return other.endLine_ == startLine_ && other.endCol_ == startCol_;
}

void DeleteOp::mergeBackspace(const DeleteOp &other) {
  // Prepend the other's deleted text (since we're deleting backwards)
  deletedText_ = other.deletedText_ + deletedText_;
  startLine_ = other.startLine_;
  startCol_ = other.startCol_;
  cursorBefore = other.cursorBefore;
}

bool DeleteOp::canMergeForward(const DeleteOp &other) const {
  // Can merge consecutive forward deletes (delete key)
  if (deletedText_.find('\n') != std::string::npos)
    return false;
  if (other.deletedText_.find('\n') != std::string::npos)
    return false;

  // For forward delete: positions should match (cursor stays in place)
  return other.startLine_ == startLine_ && other.startCol_ == startCol_;
}

void DeleteOp::mergeForward(const DeleteOp &other) {
  // Append the other's deleted text
  deletedText_ += other.deletedText_;
  endLine_ = other.endLine_;
  endCol_ = other.endCol_;
  cursorAfter = other.cursorAfter;
}

// UndoGroup implementation
void UndoGroup::addOperation(std::unique_ptr<UndoOperation> op) {
  if (operations_.empty()) {
    cursorBefore = op->cursorBefore;
  }
  cursorAfter = op->cursorAfter;
  operations_.push_back(std::move(op));
}

void UndoGroup::undo(Buffer &buffer) {
  // Undo in reverse order
  for (auto it = operations_.rbegin(); it != operations_.rend(); ++it) {
    (*it)->undo(buffer);
  }
  // Restore cursor to group's before position
  buffer.setCursorLine(cursorBefore.line);
  buffer.setCursorCol(cursorBefore.col);
}

void UndoGroup::redo(Buffer &buffer) {
  // Redo in forward order
  for (auto &op : operations_) {
    op->redo(buffer);
  }
  // Restore cursor to group's after position
  buffer.setCursorLine(cursorAfter.line);
  buffer.setCursorCol(cursorAfter.col);
}

std::string UndoGroup::description() const {
  if (operations_.empty())
    return "Empty group";
  if (operations_.size() == 1)
    return operations_[0]->description();
  return "Group (" + std::to_string(operations_.size()) + " operations)";
}

// UndoStack implementation
UndoStack::UndoStack(size_t maxSize)
    : maxSize_(maxSize), lastOperationTime_(std::chrono::steady_clock::now()) {}

UndoStack::~UndoStack() = default;

void UndoStack::push(std::unique_ptr<UndoOperation> op) {
  // Clear redo stack on new operation
  redoStack_.clear();

  auto now = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                     now - lastOperationTime_)
                     .count();
  lastOperationTime_ = now;

  // If in manual group, add to current group
  if (groupDepth_ > 0) {
    if (!currentGroup_) {
      currentGroup_ = std::make_unique<UndoGroup>();
    }
    currentGroup_->addOperation(std::move(op));
    return;
  }

  // Try to merge with previous operation (if within time window)
  if (!undoStack_.empty() && elapsed < groupingIntervalMs_) {
    auto *prevInsert = dynamic_cast<InsertOp *>(undoStack_.back().get());
    auto *newInsert = dynamic_cast<InsertOp *>(op.get());

    if (prevInsert && newInsert && prevInsert->canMerge(*newInsert)) {
      prevInsert->merge(*newInsert);
      return;
    }

    // Try merging deletes
    auto *prevDelete = dynamic_cast<DeleteOp *>(undoStack_.back().get());
    auto *newDelete = dynamic_cast<DeleteOp *>(op.get());

    if (prevDelete && newDelete) {
      // Check for backspace merging
      if (prevDelete->canMergeBackspace(*newDelete)) {
        prevDelete->mergeBackspace(*newDelete);
        return;
      }
      // Check for forward delete merging
      if (prevDelete->canMergeForward(*newDelete)) {
        prevDelete->mergeForward(*newDelete);
        return;
      }
    }
  }

  undoStack_.push_back(std::move(op));

  // Trim if over max size
  while (undoStack_.size() > maxSize_) {
    undoStack_.erase(undoStack_.begin());
  }
}

bool UndoStack::canUndo() const {
  return !undoStack_.empty() || (currentGroup_ && !currentGroup_->isEmpty());
}

bool UndoStack::canRedo() const { return !redoStack_.empty(); }

void UndoStack::undo(Buffer &buffer) {
  // Finalize any pending group first
  finalizeCurrentGroup();

  if (undoStack_.empty())
    return;

  auto op = std::move(undoStack_.back());
  undoStack_.pop_back();

  op->undo(buffer);
  redoStack_.push_back(std::move(op));
}

void UndoStack::redo(Buffer &buffer) {
  if (redoStack_.empty())
    return;

  auto op = std::move(redoStack_.back());
  redoStack_.pop_back();

  op->redo(buffer);
  undoStack_.push_back(std::move(op));
}

void UndoStack::clear() {
  undoStack_.clear();
  redoStack_.clear();
  currentGroup_.reset();
  groupDepth_ = 0;
}

void UndoStack::beginGroup() {
  // Finalize any auto-grouped operations before starting manual group
  if (groupDepth_ == 0) {
    finalizeCurrentGroup();
  }
  groupDepth_++;
  if (!currentGroup_) {
    currentGroup_ = std::make_unique<UndoGroup>();
  }
}

void UndoStack::endGroup() {
  if (groupDepth_ > 0) {
    groupDepth_--;
    if (groupDepth_ == 0) {
      finalizeCurrentGroup();
    }
  }
}

void UndoStack::breakGroup() {
  // Force end of auto-grouping (e.g., on cursor movement without editing)
  lastOperationTime_ = std::chrono::steady_clock::time_point();
}

void UndoStack::finalizeCurrentGroup() {
  if (currentGroup_ && !currentGroup_->isEmpty()) {
    undoStack_.push_back(std::move(currentGroup_));

    // Trim if over max size
    while (undoStack_.size() > maxSize_) {
      undoStack_.erase(undoStack_.begin());
    }
  }
  currentGroup_.reset();
}

bool UndoStack::shouldAutoGroup() const {
  auto now = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                     now - lastOperationTime_)
                     .count();
  return elapsed < groupingIntervalMs_;
}

} // namespace zacta
