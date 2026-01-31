-- Zacta Keymap Configuration
-- Custom keybindings for the editor

-----------------------------------------------------------
-- Global Keybindings (work in any context)
-----------------------------------------------------------

-- Application commands
editor.bind("ctrl+q", "app.quit")

-- File operations
editor.bind("ctrl+n", "file.new")
editor.bind("ctrl+o", "file.open")
editor.bind("ctrl+s", "file.save")
editor.bind("ctrl+shift+s", "file.save_as")
editor.bind("ctrl+w", "file.close")

-- Tab management
editor.bind("ctrl+t", "tab.new")
editor.bind("ctrl+shift+w", "tab.close")
editor.bind("ctrl+tab", "tab.next")
editor.bind("ctrl+shift+tab", "tab.prev")
-- Alternative tab switching (ctrl+tab often intercepted by terminal)
editor.bind("ctrl+pagedown", "tab.next")
editor.bind("ctrl+pageup", "tab.prev")
editor.bind("alt+]", "tab.next")
editor.bind("alt+[", "tab.prev")
editor.bind("alt+1", "tab.switch", { args = { tab = 1 } })
editor.bind("alt+2", "tab.switch", { args = { tab = 2 } })
editor.bind("alt+3", "tab.switch", { args = { tab = 3 } })
editor.bind("alt+4", "tab.switch", { args = { tab = 4 } })
editor.bind("alt+5", "tab.switch", { args = { tab = 5 } })

-- Pane management
editor.bind("ctrl+\\", "pane.split_vertical")
editor.bind("ctrl+-", "pane.split_horizontal")
editor.bind("ctrl+shift+\\", "pane.close")
editor.bind("ctrl+alt+right", "pane.focus_next")
editor.bind("ctrl+alt+left", "pane.focus_prev")
editor.bind("ctrl+alt+up", "pane.focus_up")
editor.bind("ctrl+alt+down", "pane.focus_down")

-- View toggles
editor.bind("ctrl+b", "explorer.toggle")
editor.bind("ctrl+e", "explorer.focus")

-- Help and command palette
editor.bind("f1", "help.keybindings")
editor.bind("f2", "command_palette.show")
editor.bind("ctrl+p", "tab_switcher.show")
editor.bind("ctrl+g", "goto_line.show")
editor.bind("ctrl+f", "search.show")
editor.bind("f3", "global_search.show")
editor.bind("escape", "help.close")

-----------------------------------------------------------
-- Editor Context Keybindings
-----------------------------------------------------------

-- Cursor movement
editor.bind("up", "cursor.up", { context = "editor" })
editor.bind("down", "cursor.down", { context = "editor" })
editor.bind("left", "cursor.left", { context = "editor" })
editor.bind("right", "cursor.right", { context = "editor" })
editor.bind("home", "cursor.line_start", { context = "editor" })
editor.bind("end", "cursor.line_end", { context = "editor" })
editor.bind("ctrl+home", "cursor.file_start", { context = "editor" })
editor.bind("ctrl+end", "cursor.file_end", { context = "editor" })
editor.bind("pageup", "cursor.page_up", { context = "editor" })
editor.bind("pagedown", "cursor.page_down", { context = "editor" })
editor.bind("ctrl+left", "cursor.word_left", { context = "editor" })
editor.bind("ctrl+right", "cursor.word_right", { context = "editor" })

-- Selection (Shift + movement)
editor.bind("shift+up", "selection.up", { context = "editor" })
editor.bind("shift+down", "selection.down", { context = "editor" })
editor.bind("shift+left", "selection.left", { context = "editor" })
editor.bind("shift+right", "selection.right", { context = "editor" })
editor.bind("shift+home", "selection.line_start", { context = "editor" })
editor.bind("shift+end", "selection.line_end", { context = "editor" })
editor.bind("ctrl+shift+left", "selection.word_left", { context = "editor" })
editor.bind("ctrl+shift+right", "selection.word_right", { context = "editor" })
editor.bind("ctrl+a", "selection.all", { context = "editor" })

-- Editing
editor.bind("backspace", "edit.backspace", { context = "editor" })
editor.bind("delete", "edit.delete", { context = "editor" })
editor.bind("enter", "edit.newline", { context = "editor" })
editor.bind("tab", "edit.insert_tab", { context = "editor" })
editor.bind("shift+tab", "edit.outdent", { context = "editor" })

-- Undo/Redo
editor.bind("ctrl+z", "edit.undo", { context = "editor" })
editor.bind("ctrl+y", "edit.redo", { context = "editor" })
editor.bind("ctrl+shift+z", "edit.redo", { context = "editor" })

-- Clipboard
editor.bind("ctrl+c", "edit.copy", { context = "editor" })
editor.bind("ctrl+x", "edit.cut", { context = "editor" })
editor.bind("ctrl+v", "edit.paste", { context = "editor" })

-----------------------------------------------------------
-- Explorer Context Keybindings
-----------------------------------------------------------

editor.bind("up", "explorer.up", { context = "explorer" })
editor.bind("down", "explorer.down", { context = "explorer" })
editor.bind("enter", "explorer.open", { context = "explorer" })
editor.bind("left", "explorer.collapse", { context = "explorer" })
editor.bind("right", "explorer.expand", { context = "explorer" })
editor.bind("space", "explorer.toggle_expand", { context = "explorer" })
editor.bind("escape", "editor.focus", { context = "explorer" })

-- Explorer file operations
editor.bind("n", "explorer.new_file", { context = "explorer" })
editor.bind("shift+n", "explorer.new_folder", { context = "explorer" })
editor.bind("r", "explorer.rename", { context = "explorer" })
editor.bind("f2", "explorer.rename", { context = "explorer" })
editor.bind("d", "explorer.delete", { context = "explorer" })
editor.bind("t", "explorer.open_in_tab", { context = "explorer" })
