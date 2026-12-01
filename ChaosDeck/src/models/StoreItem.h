#pragma once
#include <string>

enum class StoreCategory {
	ALL,
	GAMES,
	APPS,
	THEMES
};

struct StoreItem {
	std::string id;
	std::string title;
	std::string author;
	std::string description;
	std::string version;
	std::string sizeStr;
	StoreCategory category;
	std::string badgeText;
	std::string downloadUrl;
	std::string iconUrl;
	bool isInstalled = false;
};