#include "Application.h"
#include "../system/SystemPaths.h"
#include <curl/curl.h>
#include <algorithm>
#include <cstdlib>
#include <signal.h>
#include <sys/wait.h>

bool Application::initSDL() {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD) || !TTF_Init()) {
        SDL_Log("Erreur SDL_Init: %s", SDL_GetError());
        return false;
    }

    m_window = SDL_CreateWindow("Console OS", 1280, 720, SDL_WINDOW_FULLSCREEN);
    if (m_window) SDL_StartTextInput(m_window);

    m_gfx.renderer = m_window ? SDL_CreateRenderer(m_window, nullptr) : nullptr;
    if (!m_gfx.renderer) return false;

    SDL_SetRenderVSync(m_gfx.renderer, 1);
    SDL_SetRenderDrawBlendMode(m_gfx.renderer, SDL_BLENDMODE_BLEND);

    const char* bold = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";
    const char* reg = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    m_gfx.fontTitle = TTF_OpenFont(bold, 30);
    m_gfx.fontSub = TTF_OpenFont(reg, 18);
    m_gfx.fontSmall = TTF_OpenFont(bold, 15);

    m_buttonHint.init(m_gfx.renderer);
    m_settingsScreen.init(m_gfx.renderer);

    m_dashboard.init(m_gfx.renderer);
    m_dashboard.syncCartridge(m_gfx.renderer, m_library.getGames());

    m_sound.init();

    return true;
}

void Application::shutdownSDL() {
    m_input.shutdown();
    m_dashboard.shutdown();
    m_settingsScreen.shutdown();
    m_buttonHint.shutdown();
    m_sound.shutdown();
    m_gfx.clearTextCache();

    if (m_gfx.fontTitle) { TTF_CloseFont(m_gfx.fontTitle); m_gfx.fontTitle = nullptr; }
    if (m_gfx.fontSub) { TTF_CloseFont(m_gfx.fontSub); m_gfx.fontSub = nullptr; }
    if (m_gfx.fontSmall) { TTF_CloseFont(m_gfx.fontSmall); m_gfx.fontSmall = nullptr; }
    if (m_gfx.renderer) { SDL_DestroyRenderer(m_gfx.renderer); m_gfx.renderer = nullptr; }
    if (m_window) { SDL_DestroyWindow(m_window); m_window = nullptr; }

    TTF_Quit();
    SDL_Quit();
}

void Application::executeDashboardAction(const std::string& action, bool& inMenuLoop) {
    if (action == "quit") {
        playShutdownAndWait();
        inMenuLoop = false;
        m_running = false;
    }
    else if (action == "poweroff") {
        playShutdownAndWait();
        shutdownSDL();
        std::system("systemctl poweroff");
        inMenuLoop = false;
        m_running = false;
    }
    else if (action == "profile") {
        m_currentScreen = AppScreen::PROFILE;
    }
    else if (action == "launch_game" && m_library.hasAnyGame()) {
        int gameIdx = m_dashboard.getSelectedGameIndex();
        const GameEntry& game = m_library.getGames()[gameIdx];
        std::string title = game.title;
        bool isRA = !game.core.empty();

        shutdownSDL();
        SDL_Delay(150); // Laisse le temps au pilote DRM/KMS de libérer le CRTC

        pid_t pid = m_library.launchAsync(gameIdx, m_dashboard.getProfile());
        if (pid > 0) {
            runGameSession(pid, title, isRA);
        }
        inMenuLoop = false;
    }
    else if (action == "store") {
        m_storeScreen.init();
        m_currentScreen = AppScreen::STORE;
    }
    else if (action == "settings") {
        m_settingsScreen.refreshSystemValues();
        m_currentScreen = AppScreen::SETTINGS;
    }
}

void Application::playShutdownAndWait()
{
    m_sound.play(SoundEffect::SHUTDOWN, 0.9f);
    Uint64 start = SDL_GetTicks();
    while (m_sound.isPlaying() && (SDL_GetTicks() - start < 2000)) {
        m_sound.cleanupFinishedStreams();
        SDL_Delay(16);
    }
}

void Application::runGameSession(pid_t gamePid, const std::string& gameTitle, bool isRetroArch)
{
    SDL_Init(SDL_INIT_GAMEPAD);

    bool gameRunning = true;
    while (gameRunning) {
        int status = 0;
        pid_t res = waitpid(gamePid, &status, WNOHANG);
        if (res == gamePid || res < 0) {
            break;
        }

        InputState input = m_input.pollEvents();
        if (input.homeButton) {
            // En mode KMS/DRM direct, le bouton PS sauvegarde et quitte proprement vers le Dashboard
            if (isRetroArch) {
                LibraryManager::sendRetroArchCommand("QUIT");
                SDL_Delay(250);
            }
            kill(-gamePid, SIGTERM);
            waitpid(gamePid, nullptr, 0);
            break;
        }

        SDL_Delay(20);
    }

    m_input.shutdown();
    SDL_Quit();
    SDL_Delay(150); // Laisse le temps au pilote DRM/KMS de libérer l'écran avant de relancer le Dashboard
}

