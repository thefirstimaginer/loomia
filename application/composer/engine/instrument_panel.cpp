// Painel de instrumentos - implementação
#include "instrument_panel.h"
#include <algorithm>

namespace loomia::composer {

InstrumentPanel::InstrumentPanel(const Config& config) : config_(config) {}

bool InstrumentPanel::handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos) {
  if (!event) return false;
  if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
    if (mouse->button == sf::Mouse::Button::Left) {
      for (const auto& hit : hitRects_) {
        if (hit.rect.contains(mousePos)) {
          if (hit.id.rfind("preset:", 0) == 0 && presetCallback_) {
            presetCallback_(hit.index);
          } else if (hit.id.rfind("track:", 0) == 0 && trackCallback_) {
            trackCallback_(hit.index, "select");
          } else if (hit.id.rfind("track_mute:", 0) == 0 && trackCallback_) {
            trackCallback_(hit.index, "mute");
          } else if (hit.id.rfind("track_solo:", 0) == 0 && trackCallback_) {
            trackCallback_(hit.index, "solo");
          } else if (hit.id.rfind("track_del:", 0) == 0 && trackCallback_) {
            trackCallback_(hit.index, "delete");
          } else if (hit.id == "add_track" && trackCallback_) {
            trackCallback_(-1, "add");
          }
          return true;
        }
      }
    }
  }
  return false;
}

void InstrumentPanel::draw(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  hitRects_.clear();

  sf::RectangleShape bg(area.size);
  bg.setPosition(area.position);
  bg.setFillColor(config_.backgroundColor);
  bg.setOutlineThickness(kBorderThickness);
  bg.setOutlineColor(kInk);
  target.draw(bg);

  float y = area.position.y + 10.f;
  float contentWidth = area.size.x - 20.f;

  drawHeader(target, font, y, area);
  y += 10.f;

  drawPresetList(target, font, y, area);
  y += 10.f;

  drawTrackList(target, font, y, area);
  y += 10.f;

  drawAddTrackButton(target, font, y, area);
}

void InstrumentPanel::drawHeader(sf::RenderTarget& target, const sf::Font& font, float& y, const sf::FloatRect& area) {
  drawText(target, font, "INSTRUMENTOS", area.position.x + 10.f, y, kFontSizeHeader, config_.textColor);
  y += 24.f;

  drawLine(target,
    sf::Vector2f(area.position.x + 10.f, y),
    sf::Vector2f(area.position.x + area.size.x - 10.f, y),
    kInk, kBorderThickness);
  y += 10.f;
}

void InstrumentPanel::drawPresetList(sf::RenderTarget& target, const sf::Font& font, float& y, const sf::FloatRect& area) {
  drawText(target, font, "PRESET", area.position.x + 10.f, y, kFontSizeSmall, kInkSoft);
  y += 20.f;

  float itemHeight = 28.f;
  float contentWidth = area.size.x - 20.f;
  for (size_t i = 0; i < presets_.size(); ++i) {
    const auto& preset = presets_[i];
    bool selected = static_cast<int>(i) == currentPreset_;

    sf::FloatRect itemRect = rect(area.position.x + 10.f, y, contentWidth, itemHeight);
    hitRects_.push_back({"preset:" + std::to_string(i), itemRect, static_cast<int>(i)});

    sf::Color fill = selected ? config_.itemSelectedColor : sf::Color::Transparent;
    if (fill.a > 0) {
      sf::RectangleShape itemBg(itemRect.size);
      itemBg.setPosition(itemRect.position);
      itemBg.setFillColor(fill);
      target.draw(itemBg);
    }

    std::string display = clip(preset.name, 22);
    if (selected) display = "▶ " + display;
    drawText(target, font, display, itemRect.position.x + 8.f, itemRect.position.y + 6.f,
             kFontSizeSmall, selected ? kInk : config_.textColor);

    y += itemHeight + 2.f;
  }
}

