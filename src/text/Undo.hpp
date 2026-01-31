#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace zacta {

class Buffer;

// Cursor state for restoring position after undo/redo
struct CursorState {
  int line{0};
  int col{0};
};

// Represents a single undoable operation
class UndoOperation {
public:
  virtual ~UndoOperation() = default;
  virtual void undo(Buffer &buffer) = 0;
  virtual void redo(Buffer &buffer) = 0;
  virtual std::string description() const = 0;

  // Cursor state before and after operation
  CursorState cursorBefore;
  CursorState cursorAfter;
};

// Insert text operation
class InsertOp : public UndoOperation {
public:
  InsertOp(int line, int col, const std::string &text);

  void undo(Buffer &buffer) override;
  void redo(Buffer &buffer) override;
  std::string description() const override;

  // For merging consecutive inserts
  bool canMerge(const InsertOp &other) const;
  void merge(const InsertOp &other);

private:
  int line_;
  int col_;
  std::string text_;
};

// Delete text operation
class DeleteOp : public UndoOperation {
public:
  DeleteOp(int startLine, int startCol, int endLine, int endCol,
           const std::string &deletedText);

  void undo(Buffer &buffer) override;
  void redo(Buffer &buffer) override;
  std::string description() const override;

  // For merging consecutive deletes (backspace)
  bool canMergeBackspace(const DeleteOp &other) const;
  void mergeBackspace(const DeleteOp &other);

  // For merging consecutive forward deletes
  bool canMergeForward(const DeleteOp &other) const;
  void mergeForward(const DeleteOp &other);

private:
  int startLine_;
  int startCol_;
  int endLine_;
  int endCol_;
  std::string deletedText_;
};

// Group of operations that undo/redo together
class UndoGroup : public UndoOperation {
public:
  UndoGroup() = default;

  void addOperation(std::unique_ptr<UndoOperation> op);
  void undo(Buffer &buffer) override;
  void redo(Buffer &buffer) override;
  std::string description() const override;

  bool isEmpty() const { return operations_.empty(); }
  size_t size() const { return operations_.size(); }

private:
  std::vector<std::unique_ptr<UndoOperation>> operations_;
};

// Manages undo/redo stacks
class UndoStack {
public:
  UndoStack(size_t maxSize = 1000);
  ~UndoStack();

  void push(std::unique_ptr<UndoOperation> op);
  bool canUndo() const;
  bool canRedo() const;
  void undo(Buffer &buffer);
  void redo(Buffer &buffer);
  void clear();

  // Manual grouping (e.g., for multi-operation commands like paste)
  void beginGroup();
  void endGroup();
  bool isInGroup() const { return groupDepth_ > 0; }

  // Time-based grouping threshold (milliseconds)
  void setGroupingInterval(int ms) { groupingIntervalMs_ = ms; }
  int groupingInterval() const { return groupingIntervalMs_; }

  // Break the current auto-group (e.g., on cursor movement)
  void breakGroup();

  size_t undoCount() const { return undoStack_.size(); }
  size_t redoCount() const { return redoStack_.size(); }

private:
  void finalizeCurrentGroup();
  bool shouldAutoGroup() const;

  std::vector<std::unique_ptr<UndoOperation>> undoStack_;
  std::vector<std::unique_ptr<UndoOperation>> redoStack_;
  size_t maxSize_;

  // Manual grouping
  int groupDepth_{0};
  std::unique_ptr<UndoGroup> currentGroup_;

  // Time-based auto-grouping
  int groupingIntervalMs_{500}; // Group operations within 500ms
  std::chrono::steady_clock::time_point lastOperationTime_;
};

} // namespace zacta
