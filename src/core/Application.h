#pragma once
#include <SDL3/SDL.h>
#include "InputManager.h"
#include "SoundManager.h"
#include "../system/LibraryManager.h"
#include "../system/CoreDownloader.h"
#include "../ui/UIRenderer.h"
#include "../ui/screens/DashboardScreen.h"
#include "../ui/screens/InGameOverlay.h"
#include "../ui/screens/SettingsScreen.h"
#include "../ui/screens/ProfileScreen.h"
#include "../ui/screens/StoreScreen.h"
#include "../ui/widgets/ButtonHintWidget.h"

enum class AppScreen { DASHBOARD, SETTINGS, PROFILE, STORE };

class Application {
private:
    bool m_running = false;
    AppScreen m_currentScreen = AppScreen::DASHBOARD;
    float m_animTime = 0.0f;

    SDL_Window* m_window = nullptr;
    UIRenderer m_gfx;
    InputManager m_input;
    LibraryManager m_library;
    CoreDownloader m_coreDownloader;

    SoundManager m_sound;

    ButtonHintWidget m_buttonHint;

    DashboardScreen m_dashboard;
    SettingsScreen m_settingsScreen;
    ProfileScreen m_profileScreen;
    StoreScreen m_storeScreen;
    InGameOverlay m_overlay;

    bool initSDL();
    void shutdownSDL();
    void executeDashboardAction(const std::string& action, bool& inMenuLoop);
    void playShutdownAndWait();
    void runGameSession(pid_t gamePid, const std::string& gameTitle, bool isRetroArch);

public:
    Application();
    ~Application();

    bool init();
    void run();
};