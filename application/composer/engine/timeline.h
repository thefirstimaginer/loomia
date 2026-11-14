// Timeline / Transporte - controle de reprodução, BPM, playhead
#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>

#include "song.h"
#include "theme.h"

namespace loomia::composer {

class AudioEngine; // forward declaration

class Timeline {
public:
  struct Config {
    float height;
    sf::Color backgroundColor;
    sf::Color rulerColor;
    sf::Color playheadColor;
    sf::Color loopColor;
    sf::Color beatColor;

    Config() : height(60.f), backgroundColor(kPanel), rulerColor(kInk),
               playheadColor(kPlayhead), loopColor(kLoomia), beatColor(kGridBeat) {}
  };

  enum class State { Stopped, Playing, Recording };

  Timeline(const Config& config = Config());

  void setSong(Song* song) { song_ = song; }
  void setAudioEngine(AudioEngine* audio) { audioEngine_ = audio; }

  using StateCallback = std::function<void(State)>;
  using PositionCallback = std::function<void(int tick)>;
  void setStateCallback(StateCallback cb) { stateCallback_ = std::move(cb); }
  void setPositionCallback(PositionCallback cb) { positionCallback_ = std::move(cb); }

  void play();
  void stop();
  void togglePlay();
  void setLoopEnabled(bool enabled) { loopEnabled_ = enabled; }
  void setLoopRange(int startTick, int endTick);
  void setPosition(int tick);

  void update(float dt);
  void draw(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);
  bool handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos, const sf::FloatRect& area);

  State getState() const { return state_; }
  int getCurrentTick() const { return currentTick_; }
  double getCurrentTime() const { return currentTime_; }
  bool isLoopEnabled() const { return loopEnabled_; }
  int getLoopStart() const { return loopStartTick_; }
  int getLoopEnd() const { return loopEndTick_; }

private:
  void drawRuler(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);
  void drawPlayhead(sf::RenderTarget& target, const sf::FloatRect& area);
  void drawLoopMarkers(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);
  void drawTransportButtons(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);
  void drawBPMControl(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);
  void drawTimeDisplay(sf::RenderTarget& target, const sf::Font& font, const sf::FloatRect& area);

  void updatePlayhead();
  void triggerNotesAtTick(int tick);
  void releaseNotesAtTick(int prevTick, int currTick);
  std::string formatTime(double seconds) const;

  Config config_;
  Song* song_ = nullptr;
  AudioEngine* audioEngine_ = nullptr;

  State state_ = State::Stopped;
  int currentTick_ = 0;
  double currentTime_ = 0.0;
  double accumulator_ = 0.0;

  bool loopEnabled_ = false;
  int loopStartTick_ = 0;
  int loopEndTick_ = 0;

  struct ButtonHit { std::string id; sf::FloatRect rect; };
  std::vector<ButtonHit> buttonHits_;

  StateCallback stateCallback_;
  PositionCallback positionCallback_;

  struct ActiveNote { int pitch; int track; int tickEnd; };
  std::vector<ActiveNote> activeNotes_;
};

} // namespace loomia::composer