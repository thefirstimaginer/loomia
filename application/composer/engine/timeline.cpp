// Timeline / Transporte - implementação
#include "timeline.h"
#include "audio_engine.h"
#include <algorithm>
#include <cstdio>

namespace loomia::composer {

Timeline::Timeline(const Config& config) : config_(config) {}

void Timeline::play() {
  if (state_ == State::Playing) return;
  state_ = State::Playing;
  currentTick_ = std::clamp(currentTick_, 0, song_ ? song_->getTotalTicks() : 0);
  currentTime_ = song_ ? song_->tickToSeconds(currentTick_) : 0.0;
  accumulator_ = 0.0;
  activeNotes_.clear();
  if (stateCallback_) stateCallback_(state_);
}

void Timeline::stop() {
  if (state_ == State::Stopped) return;
  state_ = State::Stopped;
  currentTick_ = 0;
  currentTime_ = 0.0;
  accumulator_ = 0.0;
  if (audioEngine_) audioEngine_->allNotesOff();
  activeNotes_.clear();
  if (stateCallback_) stateCallback_(state_);
  if (positionCallback_) positionCallback_(currentTick_);
}

void Timeline::togglePlay() {
  if (state_ == State::Playing) stop();
  else play();
}

void Timeline::setLoopRange(int startTick, int endTick) {
  if (!song_) return;
  int total = song_->getTotalTicks();
  loopStartTick_ = std::clamp(startTick, 0, total);
  loopEndTick_ = std::clamp(endTick, loopStartTick_, total);
}

void Timeline::setPosition(int tick) {
  if (!song_) return;
  currentTick_ = std::clamp(tick, 0, song_->getTotalTicks());
  currentTime_ = song_->tickToSeconds(currentTick_);
  accumulator_ = 0.0;
  activeNotes_.clear();
  if (audioEngine_) audioEngine_->allNotesOff();
  if (positionCallback_) positionCallback_(currentTick_);
}

void Timeline::update(float dt) {
  if (state_ != State::Playing || !song_) return;

  double secondsPerTick = 60.0 / (song_->bpm * song_->ticksPerBeat);
  accumulator_ += dt;

  int prevTick = currentTick_;

  while (accumulator_ >= secondsPerTick) {
    accumulator_ -= secondsPerTick;
    currentTick_++;
    currentTime_ += secondsPerTick;

    if (loopEnabled_ && currentTick_ >= loopEndTick_) {
      currentTick_ = loopStartTick_;
      currentTime_ = song_->tickToSeconds(currentTick_);
      accumulator_ = 0.0;
      activeNotes_.clear();
      if (audioEngine_) audioEngine_->allNotesOff();
    }

    if (currentTick_ >= song_->getTotalTicks()) {
      if (loopEnabled_) {
        currentTick_ = loopStartTick_;
        currentTime_ = song_->tickToSeconds(currentTick_);
        accumulator_ = 0.0;
        activeNotes_.clear();
        if (audioEngine_) audioEngine_->allNotesOff();
      } else {
        stop();
        return;
      }
    }

    if (positionCallback_) positionCallback_(currentTick_);
  }

  triggerNotesAtTick(currentTick_);
  releaseNotesAtTick(prevTick, currentTick_);
}

void Timeline::triggerNotesAtTick(int tick) {
  if (!song_ || !audioEngine_) return;

  for (size_t t = 0; t < song_->tracks.size(); ++t) {
    const auto& track = song_->tracks[t];
    if (track.muted) continue;

    for (const auto& note : track.notes) {
      if (note.tick == tick) {
        audioEngine_->noteOn(note.pitch, note.velocity / 127.0f);
        activeNotes_.push_back({note.pitch, static_cast<int>(t), note.tick + note.duration});
      }
    }
  }
}

void Timeline::releaseNotesAtTick(int prevTick, int currTick) {
  if (!audioEngine_) return;

  for (auto it = activeNotes_.begin(); it != activeNotes_.end(); ) {
    if (it->tickEnd <= currTick) {
      audioEngine_->noteOff(it->pitch);
      it = activeNotes_.erase(it);
    } else {
      ++it;
    }
  }
}

void Timeline::draw(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  buttonHits_.clear();

  sf::RectangleShape bg(area.size);
  bg.setPosition(area.position);
  bg.setFillColor(config_.backgroundColor);
  bg.setOutlineThickness(kBorderThickness);
  bg.setOutlineColor(kInk);
  target.draw(bg);

  sf::FloatRect rulerArea = area;
  rulerArea.size.y = 30.f;

  sf::FloatRect controlsArea = area;
  controlsArea.position.y += 30.f;
  controlsArea.size.y -= 30.f;

  drawRuler(target, font, rulerArea);
  drawTransportButtons(target, font, controlsArea);
  drawBPMControl(target, font, controlsArea);
  drawTimeDisplay(target, font, controlsArea);
  drawPlayhead(target, rulerArea);
  drawLoopMarkers(target, font, rulerArea);
}

void Timeline::drawRuler(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  if (!song_) return;

  int ticksPerBeat = song_->ticksPerBeat;
  int ticksPerMeasure = ticksPerBeat * song_->timeSignatureNum;
  int totalTicks = song_->getTotalTicks();

  drawLine(target,
    sf::Vector2f(area.position.x, area.position.y + area.size.y),
    sf::Vector2f(area.position.x + area.size.x, area.position.y + area.size.y),
    config_.rulerColor, 2.f);

  for (int measure = 0; measure * ticksPerMeasure <= totalTicks; ++measure) {
    int tick = measure * ticksPerMeasure;
    float x = area.position.x + (static_cast<float>(tick) / totalTicks) * area.size.x;

    drawLine(target, sf::Vector2f(x, area.position.y), sf::Vector2f(x, area.position.y + area.size.y), config_.beatColor, 2.f);

    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d", measure + 1);
    drawText(target, font, buf, x + 2.f, area.position.y + 2.f, kFontSizeSmall, config_.rulerColor);
  }

  if (area.size.x / (totalTicks / static_cast<float>(ticksPerBeat)) > 20.f) {
    for (int beat = 0; beat * ticksPerBeat <= totalTicks; ++beat) {
      if (beat % song_->timeSignatureNum == 0) continue;
      int tick = beat * ticksPerBeat;
      float x = area.position.x + (static_cast<float>(tick) / totalTicks) * area.size.x;
      drawLine(target, sf::Vector2f(x, area.position.y + area.size.y - 8.f), sf::Vector2f(x, area.position.y + area.size.y), kGridLine, 1.f);
    }
  }
}

void Timeline::drawPlayhead(sf::RenderTarget& target, const sf::FloatRect& area) {
  if (!song_) return;

  int totalTicks = song_->getTotalTicks();
  float x = area.position.x + (static_cast<float>(currentTick_) / totalTicks) * area.size.x;

  drawLine(target, sf::Vector2f(x, area.position.y), sf::Vector2f(x, area.position.y + area.size.y), config_.playheadColor, 3.f);

  sf::ConvexShape triangle(3);
  triangle.setPoint(0, sf::Vector2f(x - 8.f, area.position.y));
  triangle.setPoint(1, sf::Vector2f(x + 8.f, area.position.y));
  triangle.setPoint(2, sf::Vector2f(x, area.position.y + 14.f));
  triangle.setFillColor(config_.playheadColor);
  target.draw(triangle);
}

void Timeline::drawLoopMarkers(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  if (!song_ || !loopEnabled_) return;

  int totalTicks = song_->getTotalTicks();
  float x1 = area.position.x + (static_cast<float>(loopStartTick_) / totalTicks) * area.size.x;
  float x2 = area.position.x + (static_cast<float>(loopEndTick_) / totalTicks) * area.size.x;

  sf::ConvexShape left(3);
  left.setPoint(0, sf::Vector2f(x1, area.position.y));
  left.setPoint(1, sf::Vector2f(x1 + 12.f, area.position.y));
  left.setPoint(2, sf::Vector2f(x1 + 6.f, area.position.y + 14.f));
  left.setFillColor(config_.loopColor);
  target.draw(left);

  sf::ConvexShape right(3);
  right.setPoint(0, sf::Vector2f(x2, area.position.y));
  right.setPoint(1, sf::Vector2f(x2 - 12.f, area.position.y));
  right.setPoint(2, sf::Vector2f(x2 - 6.f, area.position.y + 14.f));
  right.setFillColor(config_.loopColor);
  target.draw(right);

  drawLine(target, sf::Vector2f(x1 + 6.f, area.position.y + 14.f), sf::Vector2f(x2 - 6.f, area.position.y + 14.f), config_.loopColor, 3.f);

  drawText(target, font, "LOOP", (x1 + x2) / 2.f - 15.f, area.position.y + 16.f, kFontSizeTiny, config_.loopColor);
}

void Timeline::drawTransportButtons(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  float btnSize = 32.f;
  float spacing = 8.f;
  float startX = area.position.x + 16.f;
  float y = area.position.y + (area.size.y - btnSize) / 2.f;

  sf::FloatRect playRect = rect(startX, y, btnSize, btnSize);
  drawButton(target, font, playRect, state_ == State::Playing ? "||" : "|>", true, false);
  buttonHits_.push_back({"play", playRect});

  sf::FloatRect stopRect = rect(startX + btnSize + spacing, y, btnSize, btnSize);
  drawButton(target, font, stopRect, "[]", false, false);
  buttonHits_.push_back({"stop", stopRect});

  sf::FloatRect loopRect = rect(startX + 2*(btnSize + spacing), y, btnSize, btnSize);
  drawButton(target, font, loopRect, "↻", false, false, true);
  if (loopEnabled_) {
    sf::RectangleShape indicator(sf::Vector2f(6.f, 6.f));
    indicator.setPosition(sf::Vector2f(loopRect.position.x + loopRect.size.x - 10.f, loopRect.position.y + 4.f));
    indicator.setFillColor(kOk);
    target.draw(indicator);
  }
  buttonHits_.push_back({"loop", loopRect});

  sf::FloatRect recRect = rect(startX + 3*(btnSize + spacing), y, btnSize, btnSize);
  drawButton(target, font, recRect, "●", false, false);
  buttonHits_.push_back({"record", recRect});
}

void Timeline::drawBPMControl(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  if (!song_) return;

  float x = area.position.x + area.size.x - 200.f;
  float y = area.position.y + (area.size.y - 32.f) / 2.f;

  drawText(target, font, "BPM", x, y, kFontSizeSmall, kInkSoft);

  char buf[16];
  std::snprintf(buf, sizeof(buf), "%d", song_->bpm);
  drawText(target, font, buf, x + 40.f, y, kFontSizeBody, kInk);

  sf::FloatRect minusRect = rect(x + 80.f, y, 28.f, 28.f);
  drawButton(target, font, minusRect, "-", false, false);
  buttonHits_.push_back({"bpm_minus", minusRect});

  sf::FloatRect plusRect = rect(x + 112.f, y, 28.f, 28.f);
  drawButton(target, font, plusRect, "+", false, false);
  buttonHits_.push_back({"bpm_plus", plusRect});
}

void Timeline::drawTimeDisplay(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area) {
  if (!song_) return;

  float x = area.position.x + area.size.x - 420.f;
  float y = area.position.y + (area.size.y - 28.f) / 2.f;

  std::string currentStr = formatTime(currentTime_);
  std::string totalStr = formatTime(song_->tickToSeconds(song_->getTotalTicks()));
  std::string display = currentStr + " / " + totalStr;

  drawText(target, font, display, x, y, kFontSizeBody, kInk);
}

bool Timeline::handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos, const sf::FloatRect& area) {
  if (!event) return false;
  if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
    if (mouse->button == sf::Mouse::Button::Left) {
      for (const auto& hit : buttonHits_) {
        if (hit.rect.contains(mousePos)) {
          if (hit.id == "play") togglePlay();
          else if (hit.id == "stop") stop();
          else if (hit.id == "loop") setLoopEnabled(!loopEnabled_);
          else if (hit.id == "bpm_minus" && song_) { song_->bpm = std::max(20, song_->bpm - 1); }
          else if (hit.id == "bpm_plus" && song_) { song_->bpm = std::min(300, song_->bpm + 1); }
          return true;
        }
      }

      sf::FloatRect rulerArea = area;
      rulerArea.size.y = 30.f;
      if (rulerArea.contains(mousePos) && song_) {
        int totalTicks = song_->getTotalTicks();
        float relX = (mousePos.x - rulerArea.position.x) / rulerArea.size.x;
        int tick = static_cast<int>(relX * totalTicks);
        setPosition(tick);
        return true;
      }

      if (loopEnabled_ && song_) {
        sf::FloatRect loopArea = area;
        loopArea.size.y = 30.f;
        if (loopArea.contains(mousePos)) {
          int totalTicks = song_->getTotalTicks();
          float relX = (mousePos.x - loopArea.position.x) / loopArea.size.x;
          int tick = static_cast<int>(relX * totalTicks);
          if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
            setLoopRange(loopStartTick_, tick);
          } else {
            setLoopRange(tick, loopEndTick_);
          }
          return true;
        }
      }
    }
  }

  if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
    if (key->code == sf::Keyboard::Key::Space) {
      togglePlay();
      return true;
    }
    if (key->code == sf::Keyboard::Key::Home) {
      setPosition(0);
      return true;
    }
    if (key->code == sf::Keyboard::Key::End && song_) {
      setPosition(song_->getTotalTicks());
      return true;
    }
  }

  return false;
}

std::string Timeline::formatTime(double seconds) const {
  int totalSeconds = static_cast<int>(seconds);
  int minutes = totalSeconds / 60;
  int secs = totalSeconds % 60;
  int ms = static_cast<int>((seconds - totalSeconds) * 100);
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%d:%02d.%02d", minutes, secs, ms);
  return buf;
}

} // namespace loomia::composer