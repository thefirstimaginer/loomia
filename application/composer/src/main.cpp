// Loomia Composer - Aplicação principal
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
#include <optional>

#include "theme.h"
#include "song.h"
#include "audio_engine.h"
#include "piano_roll.h"
#include "timeline.h"
#include "instrument_panel.h"
#include "bottom_panel.h"
#include "file_io.h"

namespace lc = loomia::composer;

class ComposerApp {
public:
  ComposerApp();
  ~ComposerApp();

  bool init(std::string& error);
  void run();

private:
  void processEvents();
  void update(float dt);
  void render();
  void layoutUI();

  // Callbacks
  void onNoteChanged(int trackIndex, const lc::Note& note, bool added);
  void onSelectionChanged(const std::vector<lc::Note*>& selected);
  void onPresetChanged(int presetIndex);
  void onTrackAction(int trackIndex, const std::string& action);
  void onTimelineStateChanged(lc::Timeline::State state);
  void onTimelinePositionChanged(int tick);

  // File operations
  void newSong();
  void openSong();
  void saveSong();
  void saveSongAs();
  void exportMidi();

  // SoundFont loading
  bool loadSoundFontDialog();

  sf::RenderWindow window_;
  sf::Font font_;
  bool running_ = true;

  // Core components
  lc::Song song_;
  std::unique_ptr<lc::AudioEngine> audioEngine_;
  std::unique_ptr<lc::PianoRoll> pianoRoll_;
  std::unique_ptr<lc::Timeline> timeline_;
  std::unique_ptr<lc::InstrumentPanel> instrumentPanel_;
  std::unique_ptr<lc::BottomPanel> bottomPanel_;

  // UI Layout areas
  sf::FloatRect topBarArea_;
  sf::FloatRect leftPanelArea_;
  sf::FloatRect pianoRollArea_;
  sf::FloatRect timelineArea_;
  sf::FloatRect bottomPanelArea_;

  // State
  std::string currentFilePath_;
  bool hasUnsavedChanges_ = false;
  std::string statusMessage_;
  float statusTimer_ = 0.f;
  const lc::Note* selectedNote_ = nullptr;
  std::vector<lc::Note*> selectedNotes_;

  // SoundFont
  std::string soundFontPath_;
};

ComposerApp::ComposerApp() {
  sf::ContextSettings settings;
  settings.antiAliasingLevel = 4;
  settings.majorVersion = 3;
  settings.minorVersion = 3;
  settings.attributeFlags = sf::ContextSettings::Core;

  window_.create(sf::VideoMode({1280, 800}), "Loomia Composer",
                 sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize,
                 sf::State::Windowed, settings);
  // Força o contexto OpenGL a ficar corrente imediatamente após a criação
  if (!window_.setActive(true)) {
    std::cerr << "AVISO: setActive falhou após create" << std::endl;
  }
  window_.setVerticalSyncEnabled(true);
  window_.setFramerateLimit(60);
  window_.setVisible(true);
  window_.requestFocus();
}

ComposerApp::~ComposerApp() = default;

