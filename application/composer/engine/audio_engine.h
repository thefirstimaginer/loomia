// Motor de áudio do Loomia Composer
// Combina miniaudio (saída) + TinySoundFont/tsf (síntese SoundFont)
#pragma once

#include <string>
#include <vector>
#include <mutex>
#include <atomic>

#include <miniaudio.h>
#include <tsf.h>

namespace loomia::composer {

struct SoundFontPreset {
  int bank;
  int preset;
  std::string name;
};

class AudioEngine {
public:
  AudioEngine();
  ~AudioEngine();

  bool init(std::string& error);
  bool loadSoundFont(const std::string& path, std::string& error);

  const std::vector<SoundFontPreset>& getPresets() const { return presets_; }
  void selectPreset(size_t index);
  void selectPresetLocked(size_t index); // versão para uso interno (mutex já travado)

  void noteOn(int midiNote, float velocity = 1.0f);
  void noteOff(int midiNote);
  void allNotesOff();
  void setMasterVolume(float volume);

  bool isReady() const { return ready_; }
  int getCurrentPresetIndex() const { return currentPreset_; }

private:
  static void audioCallback(ma_device* device, void* output, const void* input, ma_uint32 frameCount);
  void renderAudio(float* output, ma_uint32 frameCount);

  ma_device_config deviceConfig_;
  ma_device device_;
  tsf* soundFont_ = nullptr;
  std::vector<SoundFontPreset> presets_;
  int currentPreset_ = -1;
  float masterVolume_ = 0.8f;
  bool ready_ = false;
  std::mutex renderMutex_;
};

} // namespace loomia::composer