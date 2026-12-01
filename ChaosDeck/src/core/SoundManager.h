#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>
#include <vector>

enum class SoundEffect {
	STARTUP,
	SHUTDOWN,
	MOVE,
	SELECT,
	BACK,
	CARTRIDGE_IN,
	CARTRIDGE_OUT,
	ERROR_SFX
};

struct SoundData {
	Uint8* buffer = nullptr;
	Uint32 length = 0;
	SDL_AudioSpec spec;
};

struct ActiveStream {
	SDL_AudioStream* stream = nullptr;
	Uint64 expireTime = 0;
};

class SoundManager {
private:
	SDL_AudioDeviceID m_device = 0;
	std::unordered_map<SoundEffect, SoundData> m_sounds;
	std::unordered_map<SoundEffect, Uint64> m_lastPlayTime;
	std::vector<ActiveStream> m_activeStreams;
	bool m_enabled = true;
	SDL_AudioSpec m_deviceSpec{};

	void loadWav(SoundEffect sfx, const std::string& relPath);

public:
	bool init();
	void shutdown();
	void cleanupFinishedStreams();

	void play(SoundEffect sfx, float volume = 0.8f);
	void setEnabled(bool enabled) { m_enabled = enabled; }
	bool isEnabled() const { return m_enabled; }
	bool isPlaying() const;
};