bool ComposerApp::init(std::string& error) {
  const char* fontPaths[] = {
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    "/System/Library/Fonts/Supplemental/Arial.ttf",
    "C:/Windows/Fonts/segoeui.ttf",
    "C:/Windows/Fonts/arial.ttf",
  };
  bool fontLoaded = false;
  for (const char* path : fontPaths) {
    if (font_.openFromFile(path)) { fontLoaded = true; break; }
  }
  if (!fontLoaded) {
    error = "Fonte não encontrada. Instale fonts-dejavu-core.";
    return false;
  }

  audioEngine_ = std::make_unique<lc::AudioEngine>();
  if (!audioEngine_->init(error)) {
    return false;
  }

  pianoRoll_ = std::make_unique<lc::PianoRoll>();
  pianoRoll_->setSong(&song_);
  pianoRoll_->setNoteCallback([this](int ti, const lc::Note& n, bool added) {
    onNoteChanged(ti, n, added);
  });
  pianoRoll_->setSelectionCallback([this](const std::vector<lc::Note*>& sel) {
    onSelectionChanged(sel);
  });

  timeline_ = std::make_unique<lc::Timeline>();
  timeline_->setSong(&song_);
  timeline_->setAudioEngine(audioEngine_.get());
  timeline_->setStateCallback([this](lc::Timeline::State s) { onTimelineStateChanged(s); });
  timeline_->setPositionCallback([this](int tick) { onTimelinePositionChanged(tick); });

  instrumentPanel_ = std::make_unique<lc::InstrumentPanel>();
  instrumentPanel_->setSong(&song_);
  instrumentPanel_->setPresets(audioEngine_->getPresets());
  instrumentPanel_->setCurrentPreset(audioEngine_->getCurrentPresetIndex());
  instrumentPanel_->setPresetCallback([this](int idx) { onPresetChanged(idx); });
  instrumentPanel_->setTrackCallback([this](int idx, const std::string& act) { onTrackAction(idx, act); });

  bottomPanel_ = std::make_unique<lc::BottomPanel>();
  bottomPanel_->setSong(&song_);

  layoutUI();

  newSong();

  // Carrega SoundFont APÓS criar todos os componentes
  std::vector<std::string> sf2Candidates = {
    "/usr/share/sounds/sf2/TimGM6mb.sf2",
    "/usr/share/sounds/sf2/sf_GMbank.sf2",
    "/usr/share/sounds/sf2/FluidR3_GM.sf2",
    "/usr/share/soundfonts/FluidR3_GM.sf2",
    "/usr/local/share/soundfonts/FluidR3_GM.sf2",
    std::string(std::getenv("HOME")) + "/.local/share/soundfonts/FluidR3_GM.sf2"
  };

  for (const auto& sf2 : sf2Candidates) {
    if (std::filesystem::exists(sf2)) {
      std::string err;
      if (audioEngine_->loadSoundFont(sf2, err)) {
        soundFontPath_ = sf2;
        instrumentPanel_->setPresets(audioEngine_->getPresets());
        std::cout << "[composer] SoundFont carregado: " << std::filesystem::path(sf2).filename().string() << std::endl;
        break;
      }
    }
  }

  return true;
}

void ComposerApp::layoutUI() {
  sf::Vector2u size = window_.getSize();
  float w = static_cast<float>(size.x);
  float h = static_cast<float>(size.y);

  topBarArea_ = lc::rect(0, 0, w, lc::kTopBarHeight);
  leftPanelArea_ = lc::rect(0, lc::kTopBarHeight, lc::kLeftPanelWidth, h - lc::kTopBarHeight - lc::kBottomPanelHeight - lc::Timeline::Config().height);
  pianoRollArea_ = lc::rect(lc::kLeftPanelWidth, lc::kTopBarHeight, w - lc::kLeftPanelWidth, h - lc::kTopBarHeight - lc::kBottomPanelHeight - lc::Timeline::Config().height);
  timelineArea_ = lc::rect(0, h - lc::kBottomPanelHeight - lc::Timeline::Config().height, w, lc::Timeline::Config().height);
  bottomPanelArea_ = lc::rect(0, h - lc::kBottomPanelHeight, w, lc::kBottomPanelHeight);

  pianoRoll_->setViewArea(pianoRollArea_);
  pianoRoll_->setPitchOffset(12);
}

void ComposerApp::run() {
  sf::Clock clock;
  while (running_ && window_.isOpen()) {
    float dt = clock.restart().asSeconds();
    dt = std::min(dt, 0.1f);

    processEvents();
    if (!running_) break;
    update(dt);
    render();
  }
}

void ComposerApp::processEvents() {
  while (window_.isOpen()) {
    std::optional<sf::Event> event = window_.pollEvent();
    if (!event) break;

    if (event->is<sf::Event::Closed>()) {
      running_ = false;
      break;
    }

    if (event->is<sf::Event::Resized>()) {
      layoutUI();
    }

    if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
      if (key->code == sf::Keyboard::Key::Escape) {
        running_ = false;
      } else if (key->code == sf::Keyboard::Key::S &&
                 (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RControl))) {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) {
          saveSongAs();
        } else {
          saveSong();
        }
      } else if (key->code == sf::Keyboard::Key::O &&
                 (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RControl))) {
        openSong();
      } else if (key->code == sf::Keyboard::Key::N &&
                 (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RControl))) {
        newSong();
      } else if (key->code == sf::Keyboard::Key::F1) {
        loadSoundFontDialog();
      } else if (key->code == sf::Keyboard::Key::Space) {
        timeline_->togglePlay();
      }
    }

    // SFML 3: get mouse position in window coordinates, then map to view
    sf::Vector2i mousePosI = sf::Mouse::getPosition(window_);
    sf::Vector2f mousePos = window_.mapPixelToCoords(mousePosI);

    pianoRoll_->handleEvent(*event, mousePos);
    timeline_->handleEvent(*event, mousePos, timelineArea_);
    instrumentPanel_->handleEvent(*event, mousePos);
    bottomPanel_->handleEvent(*event, mousePos);
  }
}

