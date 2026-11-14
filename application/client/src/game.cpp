#include "game.h"

#include "labels.h"
#include "net.h"
#include "physics.h"
#include "profile.h"
#include "renderer.h"
#include "world.h"

#ifndef LOOMIA_DEBUG_BUILD
#define LOOMIA_DEBUG_BUILD 0
#endif

#include <SFML/Window.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <thread>

namespace loomia {

namespace {

double nowSeconds() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

struct OtherPlayer {
  Avatar avatar;
  Vec3 position{0, 0, 0};
  float yaw = 0;
  float speed = 0;
};

}  // namespace

GameScene::GameScene(Profile& profile) : profile_(profile) {
  // Tenta carregar a fonte Snowman.ttf de vários caminhos possíveis.
  const char* fontCandidates[] = {
      "../../misc/fonts/Snowman.ttf",
      "../misc/fonts/Snowman.ttf",
      "misc/fonts/Snowman.ttf",
      "/media/adryan/imaginedevel/Projetos/loomia/misc/fonts/Snowman.ttf",
  };
  for (const char* path : fontCandidates) {
    std::string err;
    if (fontRenderer_.init(err, path, 24)) {
      fontReady_ = true;
      std::printf("[loomia] fonte carregada: %s\n", path);
      break;
    }
  }
  if (!fontReady_) {
    std::printf("[loomia] aviso: não consegui carregar Snowman.ttf, usando fonte bitmap padrão\n");
  }
}

GameScene::~GameScene() { shutdown(); }

bool GameScene::initWindow(std::string& error) {
  // OpenGL 3.3 core: roda em GPUs de 2012+ (inclusive Intel HD integrada).
  sf::ContextSettings settings;
  settings.majorVersion = 3;
  settings.minorVersion = 3;
  settings.attributeFlags = sf::ContextSettings::Core;

  window_ = new sf::RenderWindow(sf::VideoMode({1280, 720}), "Loomia",
                                 sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed, settings);
  if (!window_) {
    error = "não consegui criar a janela OpenGL 3.3 (a GPU suporta?)";
    return false;
  }
  window_->setVerticalSyncEnabled(true);

  if (!renderer_.init(error)) {
    delete window_;
    window_ = nullptr;
    return false;
  }
  return true;
}

void GameScene::shutdown() {
  channel_.close();
  renderer_.destroy();
  if (window_) {
    delete window_;
    window_ = nullptr;
  }
}

GameResult GameScene::run(const PlaySession& session) {
  std::string error;
  if (!initWindow(error)) {
    std::fprintf(stderr, "[loomia] %s\n", error.c_str());
    error_ = error;
    return GameResult::BackToLauncher;
  }

  // ---- mapa (baixado só para esta sessão) ------------------------------
  std::string host;
  int port = 0;
  if (!parseServerAddress(session.server, host, port)) {
    std::fprintf(stderr, "[loomia] endereço de sala inválido: %s\n", session.server.c_str());
    return GameResult::BackToLauncher;
  }

  renderer_.upload(session.world);
  const std::vector<Collider> colliders = buildColliders(session.world);
  const float minY = worldMinY(session.world);

  // Título com contadores ao vivo (mapa, blocos, vértices, ping).
  const auto updateTitle = [this, &session](float ping) {
    char title[160];
    std::snprintf(title, sizeof(title), "Loomia - %s - Blocos: %zu - Vertices: %zu - Ping: %s",
                  session.mapName.c_str(), session.world.blocks.size(), renderer_.vertexCount(),
                  ping >= 0 ? std::to_string(static_cast<int>(ping)).c_str() : "--");
    window_->setTitle(title);
  };
  updateTitle(-1);

  std::string channelError;
  if (!channel_.connect(host, port, session.token, "Jogador", session.appearanceJson,
                        channelError, "")) {
    std::fprintf(stderr, "[loomia] %s\n", channelError.c_str());
    return GameResult::BackToLauncher;
  }

  // Espera o welcome (a sala valida o token). Até 6 s.
  const double connectedAt = nowSeconds();
  while (!channel_.hasWelcome() && nowSeconds() - connectedAt < 6.0) {
    channel_.poll();
    while (std::optional<sf::Event> event = window_->pollEvent()) {
      if (event->is<sf::Event::Closed>()) return GameResult::BackToLauncher;
    }
    if (!window_->isOpen()) return GameResult::BackToLauncher;
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  if (!channel_.hasWelcome()) {
    std::fprintf(stderr, "[loomia] a sala %s não respondeu (token %s...): %s\n", session.server.c_str(),
                 session.token.substr(0, 6).c_str(),
                 channel_.lastError().empty() ? "sem resposta ao hello" : channel_.lastError().c_str());
    return GameResult::BackToLauncher;
  }

  // ---- estado local ----------------------------------------------------
  CharacterState state;
  state.position = channel_.spawn();
  bool onGround = false;
  (void) onGround;

  Avatar me;
  me.setup(Appearance::fromJson(session.appearanceJson));
  me.setName("Jogador");

  std::map<uint32_t, OtherPlayer> others;

  Camera camera;
  float cameraYaw = 0.0f;
  float cameraPitch = -0.35f;
  float cameraDistance = 11.0f;

  uint32_t sequence = 0;
  double accumulator = 0;
  double lastTime = nowSeconds();
  double pingTimer = 0;
  uint32_t pingId = 0;
  bool firstPerson = false;
  bool debugHud = LOOMIA_DEBUG_BUILD;

  std::printf("[loomia] no mundo \"%s\" (sala %s)\n", session.mapName.c_str(), session.server.c_str());

  // ---- loop ------------------------------------------------------------
  sf::Clock clock;
  while (window_->isOpen()) {
    const double now = nowSeconds();
    float dt = static_cast<float>(now - lastTime);
    lastTime = now;
    dt = std::min(dt, 0.1f);

    // Processa eventos SFML (fecha janela, etc.).
    while (std::optional<sf::Event> event = window_->pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        window_->close();
      }
    }

    // Inputs.
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)) {
      if (!escHeld_) {
        paused_ = !paused_;
      }
      escHeld_ = true;
    } else {
      escHeld_ = false;
    }

