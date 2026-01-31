#include "ui/Renderer.hpp"
#include "core/Terminal.hpp"
#include "ui/ScreenBuffer.hpp"
#include <cstdio>
#include <iostream>
#include <sstream>
#include <sys/ioctl.h>
#include <unistd.h>

namespace zacta {

using namespace terminal;

// Color constants
const Color Color::Black{0, 0, 0};
const Color Color::White{255, 255, 255};
const Color Color::Red{255, 0, 0};
const Color Color::Green{0, 255, 0};
const Color Color::Blue{0, 0, 255};
const Color Color::Yellow{255, 255, 0};
const Color Color::Cyan{0, 255, 255};
const Color Color::Magenta{255, 0, 255};

Color Color::fromIndex(int index) {
  // Basic 16-color mapping
  static const Color colors16[] = {
      {0, 0, 0},       // 0: Black
      {128, 0, 0},     // 1: Red
      {0, 128, 0},     // 2: Green
      {128, 128, 0},   // 3: Yellow
      {0, 0, 128},     // 4: Blue
      {128, 0, 128},   // 5: Magenta
      {0, 128, 128},   // 6: Cyan
      {192, 192, 192}, // 7: White
      {128, 128, 128}, // 8: Bright Black
      {255, 0, 0},     // 9: Bright Red
      {0, 255, 0},     // 10: Bright Green
      {255, 255, 0},   // 11: Bright Yellow
      {0, 0, 255},     // 12: Bright Blue
      {255, 0, 255},   // 13: Bright Magenta
      {0, 255, 255},   // 14: Bright Cyan
      {255, 255, 255}, // 15: Bright White
  };

  if (index >= 0 && index < 16) {
    return colors16[index];
  }
  return Color::White;
}

Color Color::rgb(uint8_t r, uint8_t g, uint8_t b) { return Color{r, g, b}; }

Style Style::normal() { return Style{}; }

Style Style::makeBold() {
  Style s;
  s.bold = true;
  return s;
}

Style Style::withFg(Color fg) {
  Style s;
  s.fg = fg;
  return s;
}

Style Style::withBg(Color bg) {
  Style s;
  s.bg = bg;
  return s;
}

bool Rect::contains(int px, int py) const {
  return px >= x && px < x + width && py >= y && py < y + height;
}

Rect Rect::inset(int amount) const {
  return Rect{x + amount, y + amount, width - 2 * amount, height - 2 * amount};
}

Renderer::Renderer()
    : frontBuffer_(std::make_unique<ScreenBuffer>()),
      backBuffer_(std::make_unique<ScreenBuffer>()) {}

Renderer::~Renderer() { restore(); }

void Renderer::initialize() {
  // Enable alternate screen buffer
  std::cout << ansi::ALT_SCREEN_ON;
  // Hide cursor initially
  std::cout << ansi::CURSOR_HIDE;
  std::cout.flush();

  updateSize();

  // Initialize buffers
  frontBuffer_->resize(width_, height_);
  backBuffer_->resize(width_, height_);

  // Clear the screen on first frame
  firstFrame_ = true;
}

void Renderer::restore() {
  // Show cursor
  std::cout << ansi::CURSOR_SHOW;
  // Disable alternate screen buffer
  std::cout << ansi::ALT_SCREEN_OFF;
  std::cout.flush();
}

void Renderer::beginFrame() {
  updateSize();

  // Resize buffers if needed
  if (frontBuffer_->width() != width_ || frontBuffer_->height() != height_) {
    frontBuffer_->resize(width_, height_);
    backBuffer_->resize(width_, height_);
    firstFrame_ = true; // Force full redraw on resize
  }

  // Clear back buffer (in memory only)
  backBuffer_->clear();
}

void Renderer::endFrame() {
  // Hide cursor during rendering
  std::cout << ansi::CURSOR_HIDE;

  // Render differences between front and back buffer
  renderDiff();

  // Swap buffers
  std::swap(frontBuffer_, backBuffer_);

  // Position cursor and show it
  std::cout << ansi::CSI << (cursorY_ + 1) << ";" << (cursorX_ + 1) << "H";
  std::cout << ansi::CURSOR_SHOW;
  std::cout.flush();

  firstFrame_ = false;
}

void Renderer::renderDiff() {
  std::ostringstream out;

  // Reset state tracking
  lastOutputX_ = -1;
  lastOutputY_ = -1;
  bool styleSet = false;
  Style currentStyle;

  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      const Cell &back = backBuffer_->at(x, y);
      const Cell &front = frontBuffer_->at(x, y);

      // Skip unchanged cells (unless first frame)
      if (!firstFrame_ && back == front) {
        continue;
      }

      // Move cursor if not at expected position
      if (lastOutputX_ != x || lastOutputY_ != y) {
        out << ansi::CSI << (y + 1) << ";" << (x + 1) << "H";
        lastOutputX_ = x;
        lastOutputY_ = y;
      }

      // Build style from cell
      Style cellStyle;
      cellStyle.fg = back.fg;
      cellStyle.bg = back.bg;
      cellStyle.bold = back.bold;
      cellStyle.italic = back.italic;
      cellStyle.underline = back.underline;
      cellStyle.reverse = back.reverse;

      // Output style if changed
      if (!styleSet || currentStyle.fg.r != cellStyle.fg.r ||
          currentStyle.fg.g != cellStyle.fg.g ||
          currentStyle.fg.b != cellStyle.fg.b ||
          currentStyle.bg.r != cellStyle.bg.r ||
          currentStyle.bg.g != cellStyle.bg.g ||
          currentStyle.bg.b != cellStyle.bg.b ||
          currentStyle.bold != cellStyle.bold ||
          currentStyle.italic != cellStyle.italic ||
          currentStyle.underline != cellStyle.underline ||
          currentStyle.reverse != cellStyle.reverse) {

        // Reset and apply new style
        out << ansi::RESET;
        out << ansi::FG_RGB_PREFIX << static_cast<int>(cellStyle.fg.r) << ";"
            << static_cast<int>(cellStyle.fg.g) << ";"
            << static_cast<int>(cellStyle.fg.b) << "m";
        out << ansi::BG_RGB_PREFIX << static_cast<int>(cellStyle.bg.r) << ";"
            << static_cast<int>(cellStyle.bg.g) << ";"
            << static_cast<int>(cellStyle.bg.b) << "m";

        if (cellStyle.bold)
          out << ansi::BOLD;
        if (cellStyle.italic)
          out << ansi::ITALIC;
        if (cellStyle.underline)
          out << ansi::UNDERLINE;
        if (cellStyle.reverse)
          out << ansi::REVERSE;

        currentStyle = cellStyle;
        styleSet = true;
      }

      // Output character
      out << back.character;
      lastOutputX_++;
    }
  }

  // Reset style at end
  out << ansi::RESET;

  // Write all at once
  std::cout << out.str();
}

