#pragma once

namespace zacta {
namespace terminal {

// ============================================================================
// ASCII Key Codes
// ============================================================================
namespace keys {
constexpr int NUL = 0;    // Ctrl+Space / Ctrl+@
constexpr int TAB = 9;    // Tab / Ctrl+I
constexpr int LF = 10;    // Line Feed / Ctrl+J
constexpr int CR = 13;    // Carriage Return / Ctrl+M / Enter
constexpr int ESC = 27;   // Escape
constexpr int SPACE = 32; // Space
constexpr int DEL = 127;  // Delete / Backspace

// Ctrl key range (Ctrl+A = 1 through Ctrl+Z = 26)
constexpr int CTRL_A = 1;
constexpr int CTRL_Z = 26;
} // namespace keys

// ============================================================================
// ANSI CSI Parameters (for function keys and special keys)
// ============================================================================
namespace csi {
// Navigation keys (CSI n ~)
constexpr int HOME = 1;
constexpr int INSERT = 2;
constexpr int DELETE = 3;
constexpr int END = 4;
constexpr int PAGE_UP = 5;
constexpr int PAGE_DOWN = 6;

// Function keys (CSI n ~)
constexpr int F1 = 11;
constexpr int F2 = 12;
constexpr int F3 = 13;
constexpr int F4 = 14;
constexpr int F5 = 15;
constexpr int F6 = 17;
constexpr int F7 = 18;
constexpr int F8 = 19;
constexpr int F9 = 20;
constexpr int F10 = 21;
constexpr int F11 = 23;
constexpr int F12 = 24;

// Arrow keys (CSI X where X is letter)
constexpr char UP = 'A';
constexpr char DOWN = 'B';
constexpr char RIGHT = 'C';
constexpr char LEFT = 'D';
constexpr char HOME_LETTER = 'H';
constexpr char END_LETTER = 'F';

// xterm-style function keys (ESC O X)
constexpr char F1_XTERM = 'P';
constexpr char F2_XTERM = 'Q';
constexpr char F3_XTERM = 'R';
constexpr char F4_XTERM = 'S';

// Modifier encoding (second parameter in CSI sequences)
// Value = 1 + (shift ? 1 : 0) + (alt ? 2 : 0) + (ctrl ? 4 : 0)
constexpr int MOD_NONE = 1;
constexpr int MOD_SHIFT = 2;
constexpr int MOD_ALT = 3;
constexpr int MOD_SHIFT_ALT = 4;
constexpr int MOD_CTRL = 5;
constexpr int MOD_SHIFT_CTRL = 6;
constexpr int MOD_ALT_CTRL = 7;
constexpr int MOD_SHIFT_ALT_CTRL = 8;
} // namespace csi

// ============================================================================
// ANSI Escape Sequences
// ============================================================================
namespace ansi {
// Screen buffer control
constexpr const char *ALT_SCREEN_ON = "\033[?1049h";
constexpr const char *ALT_SCREEN_OFF = "\033[?1049l";

// Cursor visibility
constexpr const char *CURSOR_SHOW = "\033[?25h";
constexpr const char *CURSOR_HIDE = "\033[?25l";

// Screen clearing
constexpr const char *CLEAR_SCREEN = "\033[2J";
constexpr const char *CURSOR_HOME = "\033[H";
constexpr const char *CLEAR_AND_HOME = "\033[2J\033[H";

// Style reset
constexpr const char *RESET = "\033[0m";

// Text attributes
constexpr const char *BOLD = "\033[1m";
constexpr const char *ITALIC = "\033[3m";
constexpr const char *UNDERLINE = "\033[4m";
constexpr const char *REVERSE = "\033[7m";

// Cursor movement prefix (use with coordinates)
constexpr const char *CSI = "\033[";

// Color prefixes (use with RGB values)
constexpr const char *FG_RGB_PREFIX = "\033[38;2;";
constexpr const char *BG_RGB_PREFIX = "\033[48;2;";
} // namespace ansi

// ============================================================================
// Box Drawing Characters (Unicode)
// ============================================================================
namespace box {
// ASCII fallback characters
constexpr const char *HORIZONTAL = "-";
constexpr const char *VERTICAL = "|";
constexpr const char *CORNER = "+";

// Unicode box drawing (for future use)
// constexpr const char* H_LINE = "\xE2\x94\x80";      // ─
// constexpr const char* V_LINE = "\xE2\x94\x82";      // │
// constexpr const char* TOP_LEFT = "\xE2\x94\x8C";    // ┌
// constexpr const char* TOP_RIGHT = "\xE2\x94\x90";   // ┐
// constexpr const char* BOTTOM_LEFT = "\xE2\x94\x94"; // └
// constexpr const char* BOTTOM_RIGHT = "\xE2\x94\x98";// ┘
} // namespace box

} // namespace terminal
} // namespace zacta
