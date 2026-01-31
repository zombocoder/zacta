#pragma once

// Common includes for all builtin command files

#include "app/EditorApp.hpp"
#include "app/Workspace.hpp"
#include "commands/CommandRegistry.hpp"
#include "input/Keymap.hpp"
#include "text/Buffer.hpp"
#include "ui/Layout.hpp"
#include <filesystem>
#include <string>

namespace zacta {

// Shared clipboard for copy/cut/paste operations
std::string &clipboard();

} // namespace zacta
