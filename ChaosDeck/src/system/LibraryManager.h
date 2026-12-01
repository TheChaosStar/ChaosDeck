#pragma once
#include "../models/GameEntry.h"
#include "../models/UserProfile.h"
#include <string>
#include <vector>
#include <filesystem>
#include <sys/types.h>

class LibraryManager {
private:
    std::string m_cartridgeMountPath;
    std::vector<GameEntry> m_games;
    bool m_cartridgeInserted = false;

    std::vector<GameEntry> parseIniFile(const std::filesystem::path& iniPath, GameSource source) const;
    std::vector<GameEntry> scanInternalGames() const;
    std::string prepareRetroArchConfig(const UserProfile& profile) const;

public:
    explicit LibraryManager(const std::string& mountPath = "/media/cartouche");

    bool update();

    const std::vector<GameEntry>& getGames() const { return m_games; }
    bool isCartridgePresent() const { return m_cartridgeInserted; }
    bool hasAnyGame() const { return !m_games.empty(); }

    // Lance le jeu en arrière-plan et retourne son PID (ou -1 en cas d'échec)
    pid_t launchAsync(int index, const UserProfile& profile) const;

    // Envoie une commande UDP à RetroArch ("SAVE_STATE", "LOAD_STATE", "QUIT")
    static void sendRetroArchCommand(const std::string& command);
};
