// Piano Roll / Grade de notas - componente visual principal
#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <vector>

#include "song.h"
#include "theme.h"

namespace loomia::composer {

class PianoRoll {
public:
  struct Config {
    int visiblePitchMin;
    int visiblePitchMax;
    int ticksPerPixel;
    int pixelsPerPitch;
    sf::Color backgroundColor;
    sf::Color gridLineColor;
    sf::Color beatLineColor;
    sf::Color noteColor;
    sf::Color noteOutlineColor;
    sf::Color noteHoverColor;
    sf::Color selectionColor;
    sf::Color playheadColor;

    Config() : visiblePitchMin(36), visiblePitchMax(96), ticksPerPixel(2), pixelsPerPitch(18),
               backgroundColor(kPaper), gridLineColor(kGridLine), beatLineColor(kGridBeat),
               noteColor(kNoteFill), noteOutlineColor(kNoteOutline), noteHoverColor(kNoteHover),
               selectionColor(kSelection), playheadColor(kPlayhead) {}
  };

  PianoRoll(const Config& config = Config());

  void setSong(Song* song) { song_ = song; }
  void setActiveTrack(int trackIndex) { activeTrack_ = trackIndex; }

  using NoteCallback = std::function<void(int trackIndex, const Note&, bool added)>;
  void setNoteCallback(NoteCallback cb) { noteCallback_ = std::move(cb); }

  using SelectionCallback = std::function<void(const std::vector<Note*>&)>;
  void setSelectionCallback(SelectionCallback cb) { selectionCallback_ = std::move(cb); }

  bool handleEvent(const std::optional<sf::Event>& event, const sf::Vector2f& mousePos);
  void update(float dt, const sf::Vector2f& mousePos);
  void draw(sf::RenderTarget& target, const sf::Font& font, int playheadTick = -1);
  void setViewArea(const sf::FloatRect& area) { viewArea_ = area; rebuildPianoKeys(); }

  void setScrollX(float scrollX) { scrollX_ = std::max(0.f, scrollX); }
  float getScrollX() const { return scrollX_; }
  void setTicksPerPixel(int tpp) { config_.ticksPerPixel = std::clamp(tpp, 1, 20); }
  int getTicksPerPixel() const { return config_.ticksPerPixel; }
  void setPitchOffset(int offset) { pitchOffset_ = std::clamp(offset, 0, kMaxPitch - config_.visiblePitchMin); }
  int getPitchOffset() const { return pitchOffset_; }

  int getTickAtX(float x) const;
  int getPitchAtY(float y) const;
  int snapTick(int tick) const;

private:
  void rebuildPianoKeys();
  void drawBackground(sf::RenderTarget& target);
  void drawGrid(sf::RenderTarget& target);
  void drawPianoKeys(sf::RenderTarget& target, const sf::Font& font);
  void drawNotes(sf::RenderTarget& target);
  void drawPlayhead(sf::RenderTarget& target, int playheadTick);
  void drawSelection(sf::RenderTarget& target);

  bool handleMousePress(const sf::Vector2f& pos);
  bool handleMouseRelease(const sf::Vector2f& pos);
  bool handleMouseMove(const sf::Vector2f& pos);
  void tryAddNote(int tick, int pitch);
  void tryRemoveNote(int tick, int pitch);
  void startSelection(const sf::Vector2f& pos);
  void updateSelection(const sf::Vector2f& pos);
  void endSelection();

  Config config_;
  Song* song_ = nullptr;
  int activeTrack_ = 0;
  sf::FloatRect viewArea_;
  float scrollX_ = 0.f;
  int pitchOffset_ = 0;

  enum class Tool { Pencil, Eraser, Select };
  Tool currentTool_ = Tool::Pencil;
  bool mouseDown_ = false;
  sf::Vector2f mouseDownPos_;
  int mouseDownTick_ = 0;
  int mouseDownPitch_ = 0;
  bool isSelecting_ = false;
  sf::FloatRect selectionRect_;

  int hoverTick_ = -1;
  int hoverPitch_ = -1;
  bool hoverValid_ = false;

  NoteCallback noteCallback_;
  SelectionCallback selectionCallback_;

  struct PianoKey { int pitch; sf::FloatRect rect; bool isBlack; };
  std::vector<PianoKey> pianoKeys_;
};

} // namespace loomia::composer