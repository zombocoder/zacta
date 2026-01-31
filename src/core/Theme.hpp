#pragma once

#include "ui/Renderer.hpp"

namespace zacta {
namespace theme {

// ============================================================================
// Editor Colors
// ============================================================================
namespace editor {
inline Color background() { return Color::rgb(30, 30, 30); }
inline Color foreground() { return Color::rgb(200, 200, 200); }
inline Color lineNumber() { return Color::fromIndex(8); }  // Gray
inline Color currentLine() { return Color::fromIndex(0); } // Subtle highlight
inline Color cursor() { return Color::rgb(255, 255, 255); }
inline Color selection() { return Color::rgb(60, 60, 120); }
inline Color dimText() { return Color::fromIndex(8); } // Gray
inline Color indentation() {
  return Color::rgb(70, 70, 70);
} // Subtle gray for indentation guides
} // namespace editor

// ============================================================================
// Modal Colors
// ============================================================================
namespace modal {
// General modal styling
inline Color background() { return Color::fromIndex(0); } // Black
inline Color foreground() { return Color::fromIndex(7); } // White
inline Color border() { return Color::fromIndex(6); }     // Cyan
inline Color titleFg() { return Color::fromIndex(0); }    // Black
inline Color titleBg() { return Color::fromIndex(6); }    // Cyan
inline Color hint() { return Color::fromIndex(8); }       // Gray

// Keybindings modal
namespace keybindings {
inline Color header() { return Color::fromIndex(11); }  // Yellow
inline Color key() { return Color::fromIndex(14); }     // Cyan
inline Color command() { return Color::fromIndex(7); }  // White
inline Color section() { return Color::fromIndex(10); } // Green
} // namespace keybindings
} // namespace modal

// ============================================================================
// Command Palette Colors
// ============================================================================
namespace palette {
// Background and borders
inline Color background() { return Color::rgb(30, 30, 30); }
inline Color border() { return Color::fromIndex(5); }  // Magenta
inline Color titleFg() { return Color::fromIndex(0); } // Black
inline Color titleBg() { return Color::fromIndex(5); } // Magenta

// Input field
inline Color inputBg() { return Color::fromIndex(8); }   // Dark gray
inline Color inputFg() { return Color::fromIndex(15); }  // Bright white
inline Color prompt() { return Color::fromIndex(11); }   // Yellow
inline Color cursorBg() { return Color::fromIndex(15); } // Bright white
inline Color cursorFg() { return Color::fromIndex(0); }  // Black

// List items
inline Color normalFg() { return Color::rgb(200, 200, 200); }
inline Color normalBg() { return Color::rgb(30, 30, 30); }
inline Color selectedFg() { return Color::rgb(255, 255, 255); }
inline Color selectedBg() { return Color::rgb(0, 100, 150); }
inline Color descFg() { return Color::rgb(128, 128, 128); }
inline Color selectedDescFg() { return Color::rgb(200, 200, 200); }

// Match highlighting
inline Color matchFg() { return Color::rgb(255, 200, 0); } // Yellow/orange
inline Color selectedMatchFg() {
  return Color::rgb(255, 255, 0);
} // Bright yellow

// Scroll indicator
inline Color indicator() { return Color::rgb(100, 200, 255); }  // Light blue
inline Color scrollHint() { return Color::rgb(100, 100, 100); } // Gray
} // namespace palette

// ============================================================================
// Explorer Colors
// ============================================================================
namespace explorer {
inline Color background() { return Color::fromIndex(0); }
inline Color foreground() { return Color::fromIndex(7); }
inline Color header() { return Color::fromIndex(7); }
inline Color dimText() { return Color::fromIndex(8); }
inline Color selectedBg() { return Color::rgb(0, 100, 150); }
inline Color folder() { return Color::fromIndex(11); } // Yellow
inline Color file() { return Color::fromIndex(7); }    // White
} // namespace explorer

// ============================================================================
// Status Bar Colors
// ============================================================================
namespace statusbar {
inline Color background() { return Color::fromIndex(0); }
inline Color foreground() { return Color::fromIndex(7); }
inline Color dirty() { return Color::fromIndex(11); } // Yellow
inline Color error() { return Color::Red; }
inline Color success() { return Color::Green; }
} // namespace statusbar

} // namespace theme
} // namespace zacta
