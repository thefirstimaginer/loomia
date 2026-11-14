// Actions SFML 3 - arquivos, undo/redo, seleção, ações de edição.

#include "editor.h"

#include <SFML/Window.hpp>

namespace loomia {

// Substitui glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS
bool isMouseLeftPressed(sf::RenderWindow& window) {
  return sf::Mouse::isButtonPressed(sf::Mouse::Left);
}

// Substitui glfwGetCursorPos(window_, &mx, &my)
void getMousePos(sf::RenderWindow& window, int& mx, int& my) {
  auto pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
  mx = static_cast<int>(pos.x);
  my = static_cast<int>(pos.y);
}

}  // namespace loomia