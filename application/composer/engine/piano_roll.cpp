// Piano Roll / Grade de notas - implementação
#include "piano_roll.h"
#include <algorithm>
#include <cmath>

namespace loomia::composer {

PianoRoll::PianoRoll(const Config& config) : config_(config) {
  rebuildPianoKeys();
}

void PianoRoll::rebuildPianoKeys() {
  pianoKeys_.clear();
  for (int pitch = config_.visiblePitchMax; pitch >= config_.visiblePitchMin; --pitch) {
    int noteInOctave = pitch % 12;
    bool isBlack = (noteInOctave == 1 || noteInOctave == 3 || noteInOctave == 6 ||
                    noteInOctave == 8 || noteInOctave == 10);
    pianoKeys_.push_back({pitch, {}, isBlack});
  }
}

bool PianoRoll::handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos) {
  if (!song_ || viewArea_.size.x <= 0) return false;

  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  bool inGrid = gridArea.contains(mousePos);
  bool inPiano = mousePos.x >= viewArea_.position.x - 60.f && mousePos.x < viewArea_.position.x;

  if (event) {
    if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
      if (key->code == sf::Keyboard::Key::Num1) currentTool_ = Tool::Pencil;
      else if (key->code == sf::Keyboard::Key::Num2) currentTool_ = Tool::Eraser;
      else if (key->code == sf::Keyboard::Key::Num3) currentTool_ = Tool::Select;
      else if (key->code == sf::Keyboard::Key::Escape) {
        isSelecting_ = false;
        return true;
      }
    }

    if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
      if (mouse->button == sf::Mouse::Button::Left) {
        if (inGrid) return handleMousePress(mousePos);
        else if (inPiano) {
          int pitch = getPitchAtY(mousePos.y);
          if (pitch >= 0 && song_ && activeTrack_ >= 0 && activeTrack_ < static_cast<int>(song_->tracks.size())) {
            song_->tracks[activeTrack_].notes.push_back(Note{pitch, 0, 480, 100, activeTrack_});
          }
        }
      } else if (mouse->button == sf::Mouse::Button::Right) {
        if (inGrid) currentTool_ = Tool::Eraser;
      }
    }

    if (const auto* mouse = event->getIf<sf::Event::MouseButtonReleased>()) {
      if (mouse->button == sf::Mouse::Button::Left) {
        if (inGrid) handleMouseRelease(mousePos);
      }
      if (mouse->button == sf::Mouse::Button::Right) currentTool_ = Tool::Pencil;
    }

    if (const auto* mouse = event->getIf<sf::Event::MouseMoved>()) {
      if (inGrid) handleMouseMove(mousePos);
    }

    if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
      if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift)) {
          scrollX_ -= wheel->delta * 50.f;
          scrollX_ = std::max(0.f, scrollX_);
        } else {
          pitchOffset_ -= static_cast<int>(wheel->delta);
          pitchOffset_ = std::clamp(pitchOffset_, 0, kMaxPitch - config_.visiblePitchMin);
        }
      }
      if (wheel->wheel == sf::Mouse::Wheel::Vertical &&
          (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RControl))) {
        int newTpp = config_.ticksPerPixel - static_cast<int>(wheel->delta);
        setTicksPerPixel(newTpp);
      }
    }
  }

  return false;
}

void PianoRoll::update(float dt, const sf::Vector2f& mousePos) {
  if (!song_ || viewArea_.size.x <= 0) return;

  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  hoverValid_ = gridArea.contains(mousePos);
  if (hoverValid_) {
    hoverTick_ = getTickAtX(mousePos.x);
    hoverPitch_ = getPitchAtY(mousePos.y);
  } else {
    hoverTick_ = -1;
    hoverPitch_ = -1;
  }
}

void PianoRoll::draw(sf::RenderTarget& target, const sf::Font& font, int playheadTick) {
  if (viewArea_.size.x <= 0 || viewArea_.size.y <= 0) return;

  // SFML 3: usa View padrão para UI 2D
  drawBackground(target);
  drawGrid(target);
  drawPianoKeys(target, font);
  drawNotes(target);
  drawPlayhead(target, playheadTick);
  drawSelection(target);
}

