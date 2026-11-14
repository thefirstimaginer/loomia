// Serialização de canções - implementação
#include "file_io.h"
#include <json.hpp>
#include <algorithm>
#include <fstream>

using json = nlohmann::json;

namespace loomia::composer {

bool saveSong(const Song& song, const std::string& path, std::string& error) {
  try {
    json j;
    j["version"] = 1;
    j["title"] = song.title;
    j["author"] = song.author;
    j["bpm"] = song.bpm;
    j["ticksPerBeat"] = song.ticksPerBeat;
    j["timeSignatureNum"] = song.timeSignatureNum;
    j["timeSignatureDen"] = song.timeSignatureDen;
    j["loopEnabled"] = song.loopEnabled;
    j["loopStartTick"] = song.loopStartTick;
    j["loopEndTick"] = song.loopEndTick;
    j["selectedTrack"] = song.selectedTrack;

    json tracksJson = json::array();
    for (const auto& track : song.tracks) {
      json t;
      t["name"] = track.name;
      t["instrument"] = track.instrument;
      t["color"] = track.color;
      t["muted"] = track.muted;
      t["solo"] = track.solo;

      json notesJson = json::array();
      for (const auto& note : track.notes) {
        json n;
        n["pitch"] = note.pitch;
        n["tick"] = note.tick;
        n["duration"] = note.duration;
        n["velocity"] = note.velocity;
        n["instrument"] = note.instrument;
        n["color"] = note.color;
        notesJson.push_back(n);
      }
      t["notes"] = notesJson;
      tracksJson.push_back(t);
    }
    j["tracks"] = tracksJson;

    std::ofstream file(path);
    if (!file) {
      error = "Não foi possível abrir arquivo para escrita: " + path;
      return false;
    }
    file << j.dump(2);
    return true;
  } catch (const std::exception& e) {
    error = std::string("Erro ao salvar: ") + e.what();
    return false;
  }
}

bool loadSong(Song& song, const std::string& path, std::string& error) {
  try {
    std::ifstream file(path);
    if (!file) {
      error = "Não foi possível abrir arquivo: " + path;
      return false;
    }

    json j = json::parse(file);

    int version = j.value("version", 1);
    if (version > 1) {
      error = "Versão de arquivo não suportada: " + std::to_string(version);
      return false;
    }

    song.title = j.value("title", "Nova Composição");
    song.author = j.value("author", "");
    song.bpm = j.value("bpm", 120);
    song.ticksPerBeat = j.value("ticksPerBeat", 480);
    song.timeSignatureNum = j.value("timeSignatureNum", 4);
    song.timeSignatureDen = j.value("timeSignatureDen", 4);
    song.loopEnabled = j.value("loopEnabled", false);
    song.loopStartTick = j.value("loopStartTick", 0);
    song.loopEndTick = j.value("loopEndTick", 0);
    song.selectedTrack = j.value("selectedTrack", 0);

    song.tracks.clear();
    if (j.contains("tracks")) {
      for (const auto& t : j["tracks"]) {
        Track track;
        track.name = t.value("name", "Trilha");
        track.instrument = t.value("instrument", 0);
        track.color = t.value("color", 0xFF16202C);
        track.muted = t.value("muted", false);
        track.solo = t.value("solo", false);

        if (t.contains("notes")) {
          for (const auto& n : t["notes"]) {
            Note note;
            note.pitch = n.value("pitch", 60);
            note.tick = n.value("tick", 0);
            note.duration = n.value("duration", 480);
            note.velocity = static_cast<uint8_t>(n.value("velocity", 100));
            note.instrument = n.value("instrument", 0);
            note.color = n.value("color", 0xFF16202C);
            track.notes.push_back(note);
          }
        }
        std::sort(track.notes.begin(), track.notes.end());
        song.tracks.push_back(std::move(track));
      }
    }

    if (song.tracks.empty()) {
      song.tracks.emplace_back();
      song.tracks[0].name = "Trilha 1";
    }

    if (song.selectedTrack >= static_cast<int>(song.tracks.size())) {
      song.selectedTrack = 0;
    }

    return true;
  } catch (const std::exception& e) {
    error = std::string("Erro ao carregar: ") + e.what();
    return false;
  }
}

void MidiWriter::writeVarLen(uint32_t v) {
  std::vector<uint8_t> bytes;
  bytes.push_back(v & 0x7F);
  v >>= 7;
  while (v > 0) {
    bytes.push_back(0x80 | (v & 0x7F));
    v >>= 7;
  }
  for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) {
    data.push_back(*it);
  }
}

void MidiWriter::writeString(const std::string& s) {
  for (char c : s) data.push_back(static_cast<uint8_t>(c));
}

void MidiWriter::writeChunk(const char* id, const std::vector<uint8_t>& chunkData) {
  data.push_back(id[0]); data.push_back(id[1]); data.push_back(id[2]); data.push_back(id[3]);
  writeUint32(static_cast<uint32_t>(chunkData.size()));
  data.insert(data.end(), chunkData.begin(), chunkData.end());
}

