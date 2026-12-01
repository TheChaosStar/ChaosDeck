#include "SoundManager.h"
#include "../ui/UIRenderer.h"
#include <algorithm>

void SoundManager::loadWav(SoundEffect sfx, const std::string& relPath)
{
    std::string fullPath = UIRenderer::getAssetPath(relPath);
    SoundData data;
    if (SDL_LoadWAV(fullPath.c_str(), &data.spec, &data.buffer, &data.length)) {
        m_sounds[sfx] = data;
        SDL_Log("[SoundManager] WAV charge (%s) : len=%u, freq=%d, channels=%d, format=%d",
            fullPath.c_str(), data.length, data.spec.freq, data.spec.channels, data.spec.format);
    }
    else {
        SDL_Log("[SoundManager] Impossible de charger %s : %s", fullPath.c_str(), SDL_GetError());
    }
}

bool SoundManager::init()
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("[SoundManager] Echec SDL_InitSubSystem(AUDIO): %s", SDL_GetError());
        return false;
    }

    SDL_AudioSpec desired{};
    desired.format = SDL_AUDIO_S16;
    desired.channels = 2;
    desired.freq = 44100;

    m_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &desired);
    if (m_device == 0) {
        SDL_Log("[SoundManager] Echec SDL_OpenAudioDevice: %s", SDL_GetError());
        return false;
    }

    SDL_GetAudioDeviceFormat(m_device, &m_deviceSpec, nullptr);
    SDL_ResumeAudioDevice(m_device);

    SDL_Log("[SoundManager] Peripherique ouvert : freq=%d, channels=%d, format=%d",
        m_deviceSpec.freq, m_deviceSpec.channels, m_deviceSpec.format);

    loadWav(SoundEffect::STARTUP, "../assets/sfx/startup.wav");
    loadWav(SoundEffect::SHUTDOWN, "../assets/sfx/shutdown.wav");
    loadWav(SoundEffect::MOVE, "../assets/sfx/move.wav");
    loadWav(SoundEffect::SELECT, "../assets/sfx/select.wav");
    loadWav(SoundEffect::BACK, "../assets/sfx/back.wav");
    loadWav(SoundEffect::CARTRIDGE_IN, "../assets/sfx/cartridge_in.wav");
    loadWav(SoundEffect::CARTRIDGE_OUT, "../assets/sfx/cartridge_out.wav");
    loadWav(SoundEffect::ERROR_SFX, "../assets/sfx/error.wav");

    return true;
}

void SoundManager::shutdown()
{
    for (auto& item : m_activeStreams) {
        if (item.stream) SDL_DestroyAudioStream(item.stream);
    }
    m_activeStreams.clear();

    for (auto& [sfx, data] : m_sounds) {
        if (data.buffer) {
            SDL_free(data.buffer);
            data.buffer = nullptr;
        }
    }
    m_sounds.clear();

    if (m_device != 0) {
        SDL_CloseAudioDevice(m_device);
        m_device = 0;
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void SoundManager::cleanupFinishedStreams()
{
    Uint64 now = SDL_GetTicks();
    m_activeStreams.erase(
        std::remove_if(m_activeStreams.begin(), m_activeStreams.end(), [now](const ActiveStream& item) {
            if (now >= item.expireTime) {
                if (item.stream) SDL_DestroyAudioStream(item.stream);
                return true;
            }
            return false;
            }),
        m_activeStreams.end()
    );
}

void SoundManager::play(SoundEffect sfx, float volume)
{
    if (!m_enabled || m_device == 0) return;

    Uint64 now = SDL_GetTicks();
    auto lastIt = m_lastPlayTime.find(sfx);
    if (lastIt != m_lastPlayTime.end() && (now - lastIt->second) < 120) {
        return;
    }
    m_lastPlayTime[sfx] = now;

    auto it = m_sounds.find(sfx);
    if (it == m_sounds.end() || !it->second.buffer) return;

    SDL_AudioStream* stream = SDL_CreateAudioStream(&it->second.spec, &m_deviceSpec);
    if (!stream) return;

    SDL_SetAudioStreamGain(stream, std::clamp(volume, 0.0f, 1.0f));
    SDL_PutAudioStreamData(stream, it->second.buffer, static_cast<int>(it->second.length));
    SDL_FlushAudioStream(stream);

    if (SDL_BindAudioStream(m_device, stream)) {
        // Calcule la durée exacte du son en ms (+ 100ms de marge) pour le nettoyer proprement
        int bytesPerSec = it->second.spec.freq * it->second.spec.channels * SDL_AUDIO_BYTESIZE(it->second.spec.format);
        Uint64 durationMs = (bytesPerSec > 0) ? ((static_cast<Uint64>(it->second.length) * 1000) / bytesPerSec) : 1000;
        m_activeStreams.push_back({ stream, now + durationMs + 100 });
    }
    else {
        SDL_DestroyAudioStream(stream);
    }
}

bool SoundManager::isPlaying() const
{
    Uint64 now = SDL_GetTicks();
    for (const auto& item : m_activeStreams) {
        if (now < item.expireTime) return true;
    }
    return false;
}
