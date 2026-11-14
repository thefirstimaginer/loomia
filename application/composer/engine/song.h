// Estruturas de dados da música: notas, trilhas, canção
#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include <algorithm>

namespace loomia::composer {

// Uma única nota musical na grade
struct Note {
  int pitch = 60;           // MIDI note (0-127), 60 = C4 (Dó central)
  int tick = 0;             // Posição em ticks (0 = início da música)
  int duration = 480;       // Duração em ticks (480 = semínima em 480 PPQN)
  uint8_t velocity = 100;   // Velocidade/volume (0-127)
  int instrument = 0;       // Índice do preset/instrumento
  uint32_t color = 0xFF16202C; // Cor da nota na UI (ARGB)

  bool operator==(const Note& other) const {
    return pitch == other.pitch && tick == other.tick &&
           duration == other.duration && instrument == other.instrument;
  }

  bool operator<(const Note& other) const {
    if (tick != other.tick) return tick < other.tick;
    return pitch > other.pitch;
  }
};

// Uma trilha (instrumento) na música
struct Track {
  std::string name = "Trilha";
  int instrument = 0;
  uint32_t color = 0xFF16202C;
  bool muted = false;
  bool solo = false;
  std::vector<Note> notes;

  void addNote(const Note& note) {
    notes.push_back(note);
    std::sort(notes.begin(), notes.end());
  }

  void removeNote(size_t index) {
    if (index < notes.size()) notes.erase(notes.begin() + index);
  }

  void clear() { notes.clear(); }

  int findNote(int tick, int pitch) const {
    for (size_t i = 0; i < notes.size(); ++i) {
      if (notes[i].tick == tick && notes[i].pitch == pitch) return static_cast<int>(i);
    }
    return -1;
  }

  std::vector<const Note*> getNotesAt(int tick) const {
    std::vector<const Note*> result;
    for (const auto& note : notes) {
      if (note.tick <= tick && tick < note.tick + note.duration) {
        result.push_back(&note);
      }
    }
    return result;
  }
};

// Canção completa
struct Song {
  std::string title = "Nova Composição";
  std::string author = "";
  int bpm = 120;
  int ticksPerBeat = 480;
  int timeSignatureNum = 4;
  int timeSignatureDen = 4;
  std::vector<Track> tracks;
  int selectedTrack = 0;
  int loopStartTick = 0;
  int loopEndTick = 0;
  bool loopEnabled = false;

  Song() {
    tracks.emplace_back();
    tracks[0].name = "Trilha 1";
  }

  int getTotalTicks() const {
    int maxTick = 0;
    for (const auto& track : tracks) {
      for (const auto& note : track.notes) {
        maxTick = std::max(maxTick, note.tick + note.duration);
      }
    }
    int ticksPerMeasure = ticksPerBeat * timeSignatureNum;
    if (maxTick % ticksPerMeasure != 0) {
      maxTick = ((maxTick / ticksPerMeasure) + 1) * ticksPerMeasure;
    }
    return std::max(maxTick, ticksPerMeasure * 4);
  }

  double tickToSeconds(int tick) const {
    return (static_cast<double>(tick) / ticksPerBeat) * (60.0 / bpm);
  }

  int secondsToTick(double seconds) const {
    return static_cast<int>(seconds * bpm / 60.0 * ticksPerBeat);
  }

  int addTrack(const std::string& name = "Trilha") {
    Track t;
    t.name = name;
    t.instrument = static_cast<int>(tracks.size());
    tracks.push_back(t);
    return static_cast<int>(tracks.size()) - 1;
  }

  void removeTrack(int index) {
    if (index >= 0 && index < static_cast<int>(tracks.size()) && tracks.size() > 1) {
      tracks.erase(tracks.begin() + index);
      if (selectedTrack >= static_cast<int>(tracks.size())) {
        selectedTrack = static_cast<int>(tracks.size()) - 1;
      }
    }
  }

  Track& getSelectedTrack() {
    if (selectedTrack >= 0 && selectedTrack < static_cast<int>(tracks.size())) {
      return tracks[selectedTrack];
    }
    return tracks[0];
  }

  const Track& getSelectedTrack() const {
    if (selectedTrack >= 0 && selectedTrack < static_cast<int>(tracks.size())) {
      return tracks[selectedTrack];
    }
    return tracks[0];
  }
};

// Constantes musicais
inline constexpr int kDefaultPPQN = 480;
inline constexpr int kMinPitch = 0;
inline constexpr int kMaxPitch = 127;
inline constexpr int kMiddleC = 60;

inline const char* kNoteNames[12] = {
  "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

inline std::string pitchToName(int pitch) {
  if (pitch < 0 || pitch > 127) return "---";
  int octave = (pitch / 12) - 1;
  int note = pitch % 12;
  return std::string(kNoteNames[note]) + std::to_string(octave);
}

} // namespace loomia::composer