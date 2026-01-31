#pragma once

#include "BaseModal.hpp"
#include "InputFieldMixin.hpp"
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace zacta {

/**
 * Command palette modal with fuzzy search and autocomplete.
 * Shows a searchable list of available commands.
 */
class CommandPaletteModal : public BaseModal, protected InputFieldMixin {
public:
  using ExecuteCallback = std::function<void(const std::string &)>;

  CommandPaletteModal();

  // Set available commands (name -> description)
  void
  setCommands(const std::vector<std::pair<std::string, std::string>> &commands);

  // Set callback for command execution
  void setExecuteCallback(ExecuteCallback callback);

  // Handle keyboard input
  bool handleKey(const KeyEvent &event) override;

  // Custom rendering (positioned near top)
  void render(Renderer &renderer, int screenWidth, int screenHeight) override;

  // Reset state when showing
  void reset() override;

protected:
  void renderContent(Renderer &renderer, const Rect &contentArea) override;

private:
  void updateFilteredCommands();
  void executeSelected();

  std::string inputText_;
  int cursorPos_{0};
  int selectedIndex_{0};
  std::vector<std::pair<std::string, std::string>>
      allCommands_; // name -> description
  std::vector<std::pair<std::string, std::string>>
      filteredCommands_; // filtered results
  std::vector<std::vector<size_t>>
      matchPositions_; // positions of matched chars
  ExecuteCallback executeCallback_;
};

} // namespace zacta
