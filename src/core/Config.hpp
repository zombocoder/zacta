#pragma once

#include <string>
#include <vector>

namespace zacta {
namespace config {

// ============================================================================
// Input Timeouts (in microseconds)
// ============================================================================
namespace input {
constexpr int EVENT_TIMEOUT_MS = 100;        // Default event read timeout (ms)
constexpr int ESCAPE_SEQ_TIMEOUT_US = 10000; // Escape sequence parsing (10ms)
constexpr int ESCAPE_KEY_TIMEOUT_US = 50000; // Escape key detection (50ms)
constexpr int ESCAPE_SEQ_BUFFER_SIZE = 16;   // Buffer for escape sequences
} // namespace input

// ============================================================================
// Layout Dimensions
// ============================================================================
namespace layout {
constexpr int STATUS_BAR_HEIGHT = 1;
constexpr int DEFAULT_EXPLORER_WIDTH = 30;
constexpr int MIN_LINE_NUMBER_WIDTH = 3;

// Split pane constraints
constexpr float MIN_SPLIT_RATIO = 0.1f;
constexpr float MAX_SPLIT_RATIO = 0.9f;
constexpr float DEFAULT_SPLIT_RATIO = 0.5f;
} // namespace layout

// ============================================================================
// Modal Dimensions
// ============================================================================
namespace modal {
// General modal sizing (percentage of screen)
constexpr int WIDTH_PERCENT = 60;
constexpr int HEIGHT_PERCENT = 70;
constexpr int MIN_WIDTH = 40;
constexpr int MAX_WIDTH = 100;
constexpr int MIN_HEIGHT = 10;
constexpr int MAX_HEIGHT = 40;

// Content padding
constexpr int PADDING_X = 2;
constexpr int PADDING_Y = 2;
constexpr int CONTENT_INSET = 4; // Total inset for content area

// Scroll
constexpr int PAGE_SCROLL_LINES = 10;
} // namespace modal

// ============================================================================
// Command Palette Dimensions
// ============================================================================
namespace palette {
// Sizing (percentage of screen)
constexpr int WIDTH_PERCENT = 50;
constexpr int HEIGHT_PERCENT = 50;
constexpr int MIN_WIDTH = 50;
constexpr int MAX_WIDTH = 80;
constexpr int MIN_HEIGHT = 12;
constexpr int MAX_HEIGHT = 25;

// Position (divisor for Y position - 6 means 1/6 from top)
constexpr int Y_POSITION_DIVISOR = 6;

// Input field
constexpr int INPUT_PADDING = 4;
constexpr int PROMPT_WIDTH = 2; // "> "

// List layout
constexpr int INDICATOR_WIDTH = 2; // "> "
constexpr int NAME_COLUMN_WIDTH = 30;
constexpr int DESC_COLUMN_OFFSET = 32;
} // namespace palette

// ============================================================================
// Keybindings Modal
// ============================================================================
namespace keybindings {
constexpr int KEY_COLUMN_WIDTH = 18;
constexpr int CMD_COLUMN_OFFSET = 22;
} // namespace keybindings

// ============================================================================
// Keymap Priority
// ============================================================================
namespace keymap {
constexpr int GLOBAL_PRIORITY = 0;
constexpr int CONTEXT_PRIORITY = 1;
constexpr int EXACT_CONTEXT_BONUS = 10;
} // namespace keymap

// ============================================================================
// Editor
// ============================================================================
namespace editor {
constexpr int TAB_WIDTH = 4;
constexpr int DEFAULT_SCROLL_MARGIN =
    3; // Lines to keep visible above/below cursor
} // namespace editor

// ============================================================================
// ASCII / Character Codes
// ============================================================================
namespace ascii {
constexpr char SPACE = ' ';
constexpr int PRINTABLE_MIN = 32;
constexpr int PRINTABLE_MAX = 126;
constexpr int CTRL_OFFSET = 1;  // Ctrl+A = 1, Ctrl+B = 2, etc.
constexpr int CTRL_MAX = 26;    // Ctrl+Z = 26
constexpr int CASE_OFFSET = 32; // 'a' - 'A' = 32
} // namespace ascii

// ============================================================================
// File Types
// ============================================================================
namespace files {
// Text file extensions (including empty string for extensionless files)
inline const std::vector<std::string> &textExtensions() {
  static const std::vector<std::string> exts = {
      ".txt", ".md",    ".cpp",       ".hpp",  ".c",    ".h",    ".cc",
      ".hh",  ".py",    ".js",        ".ts",   ".jsx",  ".tsx",  ".json",
      ".xml", ".html",  ".css",       ".scss", ".sass", ".less", ".yaml",
      ".yml", ".toml",  ".rs",        ".go",   ".java", ".kt",   ".swift",
      ".rb",  ".php",   ".sh",        ".bash", ".zsh",  ".lua",  ".vim",
      ".sql", ".cmake", ".gitignore", ".env",  ".conf", ".cfg",  ".ini",
      ""};
  return exts;
}
} // namespace files

} // namespace config
} // namespace zacta
