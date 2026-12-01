#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include "../system/SystemPaths.h"

struct AppTheme {
    std::string id;
    std::string name;
    std::string wallpaperPath = "";
    SDL_Color bgMain;
    SDL_Color bannerBg;
    SDL_Color bannerBorder;
    SDL_Color cardBg;
    SDL_Color cardSelected;
    SDL_Color accent;

    static const std::vector<AppTheme>& getPresets() {
        static const std::vector<AppTheme> presets = {
            {
                "cyber_blue", "Nuit Bleue (Defaut)", "",
                { 13, 15, 20, 255 },{ 18, 21, 29, 240 },{ 35, 41, 56, 180 },
                { 21, 24, 32, 255 },{ 30, 35, 48, 255 },{ 56, 189, 248, 255 }
            },
            {
                "oled_dark", "Noir Pur (OLED)", "",
                { 0, 0, 0, 255 },{ 10, 10, 12, 245 },{ 28, 28, 34, 180 },
                { 14, 14, 18, 255 },{ 24, 24, 30, 255 },{ 250, 204, 21, 255 }
            },
            {
                "synthwave", "Synthwave Violet", "",
                { 19, 13, 28, 255 },{ 27, 18, 41, 240 },{ 58, 38, 86, 180 },
                { 30, 21, 44, 255 },{ 44, 30, 64, 255 },{ 232, 121, 249, 255 }
            },
            {
                "emerald", "Foret Emeraude", "",
                { 11, 20, 18, 255 },{ 16, 29, 26, 240 },{ 32, 58, 52, 180 },
                { 19, 34, 30, 255 },{ 28, 50, 44, 255 },{ 52, 211, 153, 255 }
            },
            {
                "crimson", "Rubis Console", "",
                { 22, 13, 16, 255 },{ 32, 18, 23, 240 },{ 64, 35, 45, 180 },
                { 34, 20, 25, 255 },{ 50, 29, 36, 255 },{ 244, 63, 94, 255 }
            }
        };
        return presets;
    }

    static bool parseThemeFile(const std::filesystem::path& iniPath, AppTheme& outTheme) {
        std::ifstream file(iniPath);
        if (!file.is_open()) return false;

        outTheme = getPresets()[0]; // Valeurs par défaut si un champ manque dans le .ini
        outTheme.id = iniPath.parent_path().filename().string();
        outTheme.name = outTheme.id;

        auto parseColor = [](const std::string& val, SDL_Color& target) {
            unsigned int r = 0, g = 0, b = 0, a = 255;
            int count = std::sscanf(val.c_str(), "%u,%u,%u,%u", &r, &g, &b, &a);
            if (count >= 3) {
                target = { static_cast<Uint8>(r), static_cast<Uint8>(g), static_cast<Uint8>(b), static_cast<Uint8>(count == 4 ? a : 255) };
            }
            };

        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#' || line[0] == ';') continue;

            if (line.rfind("name=", 0) == 0) outTheme.name = line.substr(5);
            else if (line.rfind("wallpaper=", 0) == 0) {
                std::string wp = line.substr(10);
                if (!wp.empty()) {
                    outTheme.wallpaperPath = (iniPath.parent_path() / wp).string();
                }
            }
            else if (line.rfind("bgMain=", 0) == 0)       parseColor(line.substr(7), outTheme.bgMain);
            else if (line.rfind("bannerBg=", 0) == 0)     parseColor(line.substr(9), outTheme.bannerBg);
            else if (line.rfind("bannerBorder=", 0) == 0) parseColor(line.substr(13), outTheme.bannerBorder);
            else if (line.rfind("cardBg=", 0) == 0)       parseColor(line.substr(7), outTheme.cardBg);
            else if (line.rfind("cardSelected=", 0) == 0) parseColor(line.substr(13), outTheme.cardSelected);
            else if (line.rfind("accent=", 0) == 0)       parseColor(line.substr(7), outTheme.accent);
        }
        return true;
    }

    static std::vector<AppTheme> getAllThemes() {
        std::vector<AppTheme> all = getPresets();
        namespace fs = std::filesystem;

        fs::path themesDir = SystemPaths::getThemesDir();
        if (!fs::exists(themesDir)) return all;

        for (const auto& entry : fs::directory_iterator(themesDir)) {
            if (!entry.is_directory()) continue;
            fs::path iniPath = entry.path() / "theme.ini";
            AppTheme custom;
            if (fs::exists(iniPath) && parseThemeFile(iniPath, custom)) {
                all.push_back(custom);
            }
        }
        return all;
    }

    static AppTheme getById(const std::string& searchId) {
        for (const auto& t : getAllThemes()) {
            if (t.id == searchId) return t;
        }
        return getPresets()[0];
    }
};
