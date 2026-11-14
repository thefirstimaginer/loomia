#include "launcher.h"

#include <glad/glad.h>

#include <algorithm>
#include <cstdio>
#include <functional>

namespace loomia {

namespace {

// Paleta do site do Loomia (mesma identidade visual).
const sf::Color kBackground(247, 244, 236);   // --paper
const sf::Color kPanel(255, 255, 255);        // --panel
const sf::Color kPanelSoft(255, 253, 247);    // campos (#fffdf7)
const sf::Color kLine(22, 32, 44);            // --ink (bordas)
const sf::Color kText(22, 32, 44);            // --ink
const sf::Color kMuted(76, 91, 108);          // --ink-soft
const sf::Color kAccent(233, 181, 43);        // --loomia
const sf::Color kAccentDark(200, 147, 26);    // --loomia-dark
const sf::Color kOk(46, 139, 87);             // --ok
const sf::Color kDanger(192, 57, 43);         // --danger
const sf::Color kGold(233, 181, 43);          // --loomia

std::string clip(const std::string& text, size_t max) {
  return text.size() <= max ? text : text.substr(0, max - 1) + "...";
}

sf::Color toColor(const Color3& color) { return sf::Color(color.r, color.g, color.b); }

sf::FloatRect rect(float x, float y, float width, float height) {
  return sf::FloatRect(sf::Vector2f(x, y), sf::Vector2f(width, height));
}

bool loadSystemFont(sf::Font& font) {
  const char* candidates[] = {
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
      "/System/Library/Fonts/Supplemental/Arial.ttf",
      "C:/Windows/Fonts/segoeui.ttf",
      "C:/Windows/Fonts/arial.ttf",
  };
  for (const char* path : candidates) {
    if (font.openFromFile(path)) return true;
  }
  return false;
}

void drawText(sf::RenderTarget& target, const sf::Font& font, const std::string& text, float x, float y,
              unsigned size, sf::Color color) {
  sf::Text label(font, text, size);
  label.setFillColor(color);
  label.setPosition(sf::Vector2f(x, y));
  target.draw(label);
}

void drawPanel(sf::RenderTarget& target, const sf::FloatRect& area, sf::Color fill, sf::Color outline,
               float thickness = 1.f) {
  sf::RectangleShape shape(area.size);
  shape.setPosition(area.position);
  shape.setFillColor(fill);
  shape.setOutlineThickness(thickness);
  shape.setOutlineColor(outline);
  target.draw(shape);
}

}  // namespace

Launcher::Launcher(sf::RenderWindow& window, Profile& profile, MasterApi& api, HttpClient& http)
    : window_(window), profile_(profile), api_(api), http_(http) {}

bool Launcher::init(std::string& error) {
  if (!loadSystemFont(font_)) {
    error = "não encontrei uma fonte do sistema (instale fonts-dejavu-core)";
    return false;
  }
  std::string rendererError;
  previewReady_ = preview_.init(rendererError);
  if (!previewReady_) previewError_ = rendererError;
  ready_ = true;
  return true;
}

void Launcher::queueLaunch(const LaunchInfo& launch) {
  if (!launch.valid) return;
  pendingLaunches_.push_back(launch);
}

bool Launcher::hasPendingLaunch(LaunchInfo& launch) {
  if (pendingLaunches_.empty()) return false;
  launch = pendingLaunches_.front();
  return true;
}

void Launcher::popPendingLaunch() {
  if (!pendingLaunches_.empty()) pendingLaunches_.erase(pendingLaunches_.begin());
}

// ---------------------------------------------------------------------------
// Desenho
// ---------------------------------------------------------------------------

void Launcher::flushPreviews() {
  // O OpenGL cru destrói o estado que o SFML usa para a UI (viewport, depth,
  // blend, textura da fonte): o texto virava um bloco preto. O fundo e os
  // previews são desenhados aqui, ANTES da fila 2D do SFML, e o estado volta
  // com resetGLStates().
  const sf::Vector2u size = window_.getSize();
  glViewport(0, 0, static_cast<int>(size.x), static_cast<int>(size.y));
  glDisable(GL_DEPTH_TEST);

  for (const PreviewJob& job : glQueue_) {
    const sf::FloatRect& area = job.area;
    const int cardY = static_cast<int>(static_cast<float>(size.y) - area.position.y - area.size.y);
    glScissor(static_cast<int>(area.position.x), cardY,
              static_cast<int>(area.size.x), static_cast<int>(area.size.y));
    glEnable(GL_SCISSOR_TEST);
    glViewport(static_cast<int>(area.position.x), cardY,
               static_cast<int>(area.size.x), static_cast<int>(area.size.y));
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.97f, 0.96f, 0.93f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);

    Camera camera;
    camera.position = Vec3{2.8f, 3.4f, 6.2f};
    camera.target = Vec3{0, 2.0f, 0};
    camera.fovDegrees = 42;
    const float aspect = area.size.x / std::max(1.0f, area.size.y);

    Avatar model;
    AvatarInfo shown = job.avatar;
    model.setup(shown.look);
    model.update(Vec3{0, 0, 0}, spin_, 0, 0);
    model.draw(preview_, camera, aspect);
  }
  glQueue_.clear();
  window_.resetGLStates();
}