void PianoRoll::drawBackground(sf::RenderTarget& target) {
  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  sf::RectangleShape bg(gridArea.size);
  bg.setPosition(gridArea.position);
  bg.setFillColor(config_.backgroundColor);
  target.draw(bg);

  sf::RectangleShape pianoBg(sf::Vector2f(60.f, viewArea_.size.y));
  pianoBg.setPosition(sf::Vector2f(viewArea_.position.x - 60.f, viewArea_.position.y));
  pianoBg.setFillColor(kPanel);
  pianoBg.setOutlineThickness(kBorderThickness);
  pianoBg.setOutlineColor(kInk);
  target.draw(pianoBg);
}

void PianoRoll::drawGrid(sf::RenderTarget& target) {
  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  if (!song_) return;

  int ticksPerBeat = song_->ticksPerBeat;
  int ticksPerMeasure = ticksPerBeat * song_->timeSignatureNum;

  int startTick = static_cast<int>(scrollX_ * config_.ticksPerPixel);
  int endTick = startTick + static_cast<int>(gridArea.size.x * config_.ticksPerPixel);
  startTick = (startTick / ticksPerBeat) * ticksPerBeat;

  for (int tick = startTick; tick <= endTick; tick += ticksPerBeat) {
    float x = gridArea.position.x + (tick - scrollX_ * config_.ticksPerPixel) / static_cast<float>(config_.ticksPerPixel);

    bool isMeasure = (tick % ticksPerMeasure) == 0;
    sf::Color color = isMeasure ? config_.beatLineColor : config_.gridLineColor;
    float thickness = isMeasure ? 2.f : 1.f;

    drawLine(target, sf::Vector2f(x, gridArea.position.y), sf::Vector2f(x, gridArea.position.y + gridArea.size.y), color, thickness);
  }

  float keyHeight = gridArea.size.y / pianoKeys_.size();
  for (size_t i = 0; i < pianoKeys_.size(); ++i) {
    int pitch = pianoKeys_[i].pitch;
    if (pitch % 12 == 0) {
      float y = gridArea.position.y + static_cast<float>(i) * keyHeight;
      drawLine(target, sf::Vector2f(gridArea.position.x, y), sf::Vector2f(gridArea.position.x + gridArea.size.x, y), config_.gridLineColor, 1.f);
    }
  }
}

void PianoRoll::drawPianoKeys(sf::RenderTarget& target, const sf::Font& font) {
  float keyHeight = viewArea_.size.y / pianoKeys_.size();

  // Teclas brancas
  for (const auto& key : pianoKeys_) {
    if (!key.isBlack) {
      sf::RectangleShape keyShape(sf::Vector2f(60.f, keyHeight));
      keyShape.setPosition(sf::Vector2f(viewArea_.position.x - 60.f,
                           viewArea_.position.y + (config_.visiblePitchMax - key.pitch) * keyHeight));
      keyShape.setFillColor(kPanel);
      keyShape.setOutlineThickness(1.f);
      keyShape.setOutlineColor(kInk);
      target.draw(keyShape);

      if (key.pitch % 12 == 0) {
        std::string name = pitchToName(key.pitch);
        drawText(target, font, name, viewArea_.position.x - 55.f,
                 viewArea_.position.y + (config_.visiblePitchMax - key.pitch) * keyHeight + 2.f,
                 kFontSizeTiny, kInkSoft);
      }
    }
  }

  // Teclas pretas
  for (const auto& key : pianoKeys_) {
    if (key.isBlack) {
      sf::RectangleShape keyShape(sf::Vector2f(40.f, keyHeight * 0.6f));
      keyShape.setPosition(sf::Vector2f(viewArea_.position.x - 40.f,
                           viewArea_.position.y + (config_.visiblePitchMax - key.pitch) * keyHeight + keyHeight * 0.2f));
      keyShape.setFillColor(kInk);
      keyShape.setOutlineThickness(1.f);
      keyShape.setOutlineColor(kInk);
      target.draw(keyShape);
    }
  }
}

