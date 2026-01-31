-- Zacta Editor Configuration
-- This is the default configuration file that ships with the editor

-- Helper function to safely load config files
local function load_config(filename)
    local ok, err = pcall(function()
        editor.dofile(filename)
    end)
    if not ok then
        editor.log("Failed to load " .. filename .. ": " .. tostring(err))
    end
    return ok
end

-- Load modular configuration files
-- Uncomment these lines to use separate config files:
load_config("options.lua")
load_config("theme.lua")
load_config("keymap.lua")

-----------------------------------------------------------
-- Options
-----------------------------------------------------------

editor.set_option("show_line_numbers", true)
editor.set_option("tab_size", 4)
editor.set_option("use_spaces", true)
editor.set_option("word_wrap", false)

-----------------------------------------------------------
-- Theme
-----------------------------------------------------------

editor.set_theme({
    -- Main editor colors
    editor = { fg = 7, bg = 0 },           -- White on black

    -- Line numbers gutter
    line_numbers = { fg = 8, bg = 0 },     -- Gray on black

    -- Status bar at bottom
    status_bar = { fg = 0, bg = 7 },       -- Black on white (inverted)

    -- File explorer panel
    explorer = { fg = 7, bg = 0 },         -- White on black
    explorer_selected = { fg = 0, bg = 6 }, -- Black on cyan

    -- Cursor and selection
    cursor = { fg = 0, bg = 7 },           -- Block cursor
    selection = { fg = 7, bg = 4 },        -- White on blue
})

-----------------------------------------------------------
-- Keybindings
-----------------------------------------------------------

-- File operations
-- editor.bind("ctrl+n", "file.new")
-- editor.bind("ctrl+o", "file.open")
-- editor.bind("ctrl+s", "file.save")
-- editor.bind("ctrl+shift+s", "file.save_as")

-- Tab management
-- editor.bind("ctrl+t", "tab.new")
-- editor.bind("ctrl+w", "tab.close")
-- editor.bind("ctrl+tab", "tab.next")
-- editor.bind("ctrl+shift+tab", "tab.prev")

-- Pane management
-- editor.bind("ctrl+\\", "pane.split_vertical")
-- editor.bind("ctrl+-", "pane.split_horizontal")
-- editor.bind("ctrl+alt+right", "pane.focus_next")
-- editor.bind("ctrl+alt+left", "pane.focus_prev")

-- View toggles
-- editor.bind("ctrl+b", "explorer.toggle")

-- Editing (these are context-specific to editor)
-- editor.bind("ctrl+z", "edit.undo", { context = "editor" })
-- editor.bind("ctrl+y", "edit.redo", { context = "editor" })
-- editor.bind("ctrl+shift+z", "edit.redo", { context = "editor" })

-----------------------------------------------------------
-- Initialization complete
-----------------------------------------------------------

editor.log("Default configuration loaded")
