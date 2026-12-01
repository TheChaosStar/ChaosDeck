#pragma once
#include <string>

enum class GameSource { CARTRIDGE, INTERNAL };

struct GameEntry {
    std::string id = "";
    std::string title = "Jeu sans titre";
    std::string type = "native";
    std::string core = "";
    GameSource source = GameSource::CARTRIDGE;
    std::string rootDir = "";
    std::string exec = "";
    std::string iconPath = "";
};