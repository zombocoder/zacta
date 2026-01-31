#include "ui/Views/EditorView.hpp"
#include "app/Workspace.hpp"
#include "core/Config.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "core/Utf8.hpp"
#include "text/Buffer.hpp"
#include <algorithm>
#include <cmath>

namespace zacta {

using namespace config;

EditorView::EditorView() = default;
EditorView::~EditorView() = default;

void EditorView::render(Renderer &renderer, const Rect &bounds,
                        Workspace &workspace, bool focused) {
  auto buffer = workspace.currentBuffer();
  if (!buffer) {
    // No buffer - show empty state
    Style dimStyle;
    dimStyle.fg = theme::editor::dimText();
    renderer.drawText(bounds.x + 2, bounds.y + 1, strings::editor::NO_FILE_OPEN,
                      dimStyle);
    return;
  }

  ensureCursorVisible(buffer->cursorLine(), bounds.height);

  if (showLineNumbers_) {
    lineNumberWidth_ = lineNumberWidth(static_cast<int>(buffer->lineCount()));
    int contentWidth = bounds.width - lineNumberWidth_ - 1;

    Rect lineNumBounds{bounds.x, bounds.y, lineNumberWidth_ + 1, bounds.height};
    renderLineNumbers(renderer, lineNumBounds, *buffer, contentWidth);

    Rect contentBounds{bounds.x + lineNumberWidth_ + 1, bounds.y, contentWidth,
                       bounds.height};
    renderContent(renderer, contentBounds, *buffer, focused);
  } else {
    renderContent(renderer, bounds, *buffer, focused);
  }
}

void EditorView::scrollTo(int line) { scrollOffset_ = std::max(0, line); }

void EditorView::ensureCursorVisible(int cursorLine, int viewportHeight) {
  // For wrapped lines, we need to track visual line position
  // For now, keep simple scroll behavior
  // The cursor line's visual position depends on wrapping
  if (cursorLine < scrollOffset_) {
    scrollOffset_ = cursorLine;
  } else if (cursorLine >= scrollOffset_ + viewportHeight) {
    scrollOffset_ = cursorLine - viewportHeight + 1;
  }
  scrollOffset_ = std::max(0, scrollOffset_);
}

void EditorView::setShowLineNumbers(bool show) { showLineNumbers_ = show; }

void EditorView::setShowIndentation(bool show) { showIndentation_ = show; }

void EditorView::setWordWrap(bool wrap) { wordWrap_ = wrap; }

int EditorView::getWrappedLineCount(const std::string &line, int width) const {
  if (!wordWrap_ || width <= 0 || line.empty()) {
    return 1;
  }
  int charCount = utf8::charCount(line);
  return (charCount + width - 1) / width; // Ceiling division
}

int EditorView::getVisualLineOffset(Buffer &buffer, int bufferLine,
                                    int width) const {
  if (!wordWrap_) {
    return bufferLine;
  }
  int visualLine = 0;
  for (int i = 0; i < bufferLine && i < static_cast<int>(buffer.lineCount());
       ++i) {
    visualLine +=
        getWrappedLineCount(buffer.line(static_cast<size_t>(i)), width);
  }
  return visualLine;
}

void EditorView::renderLineNumbers(Renderer &renderer, const Rect &bounds,
                                   Buffer &buffer, int contentWidth) {
  Style lineNumStyle;
  lineNumStyle.fg = theme::editor::lineNumber();

  Style wrapContinueStyle;
  wrapContinueStyle.fg = theme::editor::dimText();

  int lineCount = static_cast<int>(buffer.lineCount());

  int screenRow = 0;
  int bufferLine = 0;
  int visualLinesSkipped = 0;

  // Skip lines that are scrolled past
  while (bufferLine < lineCount && visualLinesSkipped < scrollOffset_) {
    int wrappedCount =
        wordWrap_
            ? getWrappedLineCount(buffer.line(static_cast<size_t>(bufferLine)),
                                  contentWidth)
            : 1;
    if (visualLinesSkipped + wrappedCount > scrollOffset_) {
      break;
    }
    visualLinesSkipped += wrappedCount;
    bufferLine++;
  }

  int wrapStartOffset = scrollOffset_ - visualLinesSkipped;

  // Render line numbers for visible lines
  while (screenRow < bounds.height && bufferLine < lineCount) {
    const std::string &line = buffer.line(static_cast<size_t>(bufferLine));
    int wrappedCount = wordWrap_ ? getWrappedLineCount(line, contentWidth) : 1;

    for (int wrapIdx = wrapStartOffset;
         wrapIdx < wrappedCount && screenRow < bounds.height; ++wrapIdx) {
      // Clear the line number area
      renderer.drawText(bounds.x, bounds.y + screenRow,
                        std::string(static_cast<size_t>(lineNumberWidth_), ' '),
                        lineNumStyle);

      if (wrapIdx == 0) {
        // First row of this buffer line - show line number
        int lineNum = bufferLine + 1; // 1-indexed
        std::string numStr = std::to_string(lineNum);
        int padding = lineNumberWidth_ - static_cast<int>(numStr.length());
        renderer.drawText(bounds.x + padding, bounds.y + screenRow, numStr,
                          lineNumStyle);
      } else {
        // Continuation row - show wrap indicator
        int padding = lineNumberWidth_ - 1;
        renderer.drawText(bounds.x + padding, bounds.y + screenRow, ".",
                          wrapContinueStyle);
      }

      screenRow++;
    }

    wrapStartOffset = 0;
    bufferLine++;
  }

  // Fill remaining rows
  while (screenRow < bounds.height) {
    renderer.drawText(bounds.x, bounds.y + screenRow,
                      std::string(static_cast<size_t>(lineNumberWidth_), ' '),
                      lineNumStyle);
    screenRow++;
  }

  // Separator
  renderer.drawVLine(bounds.x + lineNumberWidth_, bounds.y, bounds.height, " ",
                     Style::normal());
}

void EditorView::renderContent(Renderer &renderer, const Rect &bounds,
                               Buffer &buffer, bool focused) {
  int lineCount = static_cast<int>(buffer.lineCount());
  int cursorLine = buffer.cursorLine();
  int cursorCol = buffer.cursorCol();

  // Get selection bounds if selection exists
  bool hasSelection = buffer.hasSelection();
  int selStartLine = 0, selStartCol = 0, selEndLine = 0, selEndCol = 0;
  if (hasSelection) {
    buffer.getSelectionBounds(selStartLine, selStartCol, selEndLine, selEndCol);
  }

  int screenRow = 0;  // Current row on screen
  int bufferLine = 0; // Current buffer line

  // Skip lines that are scrolled past
  int visualLinesSkipped = 0;
  while (bufferLine < lineCount && visualLinesSkipped < scrollOffset_) {
    int wrappedCount =
        wordWrap_
            ? getWrappedLineCount(buffer.line(static_cast<size_t>(bufferLine)),
                                  bounds.width)
            : 1;
    if (visualLinesSkipped + wrappedCount > scrollOffset_) {
      // This line is partially visible - start rendering from the middle
      break;
    }
    visualLinesSkipped += wrappedCount;
    bufferLine++;
  }

  // Calculate which wrapped segment to start from if we're in the middle of a
  // wrapped line
  int wrapStartOffset = scrollOffset_ - visualLinesSkipped;

  // Track cursor screen position
  int cursorScreenX = -1, cursorScreenY = -1;

  // Render visible lines
  while (screenRow < bounds.height && bufferLine < lineCount) {
    const std::string &line = buffer.line(static_cast<size_t>(bufferLine));
    int lineLen = static_cast<int>(line.length());

    // Calculate number of wrapped segments for this line
    int wrappedCount = wordWrap_ ? getWrappedLineCount(line, bounds.width) : 1;

    // Base style for current line highlight
    Style lineStyle;
    if (bufferLine == cursorLine && focused && !hasSelection) {
      lineStyle.bg = theme::editor::currentLine();
    }

    // Check if this line has selection
    bool lineHasSelection =
        hasSelection && bufferLine >= selStartLine && bufferLine <= selEndLine;
    int selStart =
        lineHasSelection ? ((bufferLine == selStartLine) ? selStartCol : 0) : 0;
    int selEnd = lineHasSelection
                     ? ((bufferLine == selEndLine) ? selEndCol : lineLen)
                     : 0;

    // Render each wrapped segment of the line
    for (int wrapIdx = wrapStartOffset;
         wrapIdx < wrappedCount && screenRow < bounds.height; ++wrapIdx) {
      // Parse line into UTF-8 characters
      auto chars = utf8::chars(line);
      int charCount = static_cast<int>(chars.size());

      int startCol = wrapIdx * bounds.width;
      int endCol = std::min(startCol + bounds.width, charCount);

      // Draw each character in this segment
      int screenCol = 0;
      for (int charIdx = startCol; charIdx < endCol && screenCol < bounds.width;
           ++charIdx) {
        const auto &[utf8Char, byteOffset] =
            chars[static_cast<size_t>(charIdx)];
        Style charStyle = lineStyle;

        // Check if in selection (using byte offset)
        int bytePos = static_cast<int>(byteOffset);
        if (lineHasSelection && bytePos >= selStart && bytePos < selEnd) {
          charStyle.bg = theme::editor::selection();
        }

        // Check if whitespace symbol should be shown
        if (showIndentation_ && utf8Char.size() == 1 &&
            (utf8Char[0] == ' ' || utf8Char[0] == '\t')) {
          Style indentCharStyle = charStyle;
          indentCharStyle.fg = theme::editor::indentation();
          if (utf8Char[0] == ' ') {
            renderer.drawChar(bounds.x + screenCol, bounds.y + screenRow, ".",
                              indentCharStyle);
          } else {
            renderer.drawChar(bounds.x + screenCol, bounds.y + screenRow, ">",
                              indentCharStyle);
          }
        } else {
          renderer.drawChar(bounds.x + screenCol, bounds.y + screenRow,
                            utf8Char, charStyle);
        }
        screenCol++;
      }

      // Fill rest of segment with spaces
      int segmentLen = endCol - startCol;
      int remaining = bounds.width - segmentLen;
      if (remaining > 0) {
        Style fillStyle = lineStyle;
        // If selection extends beyond this segment
        if (lineHasSelection && bufferLine < selEndLine &&
            endCol >= charCount) {
          fillStyle.bg = theme::editor::selection();
        }
        renderer.drawText(bounds.x + segmentLen, bounds.y + screenRow,
                          std::string(static_cast<size_t>(remaining), ' '),
                          fillStyle);
      }

      // Draw wrap indicator for wrapped lines (except last segment)
      if (wordWrap_ && wrapIdx < wrappedCount - 1) {
        Style wrapStyle;
        wrapStyle.fg = theme::editor::dimText();
        wrapStyle.bg = lineStyle.bg;
        // Show a subtle indicator at end of wrapped line
        if (bounds.width > 1) {
          renderer.drawChar(bounds.x + bounds.width - 1, bounds.y + screenRow,
                            "\\", wrapStyle);
        }
      }

      // Track cursor position (convert byte position to char position)
      if (bufferLine == cursorLine) {
        int cursorCharPos = utf8::byteToCharIndex(line, cursorCol);
        if (cursorCharPos >= startCol &&
            cursorCharPos < startCol + bounds.width) {
          cursorScreenX = cursorCharPos - startCol;
          cursorScreenY = screenRow;
        } else if (cursorCharPos >= endCol && wrapIdx == wrappedCount - 1) {
          // Cursor at end of line
          cursorScreenX = charCount - startCol;
          cursorScreenY = screenRow;
        }
      }

      screenRow++;
    }

    wrapStartOffset = 0; // Reset for subsequent lines
    bufferLine++;
  }

  // Fill remaining screen rows
  while (screenRow < bounds.height) {
    renderer.drawText(bounds.x, bounds.y + screenRow,
                      std::string(static_cast<size_t>(bounds.width), ' '),
                      Style::normal());
    screenRow++;
  }

  // Render cursor
  if (focused && cursorScreenX >= 0 && cursorScreenY >= 0) {
    renderer.setCursor(bounds.x + cursorScreenX, bounds.y + cursorScreenY);
  }
}

void EditorView::renderCursor(Renderer &renderer, const Rect &bounds,
                              Buffer &buffer) {
  int cursorLine = buffer.cursorLine();
  int cursorCol = buffer.cursorCol();

  int screenY = cursorLine - scrollOffset_;
  if (screenY >= 0 && screenY < bounds.height) {
    // Convert byte offset to character position for screen display
    const std::string &line = buffer.line(static_cast<size_t>(cursorLine));
    int cursorCharPos = utf8::byteToCharIndex(line, cursorCol);
    renderer.setCursor(bounds.x + cursorCharPos, bounds.y + screenY);
  }
}

int EditorView::lineNumberWidth(int totalLines) const {
  int width = 1;
  while (totalLines >= 10) {
    totalLines /= 10;
    width++;
  }
  return std::max(width, layout::MIN_LINE_NUMBER_WIDTH);
}

} // namespace zacta