void ComposerApp::update(float dt) {
  sf::Vector2i mousePosI = sf::Mouse::getPosition(window_);
  sf::Vector2f mousePos = window_.mapPixelToCoords(mousePosI);

  pianoRoll_->update(dt, mousePos);
  timeline_->update(dt);
  instrumentPanel_->setPresets(audioEngine_->getPresets());
  instrumentPanel_->setCurrentPreset(audioEngine_->getCurrentPresetIndex());
  bottomPanel_->setSelectedNote(selectedNote_);

  if (statusTimer_ > 0) {
    statusTimer_ -= dt;
    if (statusTimer_ <= 0) statusMessage_.clear();
  }
}

void ComposerApp::render() {
  // Garante que o contexto OpenGL está corrente antes de desenhar
  // (SFML 3 pode liberar o contexto após pollEvent/display)
  (void)window_.setActive(true);

  window_.clear(lc::kPaper);

  // Top Bar
  sf::RectangleShape topBar(topBarArea_.size);
  topBar.setPosition(topBarArea_.position);
  topBar.setFillColor(lc::kPanel);
  topBar.setOutlineThickness(lc::kBorderThickness);
  topBar.setOutlineColor(lc::kInk);
  window_.draw(topBar);

  lc::drawText(window_, font_, "LOOMIA COMPOSER", 20, 16, lc::kFontSizeTitle, lc::kLoomia);

  std::string shortcuts = "F1: Carregar SoundFont  |  Ctrl+N: Novo  |  Ctrl+O: Abrir  |  Ctrl+S: Salvar  |  Espaço: Play/Pause";
  lc::drawText(window_, font_, shortcuts, 300, 22, lc::kFontSizeSmall, lc::kInkSoft);

  if (!statusMessage_.empty()) {
    lc::drawText(window_, font_, statusMessage_, 20, 42, lc::kFontSizeSmall, lc::kLoomia);
  }

  if (!soundFontPath_.empty()) {
    std::string sfName = std::filesystem::path(soundFontPath_).filename().string();
    lc::drawText(window_, font_, "SF2: " + sfName, topBarArea_.size.x - 300, 22, lc::kFontSizeSmall, lc::kInkSoft);
  }

  // Left Panel
  instrumentPanel_->draw(window_, font_, leftPanelArea_);

  // Piano Roll
  pianoRoll_->draw(window_, font_, timeline_->getCurrentTick());

  // Timeline
  timeline_->draw(window_, font_, timelineArea_);

  // Bottom Panel
  bottomPanel_->draw(window_, font_, bottomPanelArea_);

  window_.display();
}

void ComposerApp::onNoteChanged(int trackIndex, const lc::Note& note, bool added) {
  hasUnsavedChanges_ = true;
  if (added) {
    statusMessage_ = "Nota adicionada: " + lc::pitchToName(note.pitch);
  } else {
    statusMessage_ = "Nota removida: " + lc::pitchToName(note.pitch);
  }
  statusTimer_ = 2.f;
}

void ComposerApp::onSelectionChanged(const std::vector<lc::Note*>& selected) {
  selectedNotes_ = selected;
  if (selected.size() == 1) {
    selectedNote_ = selected[0];
  } else {
    selectedNote_ = nullptr;
  }
}

void ComposerApp::onPresetChanged(int presetIndex) {
  audioEngine_->selectPreset(presetIndex);
  if (song_.selectedTrack >= 0 && song_.selectedTrack < static_cast<int>(song_.tracks.size())) {
    song_.tracks[song_.selectedTrack].instrument = presetIndex;
    hasUnsavedChanges_ = true;
  }
  statusMessage_ = "Preset: " + audioEngine_->getPresets()[presetIndex].name;
  statusTimer_ = 2.f;
}

