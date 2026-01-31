-- Zacta Theme Configuration
-- Color scheme for the editor

-- Color indices (16-color palette):
-- 0 = Black       8 = Bright Black (Gray)
-- 1 = Red         9 = Bright Red
-- 2 = Green      10 = Bright Green
-- 3 = Yellow     11 = Bright Yellow
-- 4 = Blue       12 = Bright Blue
-- 5 = Magenta    13 = Bright Magenta
-- 6 = Cyan       14 = Bright Cyan
-- 7 = White      15 = Bright White

-----------------------------------------------------------
-- Default Dark Theme
-----------------------------------------------------------

editor.set_theme({
    -- Main editor area
    editor = {
        fg = 7,   -- White
        bg = 0,   -- Black
    },

    -- Line numbers gutter
    line_numbers = {
        fg = 8,   -- Gray
        bg = 0,   -- Black
    },

    -- Status bar
    status_bar = {
        fg = 0,   -- Black
        bg = 7,   -- White (inverted)
    },

    -- File explorer
    explorer = {
        fg = 7,   -- White
        bg = 0,   -- Black
    },

    -- Selected item in explorer
    explorer_selected = {
        fg = 0,   -- Black
        bg = 6,   -- Cyan
    },

    -- Cursor (block cursor)
    cursor = {
        fg = 0,   -- Black
        bg = 7,   -- White
    },

    -- Text selection
    selection = {
        fg = 15,  -- Bright White
        bg = 4,   -- Blue
    },

    -- Current line highlight (subtle)
    current_line = {
        fg = 7,   -- White
        bg = 8,   -- Dark gray (subtle highlight)
    },

    -- Matching brackets
    bracket_match = {
        fg = 11,  -- Bright Yellow
        bg = 0,   -- Black
    },

    -- Error messages
    error = {
        fg = 9,   -- Bright Red
        bg = 0,   -- Black
    },

    -- Warning messages
    warning = {
        fg = 11,  -- Bright Yellow
        bg = 0,   -- Black
    },

    -- Info/success messages
    info = {
        fg = 10,  -- Bright Green
        bg = 0,   -- Black
    },
})

-----------------------------------------------------------
-- Alternative themes (uncomment to use)
-----------------------------------------------------------

-- Light theme
--[[
editor.set_theme({
    editor = { fg = 0, bg = 15 },
    line_numbers = { fg = 8, bg = 15 },
    status_bar = { fg = 15, bg = 0 },
    explorer = { fg = 0, bg = 15 },
    explorer_selected = { fg = 15, bg = 4 },
    cursor = { fg = 15, bg = 0 },
    selection = { fg = 0, bg = 14 },
})
]]

-- Solarized-like theme
--[[
editor.set_theme({
    editor = { fg = 12, bg = 0 },
    line_numbers = { fg = 10, bg = 0 },
    status_bar = { fg = 0, bg = 10 },
    explorer = { fg = 12, bg = 0 },
    explorer_selected = { fg = 0, bg = 6 },
    cursor = { fg = 0, bg = 12 },
    selection = { fg = 12, bg = 8 },
})
]]