void Launcher::drawButton(const sf::FloatRect& area, const std::string& label, bool primary,
                          bool hovered, bool enabled) {
  sf::Color fill = kPanelSoft;
  if (!enabled) fill = kPanel;
  else if (primary) fill = hovered ? kAccentDark : kAccent;
  else if (hovered) fill = kLine;
  drawPanel(window_, area, fill, kLine);

  const std::string shown = clip(label, 32);
  const float width = static_cast<float>(shown.size()) * 8.2f;
  sf::Text text(font_, shown, 15);
  text.setFillColor(primary ? sf::Color(22, 32, 44) : (enabled ? kText : kMuted));
  const sf::FloatRect bounds = text.getLocalBounds();
  text.setPosition(sf::Vector2f(area.position.x + (area.size.x - width) / 2 - bounds.position.x,
                                area.position.y + (area.size.y - bounds.size.y) / 2 - bounds.position.y));
  window_.draw(text);
}

// ---------------------------------------------------------------------------
// Abas
// ---------------------------------------------------------------------------

void Launcher::drawWelcome(const sf::FloatRect& area) {
  const float cx = area.position.x + area.size.x / 2.f;
  float y = area.position.y + 40;

  // Ícone do Loomia (quadrado com borda).
  drawPanel(window_, rect(cx - 48, y, 96, 96), kPanel, kLine, 3.f);
  drawText(window_, font_, "L", cx - 10, y + 28, 40, kAccent);
  y += 120;

  // Título.
  drawText(window_, font_, "Bem-vindo ao Loomia!", cx - 130, y, 30, kText);
  y += 50;

  // Subtítulo.
  drawText(window_, font_, "Cliente Loomia pronto.", cx - 110, y, 16, kMuted);
  y += 20;
  drawText(window_, font_, "Para começar, faça esses 3 passos:", cx - 150, y, 16, kMuted);
  y += 34;

  // Passo 1.
  drawText(window_, font_, "1 - Faça login no site ou crie uma conta", cx - 180, y, 14, kText);
  y += 24;
  // Passo 2.
  drawText(window_, font_, "2 - Crie seu avatar no site", cx - 130, y, 14, kText);
  y += 24;
  // Passo 3.
  drawText(window_, font_, "3 - Escolha um mundo e se divirta!", cx - 140, y, 14, kText);
  y += 50;

  // Botão Configurações (abre aba Settings com "em breve").
  buttonRects_.clear();
  buttonRects_.push_back({"welcome_settings", rect(cx - 110, y, 220, 34), true});
  drawButton(rect(cx - 110, y, 220, 34), "CONFIGURAÇÕES", false, false);
}

