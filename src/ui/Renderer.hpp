#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace zacta {

struct Color {
  uint8_t r{0};
  uint8_t g{0};
  uint8_t b{0};

  static Color fromIndex(int index); // 16/256 color
  static Color rgb(uint8_t r, uint8_t g, uint8_t b);

  static const Color Black;
  static const Color White;
  static const Color Red;
  static const Color Green;
  static const Color Blue;
  static const Color Yellow;
  static const Color Cyan;
  static const Color Magenta;
};

struct Style {
  Color fg{Color::White};
  Color bg{Color::Black};
  bool bold{false};
  bool italic{false};
  bool underline{false};
  bool reverse{false};

  static Style normal();
  static Style makeBold();
  static Style withFg(Color fg);
  static Style withBg(Color bg);
};

struct Rect {
  int x{0};
  int y{0};
  int width{0};
  int height{0};

  bool contains(int px, int py) const;
  Rect inset(int amount) const;
};

// Forward declaration
class ScreenBuffer;

class Renderer {
public:
  Renderer();
  ~Renderer();

  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;

  void initialize();
  void restore();

  void beginFrame();
  void endFrame();

  void clear();
  void clearRect(const Rect &rect);

  void drawChar(int x, int y, const std::string &c,
                const Style &style = Style::normal());
  void drawText(int x, int y, const std::string &text,
                const Style &style = Style::normal());
  void drawTextClipped(const Rect &clip, int x, int y, const std::string &text,
                       const Style &style = Style::normal());

  void drawHLine(int x, int y, int width, const std::string &c = "-",
                 const Style &style = Style::normal());
  void drawVLine(int x, int y, int height, const std::string &c = "|",
                 const Style &style = Style::normal());
  void drawBox(const Rect &rect, const Style &style = Style::normal());
  void fillRect(const Rect &rect, const std::string &c,
                const Style &style = Style::normal());

  void drawStatusMessage(const std::string &message, bool isError);

  void setCursor(int x, int y);
  void showCursor();
  void hideCursor();

  int width() const { return width_; }
  int height() const { return height_; }

  void updateSize();

private:
  // Terminal output helpers
  void outputMoveTo(int x, int y);
  void outputStyle(const Style &style);
  void outputChar(char c);
  void outputReset();
  void outputFlush();

  // Diff and render changed cells
  void renderDiff();

  int width_{80};
  int height_{24};
  int cursorX_{0};
  int cursorY_{0};

  // Double buffering
  std::unique_ptr<ScreenBuffer> frontBuffer_; // What's currently on screen
  std::unique_ptr<ScreenBuffer> backBuffer_;  // What we're rendering to

  // Track current output state to minimize escape sequences
  Style lastOutputStyle_;
  int lastOutputX_{-1};
  int lastOutputY_{-1};
  bool firstFrame_{true};
};

} // namespace zacta
