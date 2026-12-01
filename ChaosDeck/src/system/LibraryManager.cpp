#include "LibraryManager.h"
#include "SystemMonitor.h"
#include "SystemPaths.h"
#include <fstream>
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

namespace fs = std::filesystem;

std::vector<GameEntry> LibraryManager::parseIniFile(const fs::path& iniPath, GameSource source) const {
    std::vector<GameEntry> games;
    if (!fs::exists(iniPath)) return games;

    std::ifstream file(iniPath);
    if (!file.is_open()) return games;

    fs::path rootDir = iniPath.parent_path();
    GameEntry current;
    current.source = source;
    current.rootDir = rootDir.string();
    if (source == GameSource::INTERNAL) {
        current.id = rootDir.filename().string(); // Ex: "celeste", "discord_lite"
    }

    bool inSection = false;
    std::string line;

    auto flushCurrent = [&]() {
        if (inSection && !current.exec.empty()) {
            if (current.id.empty()) current.id = current.title;
            games.push_back(current);
        }
        current = GameEntry{};
        current.source = source;
        current.rootDir = rootDir.string();
        if (source == GameSource::INTERNAL) {
            current.id = rootDir.filename().string();
        }
    };

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        if (line[0] == '[') {
            flushCurrent();
            inSection = true;
            continue;
        }

        if (!inSection) inSection = true;

        if (line.rfind("id=", 0) == 0) current.id = line.substr(3);
        else if (line.rfind("name=", 0) == 0) current.title = line.substr(5);
        else if (line.rfind("type=", 0) == 0) current.type = line.substr(5);
        else if (line.rfind("core=", 0) == 0) current.core = line.substr(5);
        else if (line.rfind("exec=", 0) == 0) current.exec = line.substr(5);
        else if (line.rfind("icon=", 0) == 0) {
            std::string iconName = line.substr(5);
            if (!iconName.empty()) {
                current.iconPath = (rootDir / iconName).string();
            }
        }
    }
    flushCurrent();

    return games;
}

std::vector<GameEntry> LibraryManager::scanInternalGames() const {
    std::vector<GameEntry> internalGames;
    fs::path gamesDir = SystemPaths::getInstalledGamesDir();
    if (!fs::exists(gamesDir)) return internalGames;

    for (const auto& entry : fs::directory_iterator(gamesDir)) {
        if (!entry.is_directory()) continue;
        fs::path manifest = entry.path() / "manifest.ini";
        if (fs::exists(manifest)) {
            auto parsed = parseIniFile(manifest, GameSource::INTERNAL);
            internalGames.insert(internalGames.end(), parsed.begin(), parsed.end());
        }
    }

    // Trie les jeux internes par ordre alphabétique
    std::sort(internalGames.begin(), internalGames.end(), [](const GameEntry& a, const GameEntry& b) {
        return a.title < b.title;
        });

    return internalGames;
}

LibraryManager::LibraryManager(const std::string& mountPath)
    : m_cartridgeMountPath(mountPath) {
    update();
}

bool LibraryManager::update() {
    // 1. D'abord les jeux de la cartouche (apparaissent en premier dans le carrousel)
    fs::path cartridgeIni = fs::path(m_cartridgeMountPath) / "cartridge.ini";
    std::vector<GameEntry> combined = parseIniFile(cartridgeIni, GameSource::CARTRIDGE);
    m_cartridgeInserted = !combined.empty();

    // 2. Ensuite les jeux & applications installés en interne
    std::vector<GameEntry> internal = scanInternalGames();
    combined.insert(combined.end(), internal.begin(), internal.end());

    // 3. Vérifie s'il y a eu un changement
    bool changed = (combined.size() != m_games.size());
    if (!changed) {
        for (size_t i = 0; i < combined.size(); ++i) {
            if (combined[i].id != m_games[i].id ||
                combined[i].title != m_games[i].title ||
                combined[i].exec != m_games[i].exec ||
                combined[i].iconPath != m_games[i].iconPath ||
                combined[i].source != m_games[i].source) {
                changed = true;
                break;
            }
        }
    }

    if (changed) {
        m_games = combined;
        return true;
    }

    return false;
}

