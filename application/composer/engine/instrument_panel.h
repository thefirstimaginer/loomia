// Painel de instrumentos - seleção de presets do SoundFont, trilhas
#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>

#include "song.h"
#include "theme.h"
#include "audio_engine.h"

namespace loomia::composer {

class InstrumentPanel {
public:
  struct Config {
    float width;
    sf::Color backgroundColor;
    sf::Color itemHoverColor;
    sf::Color itemSelectedColor;
    sf::Color textColor;
    sf::Color mutedColor;

    Config() : width(220.f), backgroundColor(kPanel), itemHoverColor(kPanelSoft),
               itemSelectedColor(kLoomia), textColor(kInk), mutedColor(kInkSoft) {}
  };

  InstrumentPanel(const Config& config = Config());

  void setSong(Song* song) { song_ = song; }
  void setPresets(const std::vector<SoundFontPreset>& presets) { presets_ = presets; }
  void setCurrentPreset(int index) { currentPreset_ = index; }

  using PresetCallback = std::function<void(int presetIndex)>;
  using TrackCallback = std::function<void(int trackIndex, const std::string& action)>;
  void setPresetCallback(PresetCallback cb) { presetCallback_ = std::move(cb); }
  void setTrackCallback(TrackCallback cb) { trackCallback_ = std::move(cb); }

  bool handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos);
  void draw(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);

private:
  void drawHeader(sf::RenderTarget& target, const sf::Font& font, float& y, const sf::FloatRect& area);
  void drawPresetList(sf::RenderTarget& target, const sf::Font& font, float& y, const sf::FloatRect& area);
  void drawTrackList(sf::RenderTarget& target, const sf::Font& font, float& y, const sf::FloatRect& area);
  void drawAddTrackButton(sf::RenderTarget& target, const sf::Font& font, float y, const sf::FloatRect& area);

  Config config_;
  Song* song_ = nullptr;
  std::vector<SoundFontPreset> presets_;
  int currentPreset_ = -1;

  struct HitRect { std::string id; sf::FloatRect rect; int index = -1; };
  std::vector<HitRect> hitRects_;

  PresetCallback presetCallback_;
  TrackCallback trackCallback_;
};

} // namespace loomia::composer