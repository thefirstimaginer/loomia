// Launcher: a interface que fica aberta enquanto o jogador navega no site.
//
// Abas: Bem-vindo (boas-vindas + entrar/criar conta no site) e Configurações
// (em breve). Não há mais abas de Conta, Perfil nem Avatar no cliente.
// O cliente não guarda credenciais nem avatar localmente.

#pragma once

#include <SFML/Graphics.hpp>

#include <optional>
#include <string>
#include <vector>

#include "args_parse.h"
#include "avatar.h"
#include "master_api.h"
#include "profile.h"
#include "renderer.h"

namespace loomia {

enum class LauncherTab { Welcome, Settings };

enum class LauncherResult {
  None,     // continua na janela
  Quit,     // fechar o cliente
  Play,     // o jogador pediu para entrar no mapa (`launch` preenchido)
};

class Launcher {
 public:
  Launcher(sf::RenderWindow& window, Profile& profile, MasterApi& api, HttpClient& http);

  /** Carrega fontes. Devolve false + erro se não achar o arquivo. */
  bool init(std::string& error);

  /** Processa eventos/UI e desenha um frame. */
  LauncherResult frame(const std::optional<sf::Event>& event, float dt);

  /** O link chegou (site chamou loomia://): entra direto no mapa. */
  void queueLaunch(const LaunchInfo& launch);
  bool hasPendingLaunch(LaunchInfo& launch);

  const std::string& message() const { return message_; }

  /** Remove o launch da fila (chamado quando o jogo realmente abre). */
  void popPendingLaunch();

 private:
  void drawWelcome(const sf::FloatRect& area);
  void drawSettings(const sf::FloatRect& area);
  void flushPreviews();
  void drawButton(const sf::FloatRect& area, const std::string& label, bool primary, bool hovered,
                  bool enabled = true);

  /** Áreas clicáveis do último frame (botões). */
  struct ButtonHit {
    std::string id;
    sf::FloatRect rect;
    bool enabled = true;
  };
  std::vector<ButtonHit> buttonRects_;

  sf::RenderWindow& window_;
  Profile& profile_;
  MasterApi& api_;
  HttpClient& http_;

  sf::Font font_;
  bool ready_ = false;

  LauncherTab tab_ = LauncherTab::Welcome;
  std::string message_;
  bool messageError_ = false;

  Vec3 cameraYaw_{0, 0.5f, 18};
  float spin_ = 0;
  bool serverOnline_ = false;
  int onlinePlayers_ = 0;
  float statusTimer_ = 0;

  std::vector<LaunchInfo> pendingLaunches_;
  std::string lastRefreshed_;

  // Clique pendente: resolvido depois do desenho (as áreas são do frame).
  sf::Vector2f pendingClick_{0, 0};
  bool hasClick_ = false;
  void processClick(const sf::Vector2f& point);

  WorldRenderer preview_;
  bool previewReady_ = false;
  std::string previewError_;
  struct PreviewJob {
    sf::FloatRect area;
    AvatarInfo avatar;
  };
  std::vector<PreviewJob> glQueue_;
};

}  // namespace loomia
