// Loomia Studio: editor visual de mapas .loom (peça principal).
//
// Reusa a engine do cliente: WorldRenderer (OpenGL 3.3), Vec3/Mat4 e o
// formato .loom (world.h). A UI é desenhada com overlay 2D próprio — sem
// toolkit externo, igual ao cliente.
#include "editor.h"
#include "templates.h"

#include <glad/glad.h>
#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include "font.h"
#include "renderer.h"
#include "world.h"

#include <cctype>
#include <unistd.h>

namespace {

double nowSeconds() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

}  // namespace

namespace loomia {

// ---------------------------------------------------------------- EditorApp
// ---------------------------------------------------------------- init

EditorApp::EditorApp() {
  // Estado inicial razoável (definido também no header por segurança).
  status_ = "Bem-vindo ao Loomia Studio!";
}

EditorApp::~EditorApp() { shutdown(); }

bool EditorApp::initWindow(std::string& error) {
  // Cria a janela SFML 3.
  sf::ContextSettings settings;
  settings.majorVersion = 3;
  settings.minorVersion = 3;
  settings.attributeFlags = sf::ContextSettings::Core;

  window_ = new sf::RenderWindow(sf::VideoMode(WINDOW_W, WINDOW_H), "Loomia Studio",
                                 sf::Style::Titlebar | sf::Style::Close, settings);
  if (!window_) {
    error = "não consegui criar a janela OpenGL 3.3 (a GPU suporta?)";
    return false;
  }
  window_->setActive(true);
  window_->setVerticalSyncEnabled(true);

  // Eventos SFML (fecha, resize, foco).
  while (std::optional<sf::Event> event = window_->pollEvent()) {
    if (event->is<sf::Event::Closed>()) {
      if (inEditor_ && dirty_) {
        confirmExit_ = true;
      } else {
        window_->close();
      }
    }
  }
  if (!window_->isOpen() && !confirmExit_) break;
  const double now = nowSeconds();

  // Fontes da UI: Comic Neue de misc/fonts. Os caminhos são resolvidos a
  // partir do executável (/proc/self/exe) e da env LOOMIA_STUDIO_ROOT, então
  // funciona no build/, no AppImage e em qualquer cwd.
  std::vector<std::string> fontCandidates;
  if (const char* root = std::getenv("LOOMIA_STUDIO_ROOT")) {
    fontCandidates.push_back(std::string(root) + "/misc/fonts/Comic_Neue/ComicNeue-Bold.ttf");
  }
  {
    char exe[4096] = {};
    const ssize_t len = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (len > 0) {
      std::string exeDir(exe, static_cast<size_t>(len));
      // exeDir = .../loomia-studio/build (ou onde o binário estiver)
      for (int up = 0; up <= 3; ++up) {
        std::string base = exeDir;
        for (int step = 0; step < up; ++step) base += "/..";
        fontCandidates.push_back(base + "/misc/fonts/Comic_Neue/ComicNeue-Bold.ttf");
        fontCandidates.push_back(base + "/../misc/fonts/Comic_Neue/ComicNeue-Bold.ttf");
      }
    }
  }
  for (const std::string& candidate : fontCandidates) {
    std::string fontError;
    if (font_.init(candidate, fontError)) break;
    fontError_ = fontError;
  }
  // Renderer das prévias dos templates (contexto já é o corrente).
  loadRecents();
  std::string previewError;
  // Ícones PNG: misc/icons/loomia-studio-icons. Resolve pelo LOOMIA_STUDIO_ROOT,
  // subindo diretórios a partir do executável até achar a pasta.
  {
    std::vector<std::string> candidates;
    if (const char* root = std::getenv("LOOMIA_STUDIO_ROOT")) {
      candidates.push_back(std::string(root) + "/misc/icons/loomia-studio-icons");
      candidates.push_back(std::string(root) + "/../misc/icons/loomia-studio-icons");
    }
    char exe[4096] = {};
    const ssize_t len = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (len > 0) {
      std::string exeDir(exe, static_cast<size_t>(len));
      for (int up = 0; up <= 3; ++up) {
        std::string base = exeDir;
        for (int step = 0; step < up; ++step) base += "/..";
        candidates.push_back(base + "/misc/icons/loomia-studio-icons");
        candidates.push_back(base + "/../misc/icons/loomia-studio-icons");
      }
    }
    for (const std::string& candidate : candidates) {
      if (icons_.init(candidate)) break;
    }
  }

  // UI inicializada com sucesso.
  ui_.init(error);

  return true;
}

void EditorApp::shutdown() {
  ui_.destroy();
  font_.destroy();
  icons_.destroy();
  renderer_.destroy();
  previewRenderer_.destroy();
  previewReady_ = false;

  if (window_) {
    window_->close();
    delete window_;
    window_ = nullptr;
  }
}

// ---------------------------------------------------------------- run

EditorResult EditorApp::run() {
  if (!initWindow(error_)) return EditorResult::Quit;

  // Estado inicial.
  status_ = "Bem-vindo ao Loomia Studio!";
  inEditor_ = false;
  dirty_ = false;
  confirmExit_ = false;

  // Main loop
  while (window_->isOpen()) {
    // Processa eventos.
    while (std::optional<sf::Event> event = window_->pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        window_->close();
      }
      if (event->is<sf::Event::Resized>()) {
        glViewport(0, 0, event->size.width, event->size.height);
      }
    }

    // Desenha a cena 3D.
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    renderer_.render();

    // Desenha o overlay 2D.
    ui_.beginFrame(window_->getSize().x, window_->getSize().y);
    // ... desenho da UI
    ui_.endFrame();

    window_->display();
  }

  shutdown();
  return EditorResult::Quit;
}

// ---------------------------------------------------------------- picking

EditorApp::RayHit EditorApp::pickBlock(double mouseX, double mouseY, int fbw, int fbh) {
  RayHit hit;
  // ... picking code using OpenGL directly
  return hit;
}

// ---------------------------------------------------------------- welcome

EditorResult runStudio() {
  EditorApp app;
  return app.run();
}

}  // namespace loomia