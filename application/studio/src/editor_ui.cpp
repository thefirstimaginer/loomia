// UI 2D com SFML 3 - welcome screen, toolbar, menus, status, modal, prévias 3D.

#include "editor.h"

#include <SFML/Graphics.hpp>

namespace loomia {

// Substitui glfwGetCursorPos(window_, &mx, &my)
void getMousePos(sf::RenderWindow& window, int& mx, int& my) {
  auto pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
  mx = static_cast<int>(pos.x);
  my = static_cast<int>(pos.y);
}

// Substitui glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS
bool isMouseLeftPressed(sf::RenderWindow& window) {
  return sf::Mouse::isButtonPressed(sf::Mouse::Left);
}

// Substitui glfwWindowShouldClose(window_)
bool shouldClose(sf::RenderWindow& window) {
  return window.shouldClose();
}

// Substitui glfwSwapBuffers(window_)
void swapBuffers(sf::RenderWindow& window) {
  window.display();
}

// Substitui glfwMakeContextCurrent(window)
void makeCurrent(sf::RenderWindow& window) {
  window.setActive(true);
}

// Substitui glfwSwapInterval(1)
void setVerticalSync(sf::RenderWindow& window, bool enabled) {
  window.setVerticalSyncEnabled(enabled);
}

}  // namespace loomia