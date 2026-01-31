#pragma once

#include "IModal.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace zacta {

class Renderer;
struct KeyEvent;

/**
 * Manages modal visibility and rendering order.
 * Replaces the if-else chain pattern with a centralized manager.
 *
 * Only one modal is visible at a time by default (call hideAll before showing
 * new). Modals are registered by ID and can be shown/hidden by ID.
 */
class ModalStack {
public:
  ModalStack();
  ~ModalStack();

  // Register a modal with a unique ID
  void registerModal(const std::string &id, std::shared_ptr<IModal> modal);

  // Get a modal by ID (returns nullptr if not found)
  IModal *getModal(const std::string &id);

  // Get typed modal by ID
  template <typename T> T *getModalAs(const std::string &id) {
    return dynamic_cast<T *>(getModal(id));
  }

  // Show a modal by ID (hides others first)
  void showModal(const std::string &id);

  // Hide a modal by ID
  void hideModal(const std::string &id);

  // Hide all modals
  void hideAll();

  // Check if any modal is visible
  bool hasVisibleModal() const;

  // Get the currently visible modal (nullptr if none)
  IModal *visibleModal();

  // Get the ID of the currently visible modal (empty if none)
  std::string visibleModalId() const;

  // Handle key input - routes to visible modal
  // Returns true if the key was consumed
  bool handleKey(const KeyEvent &event);

  // Render the visible modal
  void render(Renderer &renderer, int screenWidth, int screenHeight);

private:
  std::unordered_map<std::string, std::shared_ptr<IModal>> modals_;
  std::vector<std::string> registrationOrder_; // Preserve order for iteration
};

} // namespace zacta
