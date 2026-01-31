#include "KeybindingsModal.hpp"
#include "core/Config.hpp"
#include "core/Strings.hpp"
#include "core/Theme.hpp"
#include "input/InputReader.hpp"
#include <algorithm>

namespace zacta {

using namespace config;
using namespace strings;

KeybindingsModal::KeybindingsModal() : BaseModal(titles::KEYBINDINGS) {}

void KeybindingsModal::setBindings(
    const std::vector<std::pair<std::string, std::string>> &bindings) {
  bindings_ = bindings;
}

void KeybindingsModal::reset() {
  BaseModal::reset();
  scrollOffset_ = 0;
}

bool KeybindingsModal::handleKey(const KeyEvent &event) {
  // Handle scrolling
  if (event.key == Key::Up ||
      (event.key == Key::Char && event.character == "k")) {
    if (scrollOffset_ > 0)
      scrollOffset_--;
    return true;
  }
  if (event.key == Key::Down ||
      (event.key == Key::Char && event.character == "j")) {
    scrollOffset_++;
    return true;
  }
  if (event.key == Key::PageUp) {
    scrollOffset_ = std::max(0, scrollOffset_ - modal::PAGE_SCROLL_LINES);
    return true;
  }
  if (event.key == Key::PageDown) {
    scrollOffset_ += modal::PAGE_SCROLL_LINES;
    return true;
  }

  // F1 also closes the modal
  if (event.key == Key::F1) {
    hide();
    return true;
  }

  return BaseModal::handleKey(event);
}

void KeybindingsModal::renderContent(Renderer &renderer,
                                     const Rect &contentArea) {
  Style headerStyle;
  headerStyle.fg = theme::modal::keybindings::header();
  headerStyle.bold = true;

  Style keyStyle;
  keyStyle.fg = theme::modal::keybindings::key();

  Style cmdStyle;
  cmdStyle.fg = theme::modal::keybindings::command();

  Style sectionStyle;
  sectionStyle.fg = theme::modal::keybindings::section();
  sectionStyle.bold = true;

  // Group bindings by category
  struct Section {
    std::string name;
    std::vector<std::pair<std::string, std::string>> bindings;
  };

  std::vector<Section> sections = {
      {categories::APPLICATION, {}}, {categories::FILE, {}},
      {categories::TAB, {}},         {categories::PANE, {}},
      {categories::NAVIGATION, {}},  {categories::EDITING, {}},
      {categories::EXPLORER, {}},    {categories::OTHER, {}}};

  for (const auto &[key, cmd] : bindings_) {
    if (cmd.find("app.") == 0)
      sections[0].bindings.push_back({key, cmd});
    else if (cmd.find("file.") == 0)
      sections[1].bindings.push_back({key, cmd});
    else if (cmd.find("tab.") == 0)
      sections[2].bindings.push_back({key, cmd});
    else if (cmd.find("pane.") == 0 || cmd.find("explorer.toggle") == 0)
      sections[3].bindings.push_back({key, cmd});
    else if (cmd.find("cursor.") == 0)
      sections[4].bindings.push_back({key, cmd});
    else if (cmd.find("edit.") == 0)
      sections[5].bindings.push_back({key, cmd});
    else if (cmd.find("explorer.") == 0)
      sections[6].bindings.push_back({key, cmd});
    else
      sections[7].bindings.push_back({key, cmd});
  }

  int row = 0;
  int visibleRows = contentArea.height;

  auto drawRow = [&](const std::string &text, const Style &style) {
    if (row >= scrollOffset_ && row < scrollOffset_ + visibleRows) {
      int y = contentArea.y + (row - scrollOffset_);
      renderer.drawText(contentArea.x, y, text, style);
    }
    row++;
  };

  auto drawBinding = [&](const std::string &key, const std::string &cmd) {
    if (row >= scrollOffset_ && row < scrollOffset_ + visibleRows) {
      int y = contentArea.y + (row - scrollOffset_);
      // Key column
      std::string keyPadded = key;
      if (keyPadded.length() < keybindings::KEY_COLUMN_WIDTH)
        keyPadded += std::string(
            keybindings::KEY_COLUMN_WIDTH - keyPadded.length(), ' ');
      renderer.drawText(contentArea.x + modal::PADDING_X, y, keyPadded,
                        keyStyle);
      // Command column
      renderer.drawText(contentArea.x + keybindings::CMD_COLUMN_OFFSET, y, cmd,
                        cmdStyle);
    }
    row++;
  };

  for (const auto &section : sections) {
    if (section.bindings.empty())
      continue;

    drawRow("", Style::normal()); // Blank line
    drawRow(section.name, sectionStyle);
    drawRow(std::string(section.name.length(), '-'), sectionStyle);

    for (const auto &[key, cmd] : section.bindings) {
      drawBinding(key, cmd);
    }
  }

  // Clamp scroll offset
  int maxScroll = std::max(0, row - visibleRows);
  scrollOffset_ = std::min(scrollOffset_, maxScroll);
}

} // namespace zacta
