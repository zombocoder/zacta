# Zacta

[![CI](https://github.com/zombocoder/zacta/actions/workflows/ci.yml/badge.svg)](https://github.com/zombocoder/zacta/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/zombocoder/zacta)](https://github.com/zombocoder/zacta/releases)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)

A modern terminal-based text editor written in C++.

## Features

- **Modal editing** with customizable keybindings
- **File explorer** with tree navigation
- **Multi-tab support** with split panes
- **Search & replace** (buffer and global file search)
- **UTF-8 support** for international text
- **Lua configuration** for customization
- **Command palette** (F2)

## Building

### Requirements

- CMake 3.20+
- C++20 compatible compiler (GCC 11+, Clang 13+, Apple Clang 14+)
- Lua 5.4
- pkg-config

### Linux (Ubuntu/Debian)

```bash
sudo apt-get install cmake pkg-config lua5.4 liblua5.4-dev
```

### macOS

```bash
brew install cmake pkg-config lua
```

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Run

```bash
./build/zacta [folder]
```

### Run Tests

```bash
./build/tests/zacta_tests
```

## Keybindings

| Key            | Action                 |
| -------------- | ---------------------- |
| `Ctrl+Q`       | Quit                   |
| `Ctrl+S`       | Save                   |
| `Ctrl+O`       | Open file              |
| `Ctrl+N`       | New file               |
| `Ctrl+W`       | Close tab              |
| `Ctrl+T`       | New tab                |
| `Ctrl+Tab`     | Next tab               |
| `Ctrl+F`       | Find in file           |
| `Ctrl+Shift+F` | Find in files (global) |
| `Ctrl+G`       | Go to line             |
| `F2`           | Command palette        |
| `F3`           | Toggle file explorer   |
| `Ctrl+Z`       | Undo                   |
| `Ctrl+Y`       | Redo                   |

## Configuration

Zacta uses Lua for configuration. Create `~/.config/zacta/init.lua` to customize:

```lua
-- Example configuration
editor.set("show_line_numbers", true)
editor.set("word_wrap", false)
editor.set("tab_width", 4)

-- Custom keybindings
keymap.bind("ctrl+p", "command_palette")
```

## License

MIT
