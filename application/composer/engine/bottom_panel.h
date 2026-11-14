// Painel inferior - propriedades da nota, configurações
#pragma once

#include <SFML/Graphics.hpp>
#include <functional>

#include "song.h"
#include "theme.h"

namespace loomia::composer {

class BottomPanel {
public:
  struct Config {
    float height;
    sf::Color backgroundColor;

    Config() : height(120.f), backgroundColor(kPanel) {}
  };

  BottomPanel(const Config& config = Config());

  void setSong(Song* song) { song_ = song; }
  void setSelectedNote(const Note* note) { selectedNote_ = note; }

  using NotePropertyCallback = std::function<void(const Note&)>;
  void setNotePropertyCallback(NotePropertyCallback cb) { notePropertyCallback_ = std::move(cb); }

  bool handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos);
  void draw(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);

private:
  void drawNoteProperties(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);
  void drawSongSettings(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);
  void drawFileActions(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);

  Config config_;
  Song* song_ = nullptr;
  const Note* selectedNote_ = nullptr;

  struct HitRect { std::string id; sf::FloatRect rect; };
  std::vector<HitRect> hitRects_;

  NotePropertyCallback notePropertyCallback_;
};

} // namespace loomia::composer