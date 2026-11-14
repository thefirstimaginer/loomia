// Motor de áudio do Loomia Composer - implementação
#include "audio_engine.h"
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace loomia::composer {

AudioEngine::AudioEngine() = default;

AudioEngine::~AudioEngine() {
  if (device_.pContext) {
    ma_device_uninit(&device_);
  }
  if (soundFont_) {
    tsf_close(soundFont_);
  }
}

bool AudioEngine::init(std::string& error) {
  // Inicializa o dispositivo mas NÃO inicia ainda (só depois de carregar SoundFont)
  deviceConfig_ = ma_device_config_init(ma_device_type_playback);
  deviceConfig_.playback.format = ma_format_f32;
  deviceConfig_.playback.channels = 2;
  deviceConfig_.sampleRate = 44100;
  deviceConfig_.dataCallback = audioCallback;
  deviceConfig_.pUserData = this;

  if (ma_device_init(nullptr, &deviceConfig_, &device_) != MA_SUCCESS) {
    error = "Falha ao inicializar dispositivo de áudio (miniaudio)";
    return false;
  }

  // NÃO chama ma_device_start() aqui - só depois de carregar SoundFont
  ready_ = true;
  return true;
}

bool AudioEngine::loadSoundFont(const std::string& path, std::string& error) {
  // Para o dispositivo se estiver rodando (evita deadlock com callback de áudio)
  if (device_.pContext) {
    ma_device_stop(&device_);
  }

  std::lock_guard<std::mutex> lock(renderMutex_);

  if (soundFont_) {
    tsf_close(soundFont_);
    soundFont_ = nullptr;
  }
  presets_.clear();
  currentPreset_ = -1;

  soundFont_ = tsf_load_filename(path.c_str());
  if (!soundFont_) {
    error = "Falha ao carregar SoundFont: " + path;
    return false;
  }

  tsf_set_output(soundFont_, TSF_STEREO_INTERLEAVED, 44100, 0.0f);

  int presetCount = tsf_get_presetcount(soundFont_);
  for (int i = 0; i < presetCount; ++i) {
    const char* name = tsf_get_presetname(soundFont_, i);
    presets_.push_back({0, i, name ? name : "Unknown"});
  }

  if (!presets_.empty()) {
    selectPresetLocked(0);
  }
  // Lock liberado aqui (fim do lock_guard)

  // Inicia o dispositivo de áudio AGORA (fora do lock)
  if (ma_device_start(&device_) != MA_SUCCESS) {
    error = "Falha ao iniciar dispositivo de áudio após carregar SoundFont";
    return false;
  }

  std::printf("[composer] SoundFont carregado: %s (%zu presets)\n", path.c_str(), presets_.size());
  return true;
}

void AudioEngine::selectPreset(size_t index) {
  std::lock_guard<std::mutex> lock(renderMutex_);
  selectPresetLocked(index);
}

void AudioEngine::selectPresetLocked(size_t index) {
  if (index >= presets_.size() || !soundFont_) return;

  const auto& preset = presets_[index];
  tsf_channel_set_bank_preset(soundFont_, 0, preset.bank, preset.preset);
  currentPreset_ = static_cast<int>(index);
  std::printf("[composer] Preset selecionado: %s (bank %d, preset %d)\n",
              preset.name.c_str(), preset.bank, preset.preset);
}

void AudioEngine::noteOn(int midiNote, float velocity) {
  std::lock_guard<std::mutex> lock(renderMutex_);
  if (!soundFont_ || currentPreset_ < 0) return;
  midiNote = std::clamp(midiNote, 0, 127);
  velocity = std::clamp(velocity, 0.0f, 1.0f);
  tsf_channel_note_on(soundFont_, 0, midiNote, velocity);
}

void AudioEngine::noteOff(int midiNote) {
  std::lock_guard<std::mutex> lock(renderMutex_);
  if (!soundFont_ || currentPreset_ < 0) return;
  midiNote = std::clamp(midiNote, 0, 127);
  tsf_channel_note_off(soundFont_, 0, midiNote);
}

void AudioEngine::allNotesOff() {
  std::lock_guard<std::mutex> lock(renderMutex_);
  if (!soundFont_) return;
  tsf_channel_note_off_all(soundFont_, 0);
}

void AudioEngine::setMasterVolume(float volume) {
  masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
  if (soundFont_) {
    tsf_channel_set_volume(soundFont_, 0, masterVolume_);
  }
}

void AudioEngine::audioCallback(ma_device* device, void* output, const void* /*input*/, ma_uint32 frameCount) {
  auto* engine = static_cast<AudioEngine*>(device->pUserData);
  if (engine) {
    engine->renderAudio(static_cast<float*>(output), frameCount);
  } else {
    std::memset(output, 0, frameCount * 2 * sizeof(float));
  }
}

void AudioEngine::renderAudio(float* output, ma_uint32 frameCount) {
  // Usa try_lock para evitar deadlock com loadSoundFont()
  // Se não conseguir o lock em 1ms, sai som silêncio
  std::unique_lock<std::mutex> lock(renderMutex_, std::try_to_lock);
  if (!lock.owns_lock()) {
    // Não conseguiu o lock - outro thread está carregando SoundFont
    std::memset(output, 0, frameCount * 2 * sizeof(float));
    return;
  }

  if (!soundFont_) {
    std::memset(output, 0, frameCount * 2 * sizeof(float));
    return;
  }

  tsf_render_float(soundFont_, output, static_cast<int>(frameCount), 0);

  if (masterVolume_ < 1.0f) {
    for (ma_uint32 i = 0; i < frameCount * 2; ++i) {
      output[i] *= masterVolume_;
    }
  }
}

} // namespace loomia::composer