void Launcher::drawSettings(const sf::FloatRect& area) {
  const float cx = area.position.x + area.size.x / 2.f;
  float y = area.position.y + 60;

  drawText(window_, font_, "Configurações", cx - 70, y, 24, kText);
  y += 60;

  const struct {
    const char* label;
    const char* status;
  } tabs[] = {{"Geral", "em breve!"},
              {"Gráficos", "em breve!"},
              {"Som", "em breve!"},
              {"Chat", "em breve!"},
              {"Conexão", "em breve!"}};

  buttonRects_.clear();
  for (const auto& t : tabs) {
    buttonRects_.push_back({"settings:" + std::string(t.label),
                            rect(cx - 150, y, 300, 40), true});
    drawPanel(window_, rect(cx - 150, y, 300, 40), kPanelSoft, kLine);
    drawText(window_, font_, t.label, cx - 130, y + 10, 16, kText);
    drawText(window_, font_, t.status, cx + 40, y + 10, 14, kMuted);
    y += 52;
  }

  // Botão voltar.
  buttonRects_.push_back({"settings_back", rect(cx - 110, y + 10, 220, 34), true});
  drawButton(rect(cx - 110, y + 10, 220, 34), "VOLTAR", false, false);
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------

LauncherResult Launcher::frame(const std::optional<sf::Event>& event, float dt) {
  spin_ += dt * 0.6f;
  statusTimer_ += dt;
  if (statusTimer_ > 6.f) {
    statusTimer_ = 0;
    int players = 0;
    serverOnline_ = api_.online(players);
    onlinePlayers_ = players;
  }

  const sf::Vector2u size = window_.getSize();
  const sf::FloatRect area(sf::Vector2f(40.f, 110.f),
                           sf::Vector2f(static_cast<float>(size.x) - 80.f, static_cast<float>(size.y) - 180.f));

  // ---- eventos ----------------------------------------------------------
  if (event) {
    if (event->is<sf::Event::Closed>()) return LauncherResult::Quit;

    if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
      if (key->code == sf::Keyboard::Key::Escape) {
        if (tab_ == LauncherTab::Welcome) return LauncherResult::Quit;
        tab_ = LauncherTab::Welcome;
        return LauncherResult::None;
      }
    }

    if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
      if (mouse->button == sf::Mouse::Button::Left) {
        pendingClick_ = sf::Vector2f(static_cast<float>(mouse->position.x),
                                     static_cast<float>(mouse->position.y));
        hasClick_ = true;
      }
    }
  }

  // ---- desenho ----------------------------------------------------------
  window_.clear(kBackground);

  sf::RectangleShape bar(sf::Vector2f(static_cast<float>(size.x), 64.f));
  bar.setFillColor(kPanel);
  window_.draw(bar);
  drawText(window_, font_, "LOOMIA", 28, 16, 24, kGold);
  drawText(window_, font_, "cliente Loomia", 146, 24, 12, kMuted);

  sf::CircleShape dot(5);
  dot.setPosition(sf::Vector2f(static_cast<float>(size.x) - 300, 27));
  dot.setFillColor(serverOnline_ ? kOk : kDanger);
  window_.draw(dot);
  drawText(window_, font_,
           serverOnline_ ? "online - " + std::to_string(onlinePlayers_) + " jogando" : "offline",
           static_cast<float>(size.x) - 288, 24, 13, serverOnline_ ? kOk : kDanger);

  // Abas.
  buttonRects_.clear();
  float tabX = 300;
  struct TabDef {
    LauncherTab tab;
    const char* label;
    bool enabled;
  };
  const TabDef tabs[] = {{LauncherTab::Welcome, "Bem-vindo", true},
                         {LauncherTab::Settings, "Configurações", true}};
  for (const TabDef& def : tabs) {
    const float width = static_cast<float>(std::string(def.label).size()) * 9.f + 26.f;
    const bool active = (tab_ == def.tab) && (def.enabled);
    drawPanel(window_, rect(tabX, 16, width, 32), active ? kAccent : kPanelSoft, kLine);
    sf::Text label(font_, def.label, 14);
    label.setFillColor(active ? sf::Color(22, 32, 44) : (def.enabled ? kText : kMuted));
    label.setPosition(sf::Vector2f(tabX + 13, 22));
    window_.draw(label);
    if (def.enabled) {
      const LauncherTab target = def.tab;
      buttonRects_.push_back({"tab:" + std::to_string(static_cast<int>(target)), rect(tabX, 16, width, 32), true});
    }
    tabX += width + 8;
  }

  if (tab_ == LauncherTab::Welcome) {
    drawWelcome(area);
  } else if (tab_ == LauncherTab::Settings) {
    drawSettings(area);
  }

  // Rodapé: instrução do link.
  drawText(window_, font_, "Aguardando o \"Jogar\" no site do Loomia (link loomia://)...", 40,
           static_cast<float>(size.y) - 48, 13, kMuted);

  // ---- clique ----------------------------------------------------------
  if (hasClick_) {
    hasClick_ = false;
    processClick(pendingClick_);
  }

  // ---- 3D por último ----------------------------------------------------
  flushPreviews();

  window_.display();
  return LauncherResult::None;
}

void Launcher::processClick(const sf::Vector2f& point) {
  for (auto it = buttonRects_.rbegin(); it != buttonRects_.rend(); ++it) {
    if (!it->enabled || !it->rect.contains(point)) continue;
    const std::string action = it->id;
    if (action == "welcome_settings") {
      tab_ = LauncherTab::Settings;
    } else if (action == "settings_back") {
      tab_ = LauncherTab::Welcome;
    } else if (action.rfind("settings:", 0) == 0) {
      message_ = "Em breve!";
      messageError_ = false;
    } else if (action == "tab:0") {
      tab_ = LauncherTab::Welcome;
    } else if (action == "tab:1") {
      tab_ = LauncherTab::Settings;
    }
  }
}
}  // namespace loomia