void Renderer::clear() { backBuffer_->clear(); }

void Renderer::clearRect(const Rect &rect) {
  backBuffer_->fillRect(rect.x, rect.y, rect.width, rect.height, " ",
                        Style::normal());
}

void Renderer::drawChar(int x, int y, const std::string &c,
                        const Style &style) {
  backBuffer_->setCell(x, y, c, style);
}

void Renderer::drawText(int x, int y, const std::string &text,
                        const Style &style) {
  backBuffer_->writeText(x, y, text, style);
}

void Renderer::drawTextClipped(const Rect &clip, int x, int y,
                               const std::string &text, const Style &style) {
  if (y < clip.y || y >= clip.y + clip.height)
    return;

  int startX = std::max(x, clip.x);
  int endX = std::min(x + static_cast<int>(text.length()), clip.x + clip.width);

  if (startX >= endX)
    return;

  size_t textStart = static_cast<size_t>(startX - x);
  size_t textLen = static_cast<size_t>(endX - startX);

  backBuffer_->writeText(startX, y, text.substr(textStart, textLen), style);
}

void Renderer::drawHLine(int x, int y, int width, const std::string &c,
                         const Style &style) {
  for (int i = 0; i < width; ++i) {
    backBuffer_->setCell(x + i, y, c, style);
  }
}