    // Definir modo do cursor: capturado apenas em primeira pessoa e não pausado.
    if (firstPerson && !paused_) {
      window_->setMouseCursorGrabbed(true);
      window_->setMouseCursorVisible(false);
    } else {
      window_->setMouseCursorGrabbed(false);
      window_->setMouseCursorVisible(true);
    }

    if (paused_) {
      // Navegação no menu de pausa.
      if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) ||
          sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
        if (!upHeld_) {
          pauseSelection_ = (pauseSelection_ - 1 + 4) % 4;
          upHeld_ = true;
        }
      } else {
        upHeld_ = false;
      }
      if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) ||
          sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
        if (!downHeld_) {
          pauseSelection_ = (pauseSelection_ + 1) % 4;
          downHeld_ = true;
        }
      } else {
        downHeld_ = false;
      }
      if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter)) {
        if (!enterHeld_) {
          switch (static_cast<PauseMenuItem>(pauseSelection_)) {
            case PauseMenuItem::LeaveWorld:
              channel_.close();
              shutdown();
              return GameResult::BackToLauncher;
            case PauseMenuItem::ReloadCharacter:
              me.setup(Appearance::fromJson(session.appearanceJson));
              me.setName("Jogador");
              break;
            case PauseMenuItem::Settings:
              // Configurações (em breve).
              break;
            case PauseMenuItem::OnlinePlayers:
              // Lista já é mostrada no HUD.
              break;
          }
          paused_ = false;
        }
        enterHeld_ = true;
      } else {
        enterHeld_ = false;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    // Quando pausado, ainda renderizamos o mundo + menu de pausa abaixo.
    // Só processamos movimento/rede se não estiver pausado.
    if (!paused_) {
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::V)) {
      if (!vHeld_) firstPerson = !firstPerson;
      vHeld_ = true;
    } else {
      vHeld_ = false;
    }
    // F3 liga/desliga o HUD de debug (sempre disponível na build debug).
    static bool f3Held = false;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::F3)) {
      if (!f3Held) debugHud = !debugHud;
      f3Held = true;
    } else {
      f3Held = false;
    }

    const bool forward = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
                         sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up);
    const bool back = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
                      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);
    const bool left = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
                      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);
    const bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);
    const bool jump = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);

    // Gira a câmera com o botão direito (drag).
    const sf::Vector2i mousePos = sf::Mouse::getPosition(*window_);
    const double mouseX = static_cast<double>(mousePos.x);
    const double mouseY = static_cast<double>(mousePos.y);
    static double lastMouseX = mouseX, lastMouseY = mouseY;
    if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Right) || firstPerson) {
      cameraYaw -= static_cast<float>(mouseX - lastMouseX) * 0.004f;
      cameraPitch -= static_cast<float>(mouseY - lastMouseY) * 0.003f;
      cameraPitch = clampf(cameraPitch, -1.2f, 1.2f);
    }
    lastMouseX = mouseX;
    lastMouseY = mouseY;

    // Movimento relativo à câmera.
    // W = andar para frente (direção da câmera)
    // S = andar para trás
    // A = andar para a esquerda (strafe)
    // D = andar para a direita (strafe)
    // O personagem SEMPRE olha para onde a câmera aponta (sem rotação independente).
    float moveX = 0, moveZ = 0;
    if (forward) moveZ += 1;
    if (back) moveZ -= 1;
    if (right) moveX -= 1;   // D: direita da câmera
    if (left) moveX += 1;   // A: esquerda da câmera
    if (moveX != 0 || moveZ != 0) {
      // Vetor frente da câmera (onde ela está olhando).
      const float fx = std::sin(cameraYaw);
      const float fz = std::cos(cameraYaw);
      // Vetor direita da câmera (perpendicular à frente, 90° no sentido horário).
      const float rx = fz;
      const float rz = -fx;
      // Combina frente e direita para obter o movimento no mundo.
      float worldX = fx * moveZ + rx * moveX;
      float worldZ = fz * moveZ + rz * moveX;
      const float len = std::sqrt(worldX * worldX + worldZ * worldZ);
      if (len > 0) {
        worldX /= len;
        worldZ /= len;
      }
      moveX = worldX;
      moveZ = worldZ;
    }

    // Rotação suave (lerp) do personagem na direção do movimento.
    // Isso evita o giro brusco ao mudar de direção.
    float targetYaw = state.yaw;
    if (moveX != 0 || moveZ != 0) {
      targetYaw = std::atan2(moveX, moveZ);
    }
    // Interpola linearmente entre o yaw atual e o alvo.
    float yawDiff = targetYaw - state.yaw;
    while (yawDiff > 3.14159265f) yawDiff -= 6.2831853f;
    while (yawDiff < -3.14159265f) yawDiff += 6.2831853f;
    state.yaw += yawDiff * std::min(dt * 6.0f, 1.0f);

    // Previsão local a 30 Hz.
    accumulator += dt;
    while (accumulator >= PhysicsConstants::tickDt) {
      accumulator -= PhysicsConstants::tickDt;
      MoveInput input;
      input.moveX = moveX;
      input.moveZ = moveZ;
      input.jump = jump;
      state = step(state, input, colliders);
      sequence++;
      channel_.sendInput(sequence, moveX, moveZ, jump, state.yaw);
      channel_.pushPending(sequence, moveX, moveZ, jump);
    }

    // Rede.
    channel_.poll();
    channel_.dropAcknowledged(channel_.ack());
    pingTimer += dt;
    if (pingTimer > 1.0) {
      pingTimer = 0;
      channel_.ping(++pingId, nowSeconds());
      updateTitle(channel_.pingMs());
    }

    // Outros jogadores.
    others.clear();
    for (const PlayerSnapshot& snapshot : channel_.players()) {
      OtherPlayer& entry = others[snapshot.idP];
      if (entry.avatar.name().empty()) {
        Appearance look;
        if (!snapshot.appearanceJson.empty()) look = Appearance::fromJson(snapshot.appearanceJson);
        if (!snapshot.name.empty()) look.username = snapshot.name;
        entry.avatar.setup(look);
        entry.position = snapshot.position;
      }
      const float dx = snapshot.position.x - entry.position.x;
      const float dz = snapshot.position.z - entry.position.z;
      entry.speed = std::sqrt(dx * dx + dz * dz) / std::max(0.001f, dt);
      entry.position = snapshot.position;
      entry.yaw = snapshot.yaw;
      entry.avatar.update(entry.position, entry.yaw, entry.speed, dt);
    }

    me.update(state.position, state.yaw, std::sqrt(state.velocity.x * state.velocity.x +
                                                    state.velocity.z * state.velocity.z),
              dt);
    }  // if (!paused_)

    // Câmera orbital (ou primeira pessoa).
    const Vec3 focus{state.position.x, state.position.y + PhysicsConstants::eyeHeight, state.position.z};
    if (firstPerson) {
      const float pitch = clampf(cameraPitch, -1.2f, 1.2f);
      camera.position = focus;
      camera.target = focus + Vec3{std::sin(cameraYaw) * std::cos(pitch), -std::sin(pitch),
                                   std::cos(cameraYaw) * std::cos(pitch)};
      camera.fovDegrees = 75;
    } else {
      const float pitch = clampf(cameraPitch, -0.45f, -0.05f);
      const float horizontal = std::cos(pitch) * cameraDistance;
      camera.position = focus + Vec3{-std::sin(cameraYaw) * horizontal, -std::sin(pitch) * cameraDistance,
                                     -std::cos(cameraYaw) * horizontal};
      camera.target = focus;
      camera.fovDegrees = 70;
    }

    // ---- render --------------------------------------------------------
    const sf::Vector2u size = window_->getSize();
    int width = static_cast<int>(size.x), height = static_cast<int>(size.y);
    if (width > 0 && height > 0) {
      glViewport(0, 0, width, height);
      const World& world = session.world;
      glClearColor(world.sky.rf(), world.sky.gf(), world.sky.bf(), 1.0f);
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
      glEnable(GL_DEPTH_TEST);
      glEnable(GL_CULL_FACE);
      const float aspect = static_cast<float>(width) / std::max(1, height);

      renderer_.useWorldShader();
      renderer_.draw(camera, aspect);
      if (!firstPerson) me.draw(renderer_, camera, aspect);
      for (auto& [id, other] : others) {
        (void) id;
        other.avatar.draw(renderer_, camera, aspect);
      }

      // Nomes flutuando acima dos personagens (estilo 2008).
      if (fontReady_) {
        glDisable(GL_CULL_FACE);
        const Mat4 viewProjection = camera.projection(aspect) * camera.view();
        const float scale = std::max(1.2f, static_cast<float>(height) / 480.f);
        float screenX = 0, screenY = 0;
        auto drawName = [&](const Vec3& feet, const std::string& name, const Color3& color) {
          if (name.empty()) return;
          const Vec3 head{feet.x, feet.y + Avatar::nameHeight, feet.z};
          if (!LabelRenderer::project(viewProjection, head, width, height, screenX, screenY)) return;
          // screenY vem com Y=0 no topo (LabelRenderer). O shader do FontRenderer já
          // faz 1.0 - screen.y / uViewport.y * 2.0, então passar screenY diretamente
          // coloca o texto na posição correta.
          float textW = fontRenderer_.textWidth(name, scale * 0.6f);
          fontRenderer_.drawText(screenX - textW / 2.f, screenY, name, color, scale * 0.6f, 1.0f);
        };
        if (!firstPerson) drawName(state.position, me.name(), Color3{255, 255, 255});
        for (auto& [id, other] : others) {
          (void) id;
          drawName(other.position, other.avatar.name(), Color3{232, 238, 251});
        }
      }

      // HUD de debug (build loomia-client-debug): ping, rede, blocos, coords.
      if (debugHud && fontReady_) {
        const bool online = channel_.hasWelcome() && channel_.isOpen();
        const float ping = channel_.pingMs();
        char line1[96];
        std::snprintf(line1, sizeof(line1), "ping %s  rede %s",
                      ping >= 0 ? std::to_string(static_cast<int>(ping)).c_str() : "--",
                      online ? "ok" : "off");
        char line2[96];
        std::snprintf(line2, sizeof(line2), "blocos %zu  sala %u",
                      session.world.blocks.size(), channel_.localId());
        char line3[96];
        std::snprintf(line3, sizeof(line3), "x %.1f  y %.1f  z %.1f", state.position.x,
                      state.position.y, state.position.z);
        const Color3 hudColor{140, 255, 140};
        const float scale = std::max(1.5f, static_cast<float>(height) / 640.f);
        const float x0 = 12, y0 = 14;
        fontRenderer_.drawText(x0 + 60 * scale, y0, line1, hudColor, scale, 0.9f);
        fontRenderer_.drawText(x0 + 60 * scale, y0 + 18 * scale, line2, hudColor, scale, 0.9f);
        fontRenderer_.drawText(x0 + 60 * scale, y0 + 36 * scale, line3, hudColor, scale, 0.9f);
      }
    }

    // HUD do jogo: chat, barra de mensagem e lista de jogadores.
    if (fontReady_) {
      drawHud(width, height);
    }

    // Menu de pausa (sobrepõe tudo).
    if (paused_ && fontReady_) {
      drawPauseMenu(width, height);
    }

    window_->display();
  }

  channel_.close();
  shutdown();
  return GameResult::BackToLauncher;
}

