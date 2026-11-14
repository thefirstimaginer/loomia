// Painel inferior - implementação
#include "bottom_panel.h"
#include <algorithm>

namespace loomia::composer {

BottomPanel::BottomPanel(const Config& config) : config_(config) {}

bool BottomPanel::handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos) {
  if (!event) return false;
  if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
    if (mouse->button == sf::Mouse::Button::Left) {
      for (const auto& hit : hitRects_) {
        if (hit.rect.contains(mousePos)) {
          return true;
        }
      }
    }
  }
  return false;
}

void BottomPanel::draw(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  hitRects_.clear();

  sf::RectangleShape bg(area.size);
  bg.setPosition(area.position);
  bg.setFillColor(config_.backgroundColor);
  bg.setOutlineThickness(kBorderThickness);
  bg.setOutlineColor(kInk);
  target.draw(bg);

  drawNoteProperties(target, font, area);
  drawSongSettings(target, font, area);
  drawFileActions(target, font, area);
}

void BottomPanel::drawNoteProperties(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  float x = area.position.x + 20.f;
  float y = area.position.y + 10.f;

  drawText(target, font, "NOTA SELECIONADA", x, y, kFontSizeHeader, kInk);
  y += 28.f;

  if (!selectedNote_) {
    drawText(target, font, "(nenhuma nota selecionada)", x, y, kFontSizeBody, kInkSoft);
    return;
  }

  const Note& n = *selectedNote_;

  float colW = 140.f;
  float rowH = 24.f;

  drawText(target, font, "Altura:", x, y, kFontSizeSmall, kInkSoft);
  std::string pitchStr = pitchToName(n.pitch) + " (" + std::to_string(n.pitch) + ")";
  drawText(target, font, pitchStr, x + 80.f, y, kFontSizeBody, kInk);
  y += rowH;

  drawText(target, font, "Posição:", x, y, kFontSizeSmall, kInkSoft);
  if (song_) {
    double sec = song_->tickToSeconds(n.tick);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d ticks (%.2fs)", n.tick, sec);
    drawText(target, font, buf, x + 80.f, y, kFontSizeBody, kInk);
  }
  y += rowH;

  drawText(target, font, "Duração:", x, y, kFontSizeSmall, kInkSoft);
  if (song_) {
    double durSec = song_->tickToSeconds(n.duration);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d ticks (%.2fs)", n.duration, durSec);
    drawText(target, font, buf, x + 80.f, y, kFontSizeBody, kInk);
  }
  y += rowH;

  drawText(target, font, "Velocidade:", x, y, kFontSizeSmall, kInkSoft);
  drawText(target, font, std::to_string(n.velocity), x + 80.f, y, kFontSizeBody, kInk);
  y += rowH;

  drawText(target, font, "Instrumento:", x, y, kFontSizeSmall, kInkSoft);
  drawText(target, font, std::to_string(n.instrument), x + 80.f, y, kFontSizeBody, kInk);
}

void BottomPanel::drawSongSettings(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  if (!song_) return;

  float x = area.position.x + area.size.x / 2.f - 100.f;
  float y = area.position.y + 10.f;

  drawText(target, font, "CANÇÃO", x, y, kFontSizeHeader, kInk);
  y += 28.f;

  float rowH = 24.f;

  drawText(target, font, "BPM:", x, y, kFontSizeSmall, kInkSoft);
  drawText(target, font, std::to_string(song_->bpm), x + 60.f, y, kFontSizeBody, kInk);
  y += rowH;

  drawText(target, font, "Métrica:", x, y, kFontSizeSmall, kInkSoft);
  char sig[16];
  std::snprintf(sig, sizeof(sig), "%d/%d", song_->timeSignatureNum, song_->timeSignatureDen);
  drawText(target, font, sig, x + 60.f, y, kFontSizeBody, kInk);
  y += rowH;

  drawText(target, font, "PPQN:", x, y, kFontSizeSmall, kInkSoft);
  drawText(target, font, std::to_string(song_->ticksPerBeat), x + 60.f, y, kFontSizeBody, kInk);
  y += rowH;

  double totalSec = song_->tickToSeconds(song_->getTotalTicks());
  int min = static_cast<int>(totalSec) / 60;
  int sec = static_cast<int>(totalSec) % 60;
  char dur[32];
  std::snprintf(dur, sizeof(dur), "%d:%02d", min, sec);
  drawText(target, font, "Duração:", x, y, kFontSizeSmall, kInkSoft);
  drawText(target, font, dur, x + 60.f, y, kFontSizeBody, kInk);
}

void BottomPanel::drawFileActions(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  float x = area.position.x + area.size.x - 180.f;
  float y = area.position.y + 10.f;
  float btnW = 160.f, btnH = 32.f;

  drawText(target, font, "ARQUIVO", x, y, kFontSizeHeader, kInk);
  y += 28.f;

  sf::FloatRect newRect = rect(x, y, btnW, btnH);
  drawButton(target, font, newRect, "NOVO", true, false);
  hitRects_.push_back({"file_new", newRect});
  y += btnH + 8.f;

  sf::FloatRect openRect = rect(x, y, btnW, btnH);
  drawButton(target, font, openRect, "ABRIR...", false, false);
  hitRects_.push_back({"file_open", openRect});
  y += btnH + 8.f;

  sf::FloatRect saveRect = rect(x, y, btnW, btnH);
  drawButton(target, font, saveRect, "SALVAR", true, false);
  hitRects_.push_back({"file_save", saveRect});
  y += btnH + 8.f;

  sf::FloatRect exportRect = rect(x, y, btnW, btnH);
  drawButton(target, font, exportRect, "EXPORTAR MIDI", false, false);
  hitRects_.push_back({"file_export", exportRect});
}

} // namespace loomia::composer