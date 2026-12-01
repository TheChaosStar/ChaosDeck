#include "ProfileManager.h"
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <cstdio>

namespace fs = std::filesystem;

std::string ProfileManager::getConfigPath()
{
	const char* home = std::getenv("HOME");
	fs::path dir = home ? (fs::path(home) / ".config/console-os") : fs::path(".config/console-os");
	fs::create_directories(dir);
	return (dir / "profile.ini").string();
}

void ProfileManager::load(UserProfile& profile)
{
	std::string path = getConfigPath();
	if (!fs::exists(path)) {
		const char* user = std::getenv("USER");
		if (user && std::string(user).size() > 0) {
			profile.name = user;
		}
		save(profile);
		return;
	}

	std::ifstream file(path);
	std::string line;
	while (std::getline(file, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.rfind("id=", 0) == 0) profile.id = line.substr(3);
		else if (line.rfind("name=", 0) == 0) profile.name = line.substr(5);
		else if (line.rfind("theme=", 0) == 0) profile.theme = AppTheme::getById(line.substr(6));
	}
}

void ProfileManager::save(const UserProfile & profile)
{
	std::ofstream file(getConfigPath());
	if (!file.is_open()) return;

	file << "id=" << profile.id << "\n";
	file << "name=" << profile.name << "\n";
	file << "theme=" << profile.theme.id << "\n";
}
