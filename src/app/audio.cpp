// Implementación de AudioOut sobre SDL_AudioStream en float mono.
#include "audio.h"

#include <algorithm>
#include <vector>

namespace nes {
namespace {

// Mete ms de silencio en la cola para que el stream no se quede vacío.
static void silence(SDL_AudioStream* s, int ms) {
    if (!s || ms <= 0) return;
    const int samples = AudioOut::kRate * ms / 1000;
    std::vector<float> zeros(static_cast<std::size_t>(samples), 0.0f);
    SDL_PutAudioStreamData(s, zeros.data(), static_cast<int>(zeros.size() * sizeof(float)));
}

} // namespace

AudioOut::~AudioOut() {
    if (stream_) SDL_DestroyAudioStream(stream_);
}

std::vector<std::string> AudioOut::devices() {
    std::vector<std::string> names;
    int count = 0;
    SDL_AudioDeviceID* ids = SDL_GetAudioPlaybackDevices(&count);
    for (int i = 0; i < count; ++i)
        if (const char* name = SDL_GetAudioDeviceName(ids[i])) names.emplace_back(name);
    SDL_free(ids);
    return names;
}

bool AudioOut::open(int latencyMs, const std::string& device) {
    latencyMs_ = latencyMs;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    if (stream_) SDL_DestroyAudioStream(stream_);
    stream_ = nullptr;
    paused_ = false;
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "256");
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, kRate};
    SDL_AudioDeviceID id = SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK;
    int count = 0;
    SDL_AudioDeviceID* ids = SDL_GetAudioPlaybackDevices(&count);
    for (int i = 0; i < count; ++i) {
        const char* name = SDL_GetAudioDeviceName(ids[i]);
        if (name && device == name) id = ids[i];
    }
    SDL_free(ids);
    stream_ = SDL_OpenAudioDeviceStream(id, &spec, nullptr, nullptr);
    if (!stream_) return false;
    silence(stream_, latencyMs_);
    return SDL_ResumeAudioStreamDevice(stream_);
}

double AudioOut::queuedMs() const {
    if (!stream_) return 0.0;
    return static_cast<double>(SDL_GetAudioStreamQueued(stream_)) * 1000.0 / (4.0 * kRate);
}

void AudioOut::push(std::vector<float>& mono, float volume) {
    if (!stream_ || paused_) {
        mono.clear();
        return;
    }
    if (queuedMs() > 4.0 * latencyMs_) {
        mono.clear();
        return;
    }
    if (queuedMs() < 1.0) silence(stream_, latencyMs_ / 2);

    for (float& s : mono) s *= volume;
    SDL_PutAudioStreamData(stream_, mono.data(), static_cast<int>(mono.size() * sizeof(float)));
    mono.clear();
}

double AudioOut::targetRate() const {
    if (!stream_) return kRate;
    const double e = std::clamp((latencyMs_ - queuedMs()) / latencyMs_, -1.0, 1.0);
    return kRate * (1.0 + 0.005 * e);
}

void AudioOut::setPaused(bool paused) {
    if (!stream_ || paused_ == paused) return;
    paused_ = paused;
    if (paused_) {
        SDL_PauseAudioStreamDevice(stream_);
        SDL_ClearAudioStream(stream_);
    } else {
        silence(stream_, latencyMs_);
        SDL_ResumeAudioStreamDevice(stream_);
    }
}

} // namespace nes
