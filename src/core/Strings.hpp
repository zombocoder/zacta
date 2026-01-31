#pragma once

namespace zacta {
namespace strings {

// ============================================================================
// Modal Titles
// ============================================================================
namespace titles {
constexpr const char *KEYBINDINGS = "Keybindings";
constexpr const char *COMMAND_PALETTE = "Command Palette";
constexpr const char *GOTO_LINE = "Go to Line";
} // namespace titles

// ============================================================================
// Modal Hints and Messages
// ============================================================================
namespace hints {
constexpr const char *MODAL_CLOSE = " Press ESC or F1 to close ";
constexpr const char *PALETTE_NAV =
    " \xE2\x86\x91\xE2\x86\x93 Navigate  Enter Execute  Esc Close "; // ↑↓
constexpr const char *NO_RESULTS = "No matching commands";
} // namespace hints

// ============================================================================
// Editor Messages
// ============================================================================
namespace editor {
constexpr const char *NO_FILE_OPEN = "[No file open]";
constexpr const char *UNTITLED_PREFIX = "[Untitled ";
constexpr const char *DIRTY_INDICATOR = " *";
} // namespace editor

// ============================================================================
// Explorer
// ============================================================================
namespace explorer {
constexpr const char *HEADER = " EXPLORER ";
constexpr const char *NO_FOLDER = "No folder open";
} // namespace explorer

// ============================================================================
// Status Bar
// ============================================================================
namespace statusbar {
constexpr const char *NO_FILE = "[No file]";
constexpr const char *LINE_PREFIX = "Ln ";
constexpr const char *COL_PREFIX = ", Col ";
constexpr const char *TAB_PREFIX = " Tab ";
constexpr const char *TAB_SEPARATOR = "/";
} // namespace statusbar

// ============================================================================
// Keybindings Categories
// ============================================================================
namespace categories {
constexpr const char *APPLICATION = "Application";
constexpr const char *FILE = "File";
constexpr const char *TAB = "Tab";
constexpr const char *PANE = "Pane";
constexpr const char *NAVIGATION = "Navigation";
constexpr const char *EDITING = "Editing";
constexpr const char *EXPLORER = "Explorer";
constexpr const char *OTHER = "Other";
} // namespace categories

// ============================================================================
// Command Descriptions (for command registry)
// ============================================================================
namespace commands {
// App commands
constexpr const char *QUIT = "Quit the editor";
constexpr const char *FORCE_QUIT = "Force quit without saving";

// File commands
constexpr const char *FILE_NEW = "Create a new buffer";
constexpr const char *FILE_OPEN = "Open a file";
constexpr const char *FILE_SAVE = "Save current buffer";
constexpr const char *FILE_SAVE_AS = "Save current buffer to a new path";
constexpr const char *FILE_CLOSE = "Close current buffer";

// Tab commands
constexpr const char *TAB_NEW = "Create a new tab";
constexpr const char *TAB_CLOSE = "Close current tab";
constexpr const char *TAB_NEXT = "Switch to next tab";
constexpr const char *TAB_PREV = "Switch to previous tab";

// Pane commands
constexpr const char *PANE_SPLIT_V = "Split pane vertically";
constexpr const char *PANE_SPLIT_H = "Split pane horizontally";
constexpr const char *PANE_CLOSE = "Close current pane";
constexpr const char *PANE_FOCUS_NEXT = "Focus next pane";
constexpr const char *PANE_FOCUS_PREV = "Focus previous pane";

// Explorer commands
constexpr const char *EXPLORER_TOGGLE = "Toggle file explorer";
constexpr const char *EXPLORER_UP = "Move up in explorer";
constexpr const char *EXPLORER_DOWN = "Move down in explorer";
constexpr const char *EXPLORER_OPEN = "Open selected file in explorer";
constexpr const char *EXPLORER_EXPAND = "Expand folder in explorer";
constexpr const char *EXPLORER_COLLAPSE = "Collapse folder in explorer";

// Cursor commands
constexpr const char *CURSOR_UP = "Move cursor up";
constexpr const char *CURSOR_DOWN = "Move cursor down";
constexpr const char *CURSOR_LEFT = "Move cursor left";
constexpr const char *CURSOR_RIGHT = "Move cursor right";
constexpr const char *CURSOR_LINE_START = "Move cursor to start of line";
constexpr const char *CURSOR_LINE_END = "Move cursor to end of line";
constexpr const char *CURSOR_FILE_START = "Move cursor to start of file";
constexpr const char *CURSOR_FILE_END = "Move cursor to end of file";
constexpr const char *CURSOR_PAGE_UP = "Move cursor page up";
constexpr const char *CURSOR_PAGE_DOWN = "Move cursor page down";
constexpr const char *CURSOR_WORD_LEFT = "Move cursor to previous word";
constexpr const char *CURSOR_WORD_RIGHT = "Move cursor to next word";

// Edit commands
constexpr const char *EDIT_INSERT = "Insert text at cursor";
constexpr const char *EDIT_BACKSPACE = "Delete character before cursor";
constexpr const char *EDIT_DELETE = "Delete character at cursor";
constexpr const char *EDIT_NEWLINE = "Insert newline";
constexpr const char *EDIT_TAB = "Insert tab/spaces";
constexpr const char *EDIT_UNDO = "Undo last edit";
constexpr const char *EDIT_REDO = "Redo last undone edit";

// Help commands
constexpr const char *HELP_KEYBINDINGS = "Show keybindings help";
constexpr const char *HELP_CLOSE = "Close help modal";

// Command palette
constexpr const char *PALETTE_SHOW = "Show command palette";
constexpr const char *PALETTE_HIDE = "Hide command palette";
} // namespace commands

// ============================================================================
// Error Messages
// ============================================================================
namespace errors {
constexpr const char *NO_BUFFER = "No buffer";
constexpr const char *NO_PATH = "No path specified";
constexpr const char *NO_FILE_PATH = "No file path set. Use file.save_as";
constexpr const char *SAVE_FAILED = "Failed to save file";
constexpr const char *UNSAVED_CHANGES =
    "You have unsaved changes. Use :q! to force quit.";
} // namespace errors

// ============================================================================
// Prompt Characters
// ============================================================================
namespace prompts {
constexpr const char *INPUT_PROMPT = "> ";
constexpr const char *SELECTION_INDICATOR = ">";
constexpr const char *SCROLL_UP = " \xE2\x96\xB2";   // ▲
constexpr const char *SCROLL_DOWN = " \xE2\x96\xBC"; // ▼
} // namespace prompts

} // namespace strings
} // namespace zacta