void MidiWriter::writeVarLenToVector(uint32_t v, std::vector<uint8_t>& out) {
  std::vector<uint8_t> bytes;
  bytes.push_back(v & 0x7F);
  v >>= 7;
  while (v > 0) {
    bytes.push_back(0x80 | (v & 0x7F));
    v >>= 7;
  }
  for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) {
    out.push_back(*it);
  }
}

bool exportMidi(const Song& song, const std::string& path, std::string& error) {
  try {
    MidiWriter midi;

    std::vector<uint8_t> headerData;
    headerData.push_back(0x00); headerData.push_back(0x01);
    headerData.push_back(0x00); headerData.push_back(static_cast<uint8_t>(song.tracks.size() + 1));
    headerData.push_back(0x01); headerData.push_back(static_cast<uint8_t>(song.ticksPerBeat >> 8));
    headerData.push_back(static_cast<uint8_t>(song.ticksPerBeat & 0xFF));
    midi.writeChunk("MThd", headerData);

    std::vector<uint8_t> tempoTrack;
    tempoTrack.push_back(0x00);
    tempoTrack.push_back(0xFF); tempoTrack.push_back(0x03);
    tempoTrack.push_back(static_cast<uint8_t>(song.title.size()));
    for (char c : song.title) tempoTrack.push_back(static_cast<uint8_t>(c));

    tempoTrack.push_back(0x00);
    tempoTrack.push_back(0xFF); tempoTrack.push_back(0x51); tempoTrack.push_back(0x03);
    uint32_t usPerQuarter = static_cast<uint32_t>(60000000.0 / song.bpm);
    tempoTrack.push_back((usPerQuarter >> 16) & 0xFF);
    tempoTrack.push_back((usPerQuarter >> 8) & 0xFF);
    tempoTrack.push_back(usPerQuarter & 0xFF);

    tempoTrack.push_back(0x00);
    tempoTrack.push_back(0xFF); tempoTrack.push_back(0x58); tempoTrack.push_back(0x04);
    tempoTrack.push_back(static_cast<uint8_t>(song.timeSignatureNum));
    tempoTrack.push_back(static_cast<uint8_t>(song.timeSignatureDen == 4 ? 2 : 3));
    tempoTrack.push_back(24);
    tempoTrack.push_back(8);

    tempoTrack.push_back(0x00);
    tempoTrack.push_back(0xFF); tempoTrack.push_back(0x2F); tempoTrack.push_back(0x00);
    midi.writeChunk("MTrk", tempoTrack);

    for (size_t ti = 0; ti < song.tracks.size(); ++ti) {
      const auto& track = song.tracks[ti];
      std::vector<uint8_t> trk;

      trk.push_back(0x00);
      trk.push_back(0xFF); trk.push_back(0x03);
      trk.push_back(static_cast<uint8_t>(track.name.size()));
      for (char c : track.name) trk.push_back(static_cast<uint8_t>(c));

      trk.push_back(0x00);
      trk.push_back(0xC0 | static_cast<uint8_t>(ti % 16));
      trk.push_back(static_cast<uint8_t>(std::min(127, track.instrument)));

      struct MidiEvent {
        int tick;
        uint8_t status;
        uint8_t data1;
        uint8_t data2;
      };
      std::vector<MidiEvent> events;

      for (const auto& note : track.notes) {
        events.push_back({note.tick, static_cast<uint8_t>(0x90 | (ti % 16)), static_cast<uint8_t>(note.pitch), static_cast<uint8_t>(note.velocity)});
        events.push_back({note.tick + note.duration, static_cast<uint8_t>(0x80 | (ti % 16)), static_cast<uint8_t>(note.pitch), 0x40});
      }
      std::sort(events.begin(), events.end(), [](const MidiEvent& a, const MidiEvent& b) {
        return a.tick < b.tick;
      });

      int lastTick = 0;
      for (const auto& ev : events) {
        int delta = ev.tick - lastTick;
        lastTick = ev.tick;
        MidiWriter::writeVarLenToVector(static_cast<uint32_t>(delta), trk);
        trk.push_back(ev.status);
        trk.push_back(ev.data1);
        trk.push_back(ev.data2);
      }

      MidiWriter::writeVarLenToVector(0, trk);
      trk.push_back(0xFF); trk.push_back(0x2F); trk.push_back(0x00);

      midi.writeChunk("MTrk", trk);
    }

    std::ofstream file(path, std::ios::binary);
    if (!file) {
      error = "Não foi possível criar arquivo MIDI: " + path;
      return false;
    }
    file.write(reinterpret_cast<const char*>(midi.data.data()), midi.data.size());
    return true;
  } catch (const std::exception& e) {
    error = std::string("Erro ao exportar MIDI: ") + e.what();
    return false;
  }
}

} // namespace loomia::composer