void InstrumentPanel::drawTrackList(sf::RenderTarget& target, const sf::Font& font, float& y, const sf::FloatRect& area) {
  if (!song_) return;

  drawLine(target,
    sf::Vector2f(area.position.x + 10.f, y),
    sf::Vector2f(area.position.x + area.size.x - 10.f, y),
    kInk, kBorderThickness);
  y += 10.f;

  drawText(target, font, "TRILHAS", area.position.x + 10.f, y, kFontSizeHeader, config_.textColor);
  y += 24.f;

  float itemHeight = 36.f;
  float contentWidth = area.size.x - 20.f;
  for (size_t i = 0; i < song_->tracks.size(); ++i) {
    const auto& track = song_->tracks[i];
    bool selected = static_cast<int>(i) == song_->selectedTrack;

    sf::FloatRect itemRect = rect(area.position.x + 10.f, y, contentWidth, itemHeight);
    hitRects_.push_back({"track:" + std::to_string(i), itemRect, static_cast<int>(i)});

    sf::Color fill = selected ? config_.itemSelectedColor : sf::Color::Transparent;
    if (fill.a > 0) {
      sf::RectangleShape itemBg(itemRect.size);
      itemBg.setPosition(itemRect.position);
      itemBg.setFillColor(fill);
      target.draw(itemBg);
    }

    sf::Color trackColor(
      (track.color >> 16) & 0xFF,
      (track.color >> 8) & 0xFF,
      track.color & 0xFF
    );
    sf::RectangleShape colorBar(sf::Vector2f(4.f, itemHeight - 4.f));
    colorBar.setPosition(sf::Vector2f(itemRect.position.x + 2.f, itemRect.position.y + 2.f));
    colorBar.setFillColor(trackColor);
    target.draw(colorBar);

    std::string name = track.muted ? "🔇 " + track.name : (track.solo ? "🔊 " + track.name : track.name);
    drawText(target, font, clip(name, 18), itemRect.position.x + 12.f, itemRect.position.y + 4.f,
             kFontSizeSmall, selected ? kInk : (track.muted ? kInkSoft : config_.textColor));

    if (currentPreset_ >= 0 && currentPreset_ < static_cast<int>(presets_.size()) && track.instrument == currentPreset_) {
      drawText(target, font, clip(presets_[track.instrument].name, 15),
               itemRect.position.x + 12.f, itemRect.position.y + 20.f, kFontSizeTiny, kInkSoft);
    }

    float btnX = itemRect.position.x + itemRect.size.x - 70.f;
    float btnY = itemRect.position.y + 4.f;
    float btnW = 20.f, btnH = 14.f;

    sf::FloatRect muteRect = rect(btnX, btnY, btnW, btnH);
    hitRects_.push_back({"track_mute:" + std::to_string(i), muteRect, static_cast<int>(i)});
    drawButton(target, font, muteRect, "M", track.muted, false, true);
    if (track.muted) {
      sf::RectangleShape muteFill(muteRect.size);
      muteFill.setPosition(muteRect.position);
      muteFill.setFillColor(withAlpha(kDanger, 100));
      target.draw(muteFill);
    }

    sf::FloatRect soloRect = rect(btnX + 22.f, btnY, btnW, btnH);
    hitRects_.push_back({"track_solo:" + std::to_string(i), soloRect, static_cast<int>(i)});
    drawButton(target, font, soloRect, "S", track.solo, false, true);
    if (track.solo) {
      sf::RectangleShape soloFill(soloRect.size);
      soloFill.setPosition(soloRect.position);
      soloFill.setFillColor(withAlpha(kOk, 100));
      target.draw(soloFill);
    }

    if (song_->tracks.size() > 1) {
      sf::FloatRect delRect = rect(btnX + 44.f, btnY, btnW, btnH);
      hitRects_.push_back({"track_del:" + std::to_string(i), delRect, static_cast<int>(i)});
      drawButton(target, font, delRect, "×", false, false, true);
    }

    y += itemHeight + 4.f;
  }
}

void InstrumentPanel::drawAddTrackButton(sf::RenderTarget& target, const sf::Font& font, float y, const sf::FloatRect& area) {
  float contentWidth = area.size.x - 20.f;
  sf::FloatRect btnRect = rect(area.position.x + 10.f, y, contentWidth, 32.f);
  hitRects_.push_back({"add_track", btnRect, -1});
  drawButton(target, font, btnRect, "+ NOVA TRILHA", true, false);
}

} // namespace loomia::composer