std::string LibraryManager::prepareRetroArchConfig(const UserProfile& profile) const {
    fs::path baseSaveDir = SystemPaths::getSavesDir() / profile.id;
    fs::path srmDir = baseSaveDir / "srm";
    fs::path stateDir = baseSaveDir / "states";

    fs::create_directories(srmDir);
    fs::create_directories(stateDir);

    std::string cfgPath = "/tmp/console_os_ra.cfg";
    std::ofstream cfg(cfgPath);
    if (cfg.is_open()) {
        cfg << "savefile_directory = \"" << srmDir.string() << "\"\n";
        cfg << "savestate_directory = \"" << stateDir.string() << "\"\n";
        cfg << "sort_savefiles_enable = \"false\"\n";
        cfg << "sort_savestates_enable = \"false\"\n";
        cfg << "netplay_nickname = \"" << profile.name << "\"\n";

        // Affichage Wayland (dans cage)
        cfg << "video_driver = \"gl\"\n";
        cfg << "video_fullscreen = \"true\"\n";
        cfg << "video_vsync = \"true\"\n";

        // Désactive complètement le menu RetroArch sur le bouton PS / Home
        cfg << "input_menu_toggle_gamepad_combo = \"0\"\n";
        cfg << "input_menu_toggle = \"nul\"\n";
        cfg << "input_menu_toggle_btn = \"nul\"\n";
        cfg << "input_exit_emulator = \"nul\"\n";
        cfg << "input_exit_emulator_btn = \"nul\"\n";

        // Active les commandes rapides (Save State / Load State / Quit)
        cfg << "network_cmd_enable = \"true\"\n";
        cfg << "network_cmd_port = \"55355\"\n";
        cfg.close();
    }
    return cfgPath;
}

pid_t LibraryManager::launchAsync(int index, const UserProfile& profile) const {
    if (index < 0 || index >= static_cast<int>(m_games.size())) return -1;

    const GameEntry& game = m_games[index];

    // Préparation des données AVANT le fork() (évite les allocations complexes après fork)
    std::string raConfig;
    std::string corePath;
    std::string romPath;
    fs::path nativeSaveRoot;
    std::vector<std::string> nativeArgs;

    if (game.core.empty()) {
        nativeSaveRoot = SystemPaths::getSavesDir() / profile.id / "native";
        fs::create_directories(nativeSaveRoot);

        // Découpe game.exec en exécutable + arguments (ex: "./celeste --windowed")
        std::istringstream iss(game.exec);
        std::string token;
        while (iss >> token) {
            nativeArgs.push_back(token);
        }
        if (nativeArgs.empty()) return -1;
    }
    else {
        const char* homeEnv = std::getenv("HOME");
        std::string home = homeEnv ? homeEnv : "";
        std::string coresDir = home + "/.config/retroarch/cores";
        raConfig = prepareRetroArchConfig(profile);

        std::string coreFile = game.core;
        if (coreFile.find("_libretro.so") == std::string::npos) {
            coreFile += "_libretro.so";
        }
        corePath = coresDir + "/" + coreFile;
        romPath = (fs::path(game.rootDir) / game.exec).string();
    }

    pid_t pid = fork();
    if (pid == 0) {
        setsid();

        // Ferme tous les descripteurs ouverts par le parent
        long maxFd = sysconf(_SC_OPEN_MAX);
        if (maxFd < 0) maxFd = 1024;
        for (int fd = 3; fd < maxFd; ++fd) {
            close(fd);
        }

        if (chdir(game.rootDir.c_str()) != 0) {
            _exit(127);
        }

        if (!game.core.empty()) {
            execlp("retroarch", "retroarch",
                "--appendconfig", raConfig.c_str(),
                "-L", corePath.c_str(),
                romPath.c_str(), nullptr);
        }
        else {
            // Définit les variables d'environnement pour les sauvegardes natives
            setenv("XDG_DATA_HOME", nativeSaveRoot.c_str(), 1);
            setenv("XDG_CONFIG_HOME", nativeSaveRoot.c_str(), 1);

            std::vector<char*> argv;
            for (auto& arg : nativeArgs) {
                argv.push_back(arg.data());
            }
            argv.push_back(nullptr);

            execvp(argv[0], argv.data());
        }

        // Toujours quitter immédiatement si exec échoue
        _exit(127);
    }

    return pid;
}

void LibraryManager::sendRetroArchCommand(const std::string& command) {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) return;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(55355);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    std::string msg = command + "\n";
    sendto(sock, msg.c_str(), msg.size(), 0, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    close(sock);
}