void ComposerApp::onTrackAction(int trackIndex, const std::string& action) {
  if (action == "select" && trackIndex >= 0) {
    song_.selectedTrack = trackIndex;
    pianoRoll_->setActiveTrack(trackIndex);
    instrumentPanel_->setCurrentPreset(song_.tracks[trackIndex].instrument);
    audioEngine_->selectPreset(song_.tracks[trackIndex].instrument);
  } else if (action == "mute" && trackIndex >= 0) {
    song_.tracks[trackIndex].muted = !song_.tracks[trackIndex].muted;
    hasUnsavedChanges_ = true;
  } else if (action == "solo" && trackIndex >= 0) {
    song_.tracks[trackIndex].solo = !song_.tracks[trackIndex].solo;
    hasUnsavedChanges_ = true;
  } else if (action == "delete" && trackIndex >= 0 && song_.tracks.size() > 1) {
    song_.tracks.erase(song_.tracks.begin() + trackIndex);
    if (song_.selectedTrack >= static_cast<int>(song_.tracks.size())) {
      song_.selectedTrack = static_cast<int>(song_.tracks.size()) - 1;
    }
    pianoRoll_->setActiveTrack(song_.selectedTrack);
    hasUnsavedChanges_ = true;
  } else if (action == "add") {
    int idx = song_.addTrack("Trilha " + std::to_string(song_.tracks.size() + 1));
    song_.selectedTrack = idx;
    pianoRoll_->setActiveTrack(idx);
    hasUnsavedChanges_ = true;
  }
}

void ComposerApp::onTimelineStateChanged(lc::Timeline::State state) {
  if (state == lc::Timeline::State::Stopped) {
    pianoRoll_->setViewArea(pianoRollArea_);
  }
}

void ComposerApp::onTimelinePositionChanged(int tick) {
  // Auto-scroll piano roll para acompanhar playhead
  // TODO: implementar auto-scroll suave
}

void ComposerApp::newSong() {
  if (hasUnsavedChanges_) {
    // TODO: dialog de confirmação
  }
  song_ = lc::Song();
  currentFilePath_.clear();
  hasUnsavedChanges_ = false;
  pianoRoll_->setActiveTrack(0);
  statusMessage_ = "Nova canção criada";
  statusTimer_ = 2.f;
}

void ComposerApp::openSong() {
  statusMessage_ = "Abrir: implemente file dialog (drag-drop .mbox)";
  statusTimer_ = 3.f;
}

void ComposerApp::saveSong() {
  if (currentFilePath_.empty()) {
    saveSongAs();
    return;
  }
  std::string error;
  if (lc::saveSong(song_, currentFilePath_, error)) {
    hasUnsavedChanges_ = false;
    statusMessage_ = "Salvo: " + std::filesystem::path(currentFilePath_).filename().string();
  } else {
    statusMessage_ = "Erro ao salvar: " + error;
  }
  statusTimer_ = 3.f;
}

void ComposerApp::saveSongAs() {
  statusMessage_ = "Salvar como: implemente file dialog";
  statusTimer_ = 3.f;
}

void ComposerApp::exportMidi() {
  statusMessage_ = "Exportar MIDI: implemente file dialog";
  statusTimer_ = 3.f;
}

bool ComposerApp::loadSoundFontDialog() {
  std::vector<std::string> candidates = {
    "/usr/share/sounds/sf2/TimGM6mb.sf2",
    "/usr/share/sounds/sf2/sf_GMbank.sf2",
    "/usr/share/sounds/sf2/FluidR3_GM.sf2",
    "/usr/share/soundfonts/FluidR3_GM.sf2",
    "/usr/local/share/soundfonts/FluidR3_GM.sf2",
    std::string(std::getenv("HOME")) + "/.local/share/soundfonts/FluidR3_GM.sf2"
  };

  for (const auto& path : candidates) {
    if (std::filesystem::exists(path)) {
      std::string error;
      if (audioEngine_->loadSoundFont(path, error)) {
        soundFontPath_ = path;
        instrumentPanel_->setPresets(audioEngine_->getPresets());
        statusMessage_ = "SoundFont carregado: " + std::filesystem::path(path).filename().string();
        statusTimer_ = 3.f;
        return true;
      }
    }
  }

  statusMessage_ = "SoundFont não encontrado. Instale fluid-soundfont-gm ou use F1 com file dialog";
  statusTimer_ = 4.f;
  return false;
}

int main(int argc, char** argv) {
  std::cout << "=== Loomia Composer ===" << std::endl;
  std::cout << "Music Box style composer for Linux" << std::endl;

  ComposerApp app;
  std::string error;
  if (!app.init(error)) {
    std::cerr << "Erro na inicialização: " << error << std::endl;
    return 1;
  }

  app.run();

  return 0;
}