void GameScene::drawHud(int width, int height) {
  if (!fontReady_) return;
  const float scale = std::max(1.2f, static_cast<float>(height) / 480.f);

  // ---- Chat: canto superior esquerdo -----------------------------------
  float chatX = 12, chatY = 14;
  fontRenderer_.begin(width, height);
  fontRenderer_.drawText(chatX + 40, chatY, "CHAT", Color3{255, 255, 255}, scale, 0.9f);
  chatY += 20 * scale;
  // Mostra as últimas mensagens (mais recente embaixo).
  size_t start = chatMessages_.size() > 6 ? chatMessages_.size() - 6 : 0;
  for (size_t i = start; i < chatMessages_.size(); i++) {
    fontRenderer_.drawText(chatX + 40, chatY, chatMessages_[i].text,
                           Color3{232, 238, 251}, scale * 0.85f, 0.85f);
    chatY += 16 * scale;
  }
  fontRenderer_.end();

  // ---- Barra de mensagem: borda inferior -------------------------------
  fontRenderer_.begin(width, height);
  const float barY = static_cast<float>(height) - 26;
  drawTextHud("Clique aqui ou pressione \"/\" para mandar mensagens", 12, barY,
              Color3{200, 200, 200}, scale * 0.9f);
  if (!chatInput_.empty()) {
    drawTextHud(">" + chatInput_, 12, barY, Color3{255, 255, 255}, scale * 0.9f);
  }
  fontRenderer_.end();

  // ---- Lista de jogadores: canto superior direito ----------------------
  fontRenderer_.begin(width, height);
  float textW = fontRenderer_.textWidth("JOGADORES ONLINE", scale);
  fontRenderer_.drawText(static_cast<float>(width) - 40 - textW, 14,
                         "JOGADORES ONLINE", Color3{255, 255, 255}, scale, 0.9f);
  float listY = 34;
  for (const auto& entry : onlinePlayers_) {
    textW = fontRenderer_.textWidth(entry.name, scale);
    fontRenderer_.drawText(static_cast<float>(width) - 40 - textW, listY,
                           entry.name, Color3{232, 238, 251}, scale * 0.85f, 0.85f);
    listY += 18 * scale;
  }
  fontRenderer_.end();
}