void PianoRoll::drawNotes(sf::RenderTarget& target) {
  if (!song_ || activeTrack_ < 0 || activeTrack_ >= static_cast<int>(song_->tracks.size())) return;

  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  float keyHeight = gridArea.size.y / pianoKeys_.size();
  const auto& track = song_->tracks[activeTrack_];

  for (const auto& note : track.notes) {
    int pitchIndex = config_.visiblePitchMax - note.pitch;
    if (pitchIndex < 0 || pitchIndex >= static_cast<int>(pianoKeys_.size())) continue;

    float x = gridArea.position.x + (note.tick - scrollX_ * config_.ticksPerPixel) / static_cast<float>(config_.ticksPerPixel);
    float y = gridArea.position.y + pitchIndex * keyHeight + 1.f;
    float w = note.duration / static_cast<float>(config_.ticksPerPixel);
    float h = keyHeight - 2.f;

    if (x + w < gridArea.position.x || x > gridArea.position.x + gridArea.size.x) continue;

    sf::Color fillColor(
      (track.color >> 16) & 0xFF,
      (track.color >> 8) & 0xFF,
      track.color & 0xFF,
      220
    );
    sf::Color outlineColor = kInk;

    if (hoverValid_ && hoverTick_ >= note.tick && hoverTick_ < note.tick + note.duration &&
        hoverPitch_ == note.pitch) {
      fillColor = config_.noteHoverColor;
    }

    sf::RectangleShape noteRect(sf::Vector2f(std::max(2.f, w), h));
    noteRect.setPosition(sf::Vector2f(x, y));
    noteRect.setFillColor(fillColor);
    noteRect.setOutlineThickness(1.f);
    noteRect.setOutlineColor(outlineColor);
    target.draw(noteRect);
  }
}

void PianoRoll::drawPlayhead(sf::RenderTarget& target, int playheadTick) {
  if (playheadTick < 0) return;

  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  float x = gridArea.position.x + (playheadTick - scrollX_ * config_.ticksPerPixel) / static_cast<float>(config_.ticksPerPixel);

  if (x < gridArea.position.x || x > gridArea.position.x + gridArea.size.x) return;

  drawLine(target, sf::Vector2f(x, gridArea.position.y), sf::Vector2f(x, gridArea.position.y + gridArea.size.y), config_.playheadColor, 3.f);

  // Triângulo no topo
  sf::ConvexShape triangle(3);
  triangle.setPoint(0, sf::Vector2f(x - 6.f, gridArea.position.y));
  triangle.setPoint(1, sf::Vector2f(x + 6.f, gridArea.position.y));
  triangle.setPoint(2, sf::Vector2f(x, gridArea.position.y + 10.f));
  triangle.setFillColor(config_.playheadColor);
  target.draw(triangle);
}

void PianoRoll::drawSelection(sf::RenderTarget& target) {
  if (!isSelecting_ && selectionRect_.size.x <= 0 && selectionRect_.size.y <= 0) return;

  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  sf::RectangleShape sel(selectionRect_.size);
  sel.setPosition(selectionRect_.position);
  sel.setFillColor(config_.selectionColor);
  sel.setOutlineThickness(1.f);
  sel.setOutlineColor(kLoomia);
  target.draw(sel);
}

int PianoRoll::getTickAtX(float x) const {
  if (!song_) return 0;
  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  float relX = x - gridArea.position.x;
  int tick = static_cast<int>(scrollX_ * config_.ticksPerPixel + relX * config_.ticksPerPixel);
  return snapTick(std::max(0, tick));
}

int PianoRoll::getPitchAtY(float y) const {
  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  if (y < gridArea.position.y || y > gridArea.position.y + gridArea.size.y) return -1;

  float relY = y - gridArea.position.y;
  float keyHeight = gridArea.size.y / pianoKeys_.size();
  int index = static_cast<int>(relY / keyHeight);
  index = std::clamp(index, 0, static_cast<int>(pianoKeys_.size()) - 1);
  return pianoKeys_[index].pitch;
}

int PianoRoll::snapTick(int tick) const {
  if (!song_) return tick;
  int snap = song_->ticksPerBeat / 4;
  return ((tick + snap / 2) / snap) * snap;
}

bool PianoRoll::handleMousePress(const sf::Vector2f& pos) {
  mouseDown_ = true;
  mouseDownPos_ = pos;
  mouseDownTick_ = getTickAtX(pos.x);
  mouseDownPitch_ = getPitchAtY(pos.y);

  if (currentTool_ == Tool::Select) {
    startSelection(pos);
  } else if (currentTool_ == Tool::Pencil) {
    tryAddNote(mouseDownTick_, mouseDownPitch_);
  } else if (currentTool_ == Tool::Eraser) {
    tryRemoveNote(mouseDownTick_, mouseDownPitch_);
  }
  return true;
}

