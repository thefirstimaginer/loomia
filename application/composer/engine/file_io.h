// Serialização de canções (formato .mbox JSON + export MIDI)
#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cstdint>

#include "song.h"

namespace loomia::composer {

// Salva canção em formato .mbox (JSON)
bool saveSong(const Song& song, const std::string& path, std::string& error);

// Carrega canção de formato .mbox
bool loadSong(Song& song, const std::string& path, std::string& error);

// Exporta para MIDI (Standard MIDI File Type 1)
bool exportMidi(const Song& song, const std::string& path, std::string& error);

// Estrutura interna para escrita MIDI
struct MidiWriter {
  std::vector<uint8_t> data;

  void writeUint16(uint16_t v) { data.push_back(v >> 8); data.push_back(v & 0xFF); }
  void writeUint32(uint32_t v) { data.push_back(v >> 24); data.push_back(v >> 16); data.push_back(v >> 8); data.push_back(v & 0xFF); }
  void writeVarLen(uint32_t v);
  void writeString(const std::string& s);
  void writeChunk(const char* id, const std::vector<uint8_t>& chunkData);
  
  static void writeVarLenToVector(uint32_t v, std::vector<uint8_t>& out);
};

} // namespace loomia::composer