void GameScene::drawTextHud(const std::string& text, float x, float y, const Color3& color,
                            float scale) {
  if (!fontReady_) return;
  fontRenderer_.drawText(x, y, text, color, scale, 0.9f);
}

void GameScene::drawPauseMenu(int width, int height) {
  if (!fontReady_) return;
  LabelRenderer labels;
  std::string error;
  if (!labels.init(error)) return;
  const float scale = std::max(1.2f, static_cast<float>(height) / 480.f);
  const float panelW = 340.f, panelH = 240.f;
  const float panelX = (static_cast<float>(width) - panelW) / 2.f;
  const float panelY = (static_cast<float>(height) - panelH) / 2.f;

  // Fundo escuro semitransparente sobre toda a tela.
  labels.begin(width, height);
  labels.drawRect(0, 0, static_cast<float>(width), static_cast<float>(height),
                  Color3{0, 0, 0}, 0.6f);
  labels.end();

  // Card branco com borda preta grossa (estilo launcher do cliente).
  labels.begin(width, height);
  labels.drawRect(panelX, panelY, panelW, panelH, Color3{255, 255, 255}, 1.0f);
  labels.end();

  // Borda preta grossa do card (desenhada em 4 lados).
  labels.begin(width, height);
  labels.drawRect(panelX, panelY, panelW, 4.f, Color3{22, 32, 44}, 1.0f);   // topo
  labels.drawRect(panelX, panelY + panelH - 4.f, panelW, 4.f, Color3{22, 32, 44}, 1.0f);  // baixo
  labels.drawRect(panelX, panelY, 4.f, panelH, Color3{22, 32, 44}, 1.0f);   // esquerda
  labels.drawRect(panelX + panelW - 4.f, panelY, 4.f, panelH, Color3{22, 32, 44}, 1.0f);  // direita
  labels.end();

  // Título do menu (preto, dentro do card).
  fontRenderer_.begin(width, height);
  float titleW = fontRenderer_.textWidth("PAUSA", scale * 1.5f);
  fontRenderer_.drawText(static_cast<float>(width) / 2.f - titleW / 2.f,
                         panelY + 36, "PAUSA", Color3{22, 32, 44}, scale * 1.5f, 1.0f);
  fontRenderer_.end();

  // Botões do menu (fundo branco, borda preta, texto preto; selecionado = amarelo loomia).
  const struct {
    PauseMenuItem item;
    const char* label;
  } items[] = {{PauseMenuItem::LeaveWorld, "SAIR DO MUNDO"},
               {PauseMenuItem::ReloadCharacter, "RECARREGAR PERSONAGEM"},
               {PauseMenuItem::Settings, "CONFIGURAÇÕES"},
               {PauseMenuItem::OnlinePlayers, "JOGADORES ONLINE"}};

  const float btnW = 200.f, btnH = 28.f;
  const float btnY0 = panelY + 110.f;

  fontRenderer_.begin(width, height);
  for (size_t i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
    const bool selected = static_cast<int>(i) == pauseSelection_;
    const float btnY = btnY0 + static_cast<float>(i) * 38.f;
    const float btnX = (static_cast<float>(width) - btnW) / 2.f;

    // Fundo do botão: branco (ou amarelo loomia se selecionado).
    Color3 btnBg = selected ? Color3{233, 181, 43} : Color3{255, 255, 255};
    Color3 btnText = Color3{22, 32, 44};
    Color3 btnBorder = Color3{22, 32, 44};

    // Desenha retângulo do botão.
    labels.drawRect(btnX, btnY, btnW, btnH, btnBg, 1.0f);

    // Borda do botão.
    labels.drawRect(btnX, btnY, btnW, 2.f, btnBorder, 1.0f);       // topo
    labels.drawRect(btnX, btnY + btnH - 2.f, btnW, 2.f, btnBorder, 1.0f);  // baixo
    labels.drawRect(btnX, btnY, 2.f, btnH, btnBorder, 1.0f);       // esquerda
    labels.drawRect(btnX + btnW - 2.f, btnY, 2.f, btnH, btnBorder, 1.0f);  // direita

    // Texto do botão (preto, centralizado no botão).
    float textW = fontRenderer_.textWidth(items[i].label, scale * 0.85f);
    fontRenderer_.drawText(static_cast<float>(width) / 2.f - textW / 2.f,
                           btnY + btnH / 2.f - 4.f, items[i].label,
                           btnText, scale * 0.85f, 1.0f);
  }
  fontRenderer_.end();
  labels.end();
}

}  // namespace loomia