void Renderer::drawVLine(int x, int y, int height, const std::string &c,
                         const Style &style) {
  for (int i = 0; i < height; ++i) {
    backBuffer_->setCell(x, y + i, c, style);
  }
}

void Renderer::drawBox(const Rect &rect, const Style &style) {
  // Top border
  backBuffer_->setCell(rect.x, rect.y, box::CORNER, style);
  for (int i = 1; i < rect.width - 1; ++i) {
    backBuffer_->setCell(rect.x + i, rect.y, box::HORIZONTAL, style);
  }
  backBuffer_->setCell(rect.x + rect.width - 1, rect.y, box::CORNER, style);

  // Side borders
  for (int i = 1; i < rect.height - 1; ++i) {
    backBuffer_->setCell(rect.x, rect.y + i, box::VERTICAL, style);
    backBuffer_->setCell(rect.x + rect.width - 1, rect.y + i, box::VERTICAL,
                         style);
  }

  // Bottom border
  backBuffer_->setCell(rect.x, rect.y + rect.height - 1, box::CORNER, style);
  for (int i = 1; i < rect.width - 1; ++i) {
    backBuffer_->setCell(rect.x + i, rect.y + rect.height - 1, box::HORIZONTAL,
                         style);
  }
  backBuffer_->setCell(rect.x + rect.width - 1, rect.y + rect.height - 1,
                       box::CORNER, style);
}

void Renderer::fillRect(const Rect &rect, const std::string &c,
                        const Style &style) {
  backBuffer_->fillRect(rect.x, rect.y, rect.width, rect.height, c, style);
}

void Renderer::drawStatusMessage(const std::string &message, bool isError) {
  Style style;
  if (isError) {
    style.fg = Color::Red;
    style.bold = true;
  } else {
    style.fg = Color::Green;
  }

  int y = height_ - 1;
  drawText(0, y, message, style);
}

void Renderer::setCursor(int x, int y) {
  cursorX_ = x;
  cursorY_ = y;
}

void Renderer::showCursor() { std::cout << ansi::CURSOR_SHOW; }

void Renderer::hideCursor() { std::cout << ansi::CURSOR_HIDE; }

void Renderer::updateSize() {
  struct winsize ws;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
    width_ = ws.ws_col;
    height_ = ws.ws_row;
  }
}

// These are now unused but kept for potential future use
void Renderer::outputMoveTo(int x, int y) {
  std::cout << ansi::CSI << (y + 1) << ";" << (x + 1) << "H";
}

void Renderer::outputStyle(const Style &style) {
  std::cout << ansi::RESET;
  std::cout << ansi::FG_RGB_PREFIX << static_cast<int>(style.fg.r) << ";"
            << static_cast<int>(style.fg.g) << ";"
            << static_cast<int>(style.fg.b) << "m";
  std::cout << ansi::BG_RGB_PREFIX << static_cast<int>(style.bg.r) << ";"
            << static_cast<int>(style.bg.g) << ";"
            << static_cast<int>(style.bg.b) << "m";
  if (style.bold)
    std::cout << ansi::BOLD;
  if (style.italic)
    std::cout << ansi::ITALIC;
  if (style.underline)
    std::cout << ansi::UNDERLINE;
  if (style.reverse)
    std::cout << ansi::REVERSE;
}

void Renderer::outputChar(char c) { std::cout << c; }

void Renderer::outputReset() { std::cout << ansi::RESET; }

void Renderer::outputFlush() { std::cout.flush(); }

} // namespace zacta
