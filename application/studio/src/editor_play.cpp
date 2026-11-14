// Loomia Studio: play test window com SFML 3.

#pragma once

#include "editor.h"

#include <SFML/Graphics.hpp>

namespace loomia {

struct PlayState {
  sf::RenderWindow* window = nullptr;
  World world;
  std::string mapName;
  std::string server;
  std::string token;
  std::string appearanceJson;
  bool valid = false;
};

struct PlaySession {
  World world;
  std::string mapName;
  std::string server;
  std::string token;
  std::string appearanceJson;
  bool valid = false;
};

enum class PlayResult { Quit, BackToLauncher };

class PlayTest {
 public:
  PlayTest(Profile& profile);
  ~PlayTest();

  PlayResult run();

 private:
  PlayState state_;
  EditorApp editor_;
  bool running_ = false;
};

}  // namespace loomia

// ---------------------------------------------------------------- implementation

loomia::PlayTest::PlayTest(Profile& profile) {
  // Construtor vazio - a janela é criada em run()
}

loomia::PlayResult loomia::PlayTest::run() {
  // Cria a janela SFML 3.
  sf::ContextSettings settings;
  settings.majorVersion = 3;
  settings.minorVersion = 3;
  settings.attributeFlags = sf::ContextSettings::Core;

  state_.window = new sf::RenderWindow(sf::VideoMode(sf::Vector2u(1024, 640)),
                                       "Loomia — teste do mapa (feche para voltar)",
                                       sf::State::Windowed, settings);
  if (!state_.window) {
    setStatus("Play: falha ao criar a janela de teste");
    return PlayResult::Quit;
  }
  state_.window->setActive(true);
  state_.window->setVerticalSyncEnabled(true);

  // Eventos SFML.
  while (std::optional<sf::Event> event = state_.window->pollEvent()) {
    if (event->is<sf::Event::Closed>()) {
      state_->window->close();
    }
  }
  if (!state_.window->isOpen()) {
    setStatus("Play: janela fechada");
    return PlayResult::Quit;
  }

  running_ = true;
  while (running_ && state_.window->isOpen()) {
    // Processa eventos.
    while (std::optional<sf::Event> event = state_.window->pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        running_ = false;
      }
    }

    // Desenha a cena.
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // ... desenho da world

    state_.window->display();
  }

  // Limpeza.
  state_.window->setActive(false);
  glfwTerminate();  // TODO: substituir por SFML shutdown se necessário
  state_.window->close();
  delete state_.window;
  state_.window = nullptr;

  running_ = false;
  return PlayResult::BackToLauncher;
}