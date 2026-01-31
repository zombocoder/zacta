#include "ModalStack.hpp"

namespace zacta {

ModalStack::ModalStack() = default;
ModalStack::~ModalStack() = default;

void ModalStack::registerModal(const std::string &id,
                               std::shared_ptr<IModal> modal) {
  if (modals_.find(id) == modals_.end()) {
    registrationOrder_.push_back(id);
  }
  modals_[id] = std::move(modal);
}

IModal *ModalStack::getModal(const std::string &id) {
  auto it = modals_.find(id);
  if (it != modals_.end()) {
    return it->second.get();
  }
  return nullptr;
}

void ModalStack::showModal(const std::string &id) {
  // Hide all other modals first (only one visible at a time)
  hideAll();

  auto it = modals_.find(id);
  if (it != modals_.end() && it->second) {
    it->second->reset();
    it->second->show();
  }
}

void ModalStack::hideModal(const std::string &id) {
  auto it = modals_.find(id);
  if (it != modals_.end() && it->second) {
    it->second->hide();
  }
}

void ModalStack::hideAll() {
  for (auto &[id, modal] : modals_) {
    if (modal) {
      modal->hide();
    }
  }
}

bool ModalStack::hasVisibleModal() const {
  for (const auto &[id, modal] : modals_) {
    if (modal && modal->isVisible()) {
      return true;
    }
  }
  return false;
}

IModal *ModalStack::visibleModal() {
  for (auto &[id, modal] : modals_) {
    if (modal && modal->isVisible()) {
      return modal.get();
    }
  }
  return nullptr;
}

std::string ModalStack::visibleModalId() const {
  for (const auto &[id, modal] : modals_) {
    if (modal && modal->isVisible()) {
      return id;
    }
  }
  return "";
}

bool ModalStack::handleKey(const KeyEvent &event) {
  IModal *visible = visibleModal();
  if (visible) {
    return visible->handleKey(event);
  }
  return false;
}

void ModalStack::render(Renderer &renderer, int screenWidth, int screenHeight) {
  IModal *visible = visibleModal();
  if (visible) {
    visible->render(renderer, screenWidth, screenHeight);
  }
}

} // namespace zacta
