#pragma once
#include <filesystem>
#include <cstdlib>

namespace SystemPaths {
	namespace fs = std::filesystem;

	inline fs::path getDataRoot() {
		const char* home = std::getenv("HOME");
		return home ? (fs::path(home) / ".local/share/console-os") : fs::path(".local/share/console-os");
	}

	inline fs::path getInstalledGamesDir()	{ return getDataRoot() / "games"; }
	inline fs::path getThemesDir()			{ return getDataRoot() / "themes"; }
	inline fs::path getSavesDir()			{ return getDataRoot() / "saves"; }

	inline void ensureDirectories() {
		fs::create_directories(getInstalledGamesDir());
		fs::create_directories(getThemesDir());
		fs::create_directories(getSavesDir());
	}
}