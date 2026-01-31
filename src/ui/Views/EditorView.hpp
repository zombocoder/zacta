#pragma once

#include "ui/Renderer.hpp"
#include <string>

namespace zacta {

class Workspace;
class Buffer;

class EditorView {
public:
  EditorView();
  ~EditorView();

  void render(Renderer &renderer, const Rect &bounds, Workspace &workspace,
              bool focused);

  // Viewport control
  void scrollTo(int line);
  void ensureCursorVisible(int cursorLine, int viewportHeight);

  // Line numbers
  void setShowLineNumbers(bool show);
  bool showLineNumbers() const { return showLineNumbers_; }

  // Indentation guides
  void setShowIndentation(bool show);
  bool showIndentation() const { return showIndentation_; }

  // Word wrap
  void setWordWrap(bool wrap);
  bool wordWrap() const { return wordWrap_; }

private:
  // Calculate how many visual lines a buffer line takes with wrapping
  int getWrappedLineCount(const std::string &line, int width) const;

  // Get the visual Y offset for a given buffer line
  int getVisualLineOffset(Buffer &buffer, int bufferLine, int width) const;
  void renderLineNumbers(Renderer &renderer, const Rect &bounds, Buffer &buffer,
                         int contentWidth);
  void renderContent(Renderer &renderer, const Rect &bounds, Buffer &buffer,
                     bool focused);
  void renderCursor(Renderer &renderer, const Rect &bounds, Buffer &buffer);

  int lineNumberWidth(int totalLines) const;

  int scrollOffset_{0};
  bool showLineNumbers_{true};
  bool showIndentation_{true}; // Show indentation guides by default
  bool wordWrap_{true};        // Word wrap enabled by default
  int lineNumberWidth_{4};     // Minimum width for line numbers
};

} // namespace zacta
