#include "ui/ScreenBuffer.hpp"
#include "core/Utf8.hpp"

namespace zacta {

ScreenBuffer::ScreenBuffer(int width, int height)
    : width_(width), height_(height) {
  cells_.resize(static_cast<size_t>(width * height), defaultCell_);
}

void ScreenBuffer::resize(int width, int height) {
  if (width == width_ && height == height_)
    return;

  width_ = width;
  height_ = height;
  cells_.resize(static_cast<size_t>(width * height), defaultCell_);
}

void ScreenBuffer::clear() {
  std::fill(cells_.begin(), cells_.end(), defaultCell_);
}

void ScreenBuffer::clear(const Cell &cell) {
  std::fill(cells_.begin(), cells_.end(), cell);
}

Cell &ScreenBuffer::at(int x, int y) {
  if (!inBounds(x, y)) {
    return defaultCell_;
  }
  return cells_[index(x, y)];
}

const Cell &ScreenBuffer::at(int x, int y) const {
  if (!inBounds(x, y)) {
    return defaultCell_;
  }
  return cells_[index(x, y)];
}

void ScreenBuffer::setCell(int x, int y, const std::string &c,
                           const Style &style) {
  if (!inBounds(x, y))
    return;

  Cell &cell = cells_[index(x, y)];
  cell.character = c;
  cell.fg = style.fg;
  cell.bg = style.bg;
  cell.bold = style.bold;
  cell.italic = style.italic;
  cell.underline = style.underline;
  cell.reverse = style.reverse;
}

void ScreenBuffer::setCell(int x, int y, const Cell &cell) {
  if (!inBounds(x, y))
    return;
  cells_[index(x, y)] = cell;
}

void ScreenBuffer::fillRect(int x, int y, int w, int h, const std::string &c,
                            const Style &style) {
  for (int row = y; row < y + h; ++row) {
    for (int col = x; col < x + w; ++col) {
      setCell(col, row, c, style);
    }
  }
}

void ScreenBuffer::writeText(int x, int y, const std::string &text,
                             const Style &style) {
  int col = 0;
  size_t i = 0;

  while (i < text.size()) {
    // Determine UTF-8 character length
    int charLen = utf8::charLen(static_cast<unsigned char>(text[i]));

    // Extract the UTF-8 character
    std::string utf8Char;
    for (int j = 0; j < charLen && i + j < text.size(); ++j) {
      utf8Char += text[i + j];
    }

    // Write to cell
    setCell(x + col, y, utf8Char, style);

    i += static_cast<size_t>(charLen);
    col++;
  }
}

} // namespace zacta