bool PianoRoll::handleMouseRelease(const sf::Vector2f& pos) {
  mouseDown_ = false;

  if (currentTool_ == Tool::Select && isSelecting_) {
    endSelection();
  }
  return true;
}

bool PianoRoll::handleMouseMove(const sf::Vector2f& pos) {
  if (!mouseDown_) return false;

  if (currentTool_ == Tool::Select && isSelecting_) {
    updateSelection(pos);
  } else if (currentTool_ == Tool::Pencil) {
    int tick = getTickAtX(pos.x);
    int pitch = getPitchAtY(pos.y);
    if (tick != mouseDownTick_ || pitch != mouseDownPitch_) {
      tryAddNote(tick, pitch);
      mouseDownTick_ = tick;
      mouseDownPitch_ = pitch;
    }
  } else if (currentTool_ == Tool::Eraser) {
    int tick = getTickAtX(pos.x);
    int pitch = getPitchAtY(pos.y);
    if (tick != mouseDownTick_ || pitch != mouseDownPitch_) {
      tryRemoveNote(tick, pitch);
      mouseDownTick_ = tick;
      mouseDownPitch_ = pitch;
    }
  }
  return true;
}

void PianoRoll::tryAddNote(int tick, int pitch) {
  if (!song_ || activeTrack_ < 0 || pitch < 0) return;
  if (activeTrack_ >= static_cast<int>(song_->tracks.size())) return;

  auto& track = song_->tracks[activeTrack_];
  int existing = track.findNote(tick, pitch);
  if (existing >= 0) return;

  Note note;
  note.pitch = pitch;
  note.tick = tick;
  note.duration = song_->ticksPerBeat;
  note.velocity = 100;
  note.instrument = activeTrack_;
  note.color = track.color;

  track.addNote(note);

  if (noteCallback_) noteCallback_(activeTrack_, note, true);
}

void PianoRoll::tryRemoveNote(int tick, int pitch) {
  if (!song_ || activeTrack_ < 0 || pitch < 0) return;
  if (activeTrack_ >= static_cast<int>(song_->tracks.size())) return;

  auto& track = song_->tracks[activeTrack_];
  int idx = track.findNote(tick, pitch);
  if (idx >= 0) {
    Note removed = track.notes[idx];
    track.removeNote(idx);
    if (noteCallback_) noteCallback_(activeTrack_, removed, false);
  }
}

void PianoRoll::startSelection(const sf::Vector2f& pos) {
  isSelecting_ = true;
  selectionRect_ = sf::FloatRect(pos, sf::Vector2f(0, 0));
}

void PianoRoll::updateSelection(const sf::Vector2f& pos) {
  sf::Vector2f minPt(std::min(mouseDownPos_.x, pos.x), std::min(mouseDownPos_.y, pos.y));
  sf::Vector2f maxPt(std::max(mouseDownPos_.x, pos.x), std::max(mouseDownPos_.y, pos.y));
  selectionRect_ = sf::FloatRect(minPt, maxPt - minPt);
}

void PianoRoll::endSelection() {
  isSelecting_ = false;

  if (!song_ || activeTrack_ < 0 || selectionRect_.size.x < 5 || selectionRect_.size.y < 5) {
    selectionRect_ = {};
    if (selectionCallback_) selectionCallback_({});
    return;
  }

  sf::FloatRect gridArea = viewArea_;
  gridArea.position.x += 60.f;
  gridArea.size.x -= 60.f;

  int tickMin = getTickAtX(selectionRect_.position.x);
  int tickMax = getTickAtX(selectionRect_.position.x + selectionRect_.size.x);
  int pitchMin = getPitchAtY(selectionRect_.position.y + selectionRect_.size.y);
  int pitchMax = getPitchAtY(selectionRect_.position.y);

  std::vector<Note*> selected;
  auto& track = song_->tracks[activeTrack_];
  for (auto& note : track.notes) {
    if (note.tick >= tickMin && note.tick <= tickMax &&
        note.pitch >= pitchMin && note.pitch <= pitchMax) {
      selected.push_back(&note);
    }
  }

  if (selectionCallback_) selectionCallback_(selected);
  selectionRect_ = {};
}

} // namespace loomia::composer