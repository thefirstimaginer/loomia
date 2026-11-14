// Cena do jogo: janela SFML + render OpenGL do mapa, física local e rede UDP.
//
// O mapa é baixado SÓ para esta sessão (memória): ao sair, nada fica em disco.
#pragma once

#include <string>

#include <SFML/Graphics.hpp>

#include "avatar.h"
#include "font_renderer.h"
#include "net.h"
#include "physics.h"
#include "profile.h"
#include "renderer.h"
#include "world.h"

namespace loomia {

struct PlaySession {
  World world;
  std::string mapName;
  std::string server;
  std::string token;
  std::string appearanceJson;
  bool valid = false;
};

enum class GameResult { Quit, BackToLauncher };

enum class PauseMenuItem { LeaveWorld, ReloadCharacter, Settings, OnlinePlayers };

class GameScene {
 public:
  GameScene(Profile& profile);
  ~GameScene();

  /** Abre a janela e joga. Bloqueia até o jogador sair (Esc). */
  GameResult run(const PlaySession& session);

 private:
  bool initWindow(std::string& error);
  void shutdown();

  /** Desenha o HUD do jogo (chat, barra de mensagem, lista de jogadores). */
  void drawHud(int width, int height);
  /** Desenha o menu de pausa sobre o jogo. */
  void drawPauseMenu(int width, int height);
  /** Desenha texto alinhado à esquerda no HUD. */
  void drawTextHud(const std::string& text, float x, float y, const Color3& color,
                   float scale);

  Profile& profile_;
  sf::RenderWindow* window_ = nullptr;
  WorldRenderer renderer_;
  GameChannel channel_;
  std::string error_;
  FontRenderer fontRenderer_;
  bool fontReady_ = false;

  // Estado de pausa.
  bool paused_ = false;
  int pauseSelection_ = 0;
  bool escHeld_ = false;
  bool upHeld_ = false;
  bool downHeld_ = false;
  bool enterHeld_ = false;
  bool vHeld_ = false;

  // Chat local.
  struct ChatMessage {
    std::string text;
    double time;
  };
  std::vector<ChatMessage> chatMessages_;
  std::string chatInput_;
  bool chatFocused_ = false;

  // Jogadores online na sala.
  struct PlayerEntry {
    uint32_t id;
    std::string name;
  };
  std::vector<PlayerEntry> onlinePlayers_;
};

}  // namespace loomia
