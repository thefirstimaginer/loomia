// Gizmos SFML 3 - minicubos de face: picking e arrasto (move/escala).

#include "editor.h"

#include <SFML/Graphics.hpp>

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