Application::Application()
    : m_library("/media/cartouche"), m_coreDownloader("x86_64") {}

Application::~Application() {
    shutdownSDL();
    curl_global_cleanup();
}

bool Application::init() {
    SystemPaths::ensureDirectories();
    curl_global_init(CURL_GLOBAL_DEFAULT);
    m_storeScreen.init();
    m_running = true;
    return true;
}

void Application::run() {
    bool firstBoot = true;

    while (m_running) {
        if (!initSDL()) break;

        if (firstBoot) {
            m_sound.play(SoundEffect::STARTUP, 0.9f);
            firstBoot = false;
        }

        Uint64 lastCheck = SDL_GetTicks();
        Uint64 lastFrame = SDL_GetTicks();
        bool inMenuLoop = true;

        bool lastCartridgeState = m_library.isCartridgePresent();
        Uint64 lastCartridgeSoundTime = 0;

        while (inMenuLoop) {
            Uint64 now = SDL_GetTicks();
            float dt = std::min(0.1f, static_cast<float>(now - lastFrame) / 1000.0f);
            lastFrame = now;
            m_animTime += dt;

            InputState input = m_input.pollEvents();
            m_sound.cleanupFinishedStreams();

            if (input.up || input.down || input.left || input.right || input.tabLeft || input.tabRight) {
                m_sound.play(SoundEffect::MOVE, 0.6f);
            }

            if (input.select) {
                m_sound.play(SoundEffect::SELECT, 0.6f);
            }

            if (input.back || input.backspace) {
                m_sound.play(SoundEffect::BACK, 0.6f);
            }

            if (input.quit) {
                inMenuLoop = false;
                m_running = false;
                break;
            }

            if (m_currentScreen == AppScreen::DASHBOARD) {
                if (input.back) {
                    playShutdownAndWait();
                    inMenuLoop = false;
                    m_running = false;
                }
                std::string action = m_dashboard.handleInput(input);
                if (!action.empty()) executeDashboardAction(action, inMenuLoop);
            }
            else if (m_currentScreen == AppScreen::PROFILE) {
                if (m_profileScreen.handleInput(input, m_dashboard.getProfile())) {
                    m_currentScreen = AppScreen::DASHBOARD;
                }
            }
            else if (m_currentScreen == AppScreen::SETTINGS) {
                if (m_settingsScreen.handleInput(input, m_coreDownloader, m_gfx, m_dashboard.getProfile().theme, m_buttonHint)) {
                    m_currentScreen = AppScreen::DASHBOARD;
                }
            }
            else if (m_currentScreen == AppScreen::STORE) {
                if (m_storeScreen.handleInput(input, m_gfx, m_dashboard.getProfile().theme, m_buttonHint)) {
                    m_currentScreen = AppScreen::DASHBOARD;
                }
            }

            if (!inMenuLoop) break;

            if (now - lastCheck > 1000) {
                lastCheck = now;
                if (m_library.update()) {
                    bool isNowPresent = m_library.isCartridgePresent();

                    if (isNowPresent != lastCartridgeState) {
                        if (now - lastCartridgeSoundTime > 1500) {
                            m_sound.play(isNowPresent ? SoundEffect::CARTRIDGE_IN : SoundEffect::CARTRIDGE_OUT, 0.85f);
                            lastCartridgeSoundTime = now;
                        }
                        lastCartridgeState = isNowPresent;
                    }
                    m_dashboard.syncCartridge(m_gfx.renderer, m_library.getGames());
                }
            }

            const SDL_Color& bg = m_dashboard.getProfile().theme.bgMain;
            SDL_SetRenderDrawColor(m_gfx.renderer, bg.r, bg.g, bg.b, 255);
            SDL_RenderClear(m_gfx.renderer);

            if (m_currentScreen == AppScreen::DASHBOARD) {
                m_dashboard.updateAndRender(m_gfx, m_buttonHint, dt, m_animTime);
            }
            else if (m_currentScreen == AppScreen::PROFILE) {
                m_profileScreen.render(m_gfx, m_buttonHint, m_dashboard.getProfile());
            }
            else if (m_currentScreen == AppScreen::SETTINGS) {
                m_settingsScreen.render(m_gfx, m_dashboard.getProfile().theme, m_buttonHint, m_coreDownloader.getCores());
            }
            else if (m_currentScreen == AppScreen::STORE) {
                m_storeScreen.render(m_gfx, m_dashboard.getProfile().theme, m_buttonHint);
            }

            SDL_RenderPresent(m_gfx.renderer);
            SDL_Delay(1);
        }

        if (!m_running) shutdownSDL();
    }
}
