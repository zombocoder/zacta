#pragma once

#include "ui/Renderer.hpp"
#include <string>
#include <vector>

namespace zacta {

// A single cell on the screen
struct Cell {
  std::string character = " "; // UTF-8 encoded character (may be multi-byte)
  Color fg = Color::White;
  Color bg = Color::Black;
  bool bold = false;
  bool italic = false;
  bool underline = false;
  bool reverse = false;

  bool operator==(const Cell &other) const {
    return character == other.character && fg.r == other.fg.r &&
           fg.g == other.fg.g && fg.b == other.fg.b && bg.r == other.bg.r &&
           bg.g == other.bg.g && bg.b == other.bg.b && bold == other.bold &&
           italic == other.italic && underline == other.underline &&
           reverse == other.reverse;
  }

  bool operator!=(const Cell &other) const { return !(*this == other); }

  // Check if style matches (ignoring character)
  bool sameStyle(const Cell &other) const {
    return fg.r == other.fg.r && fg.g == other.fg.g && fg.b == other.fg.b &&
           bg.r == other.bg.r && bg.g == other.bg.g && bg.b == other.bg.b &&
           bold == other.bold && italic == other.italic &&
           underline == other.underline && reverse == other.reverse;
  }
};

// 2D buffer of cells representing the screen
class ScreenBuffer {
public:
  ScreenBuffer() = default;
  ScreenBuffer(int width, int height);

  void resize(int width, int height);
  void clear();
  void clear(const Cell &cell);

  Cell &at(int x, int y);
  const Cell &at(int x, int y) const;

  void setCell(int x, int y, const std::string &c, const Style &style);
  void setCell(int x, int y, const Cell &cell);

  int width() const { return width_; }
  int height() const { return height_; }

  // Fill a region with a character and style
  void fillRect(int x, int y, int w, int h, const std::string &c,
                const Style &style);

  // Write text at position
  void writeText(int x, int y, const std::string &text, const Style &style);

private:
  int width_ = 0;
  int height_ = 0;
  std::vector<Cell> cells_;

  Cell defaultCell_;

  size_t index(int x, int y) const {
    return static_cast<size_t>(y * width_ + x);
  }

  bool inBounds(int x, int y) const {
    return x >= 0 && x < width_ && y >= 0 && y < height_;
  }
};

} // namespace zacta
