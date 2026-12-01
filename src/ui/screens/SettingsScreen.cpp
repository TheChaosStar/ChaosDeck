#include "SettingsScreen.h"
#include "../../system/SystemMonitor.h"
#include <algorithm>
#include <cctype>

std::vector<int> SettingsScreen::getFilteredCoreIndices(const std::vector<CoreItem>& cores) const
{
    std::vector<int> indices;
    std::string q = m_coreSearchQuery;
    std::transform(q.begin(), q.end(), q.begin(), [](unsigned char c) { return std::tolower(c); });

    for (int i = 0; i < static_cast<int>(cores.size()); ++i) {
        if (q.empty()) {
            indices.push_back(i);
        }
        else {
            std::string name = cores[i].name;
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
            if (name.find(q) != std::string::npos) indices.push_back(i);
        }
    }
    return indices;
}

void SettingsScreen::renderSidebar(const UIRenderer& gfx, const AppTheme& theme) const
{
    gfx.drawText(gfx.fontTitle, "Parametres", 65, 50, { 245, 247, 250, 255 });

    for (int i = 0; i < static_cast<int>(m_categories.size()); ++i) {
        bool selected = (i == m_activeTab);
        SDL_FRect btnRect = { 60.0f, 115.0f + static_cast<float>(i) * 64.0f, 270.0f, 52.0f };

        if (selected && !m_inContentPanel) {
            gfx.drawRoundedOutline(btnRect, 12.0f, 2.5f, theme.accent);
        }
        gfx.drawRoundedRect(btnRect, 12.0f, selected ? theme.cardSelected : theme.cardBg);

        // Icône PNG colorée dynamiquement avec le thème
        if (m_categories[i].texture) {
            SDL_Color iconCol = selected ? theme.accent : SDL_Color{ 160, 170, 190, 255 };
            SDL_SetTextureColorMod(m_categories[i].texture, iconCol.r, iconCol.g, iconCol.b);
            SDL_FRect iconDst = { btnRect.x + 16.0f, btnRect.y + 14.0f, 24.0f, 24.0f };
            SDL_RenderTexture(gfx.renderer, m_categories[i].texture, nullptr, &iconDst);
        }

        SDL_Color txtCol = selected ? SDL_Color{ 255, 255, 255, 255 } : SDL_Color{ 170, 180, 200, 255 };
        gfx.drawText(gfx.fontSub, m_categories[i].label, btnRect.x + 54.0f, btnRect.y + 15.0f, txtCol);
    }
}

void SettingsScreen::renderDisplayTab(const UIRenderer& gfx, const AppTheme& theme) const {
    gfx.drawText(gfx.fontTitle, "Affichage & Ecran", 380, 50, { 245, 247, 250, 255 });

    // Option 0 : Luminosité
    SDL_FRect row0 = { 380.0f, 115.0f, 840.0f, 75.0f };
    if (m_inContentPanel && m_optionIndex == 0) gfx.drawRoundedOutline(row0, 14.0f, 2.0f, theme.accent);
    gfx.drawRoundedRect(row0, 14.0f, (m_inContentPanel && m_optionIndex == 0) ? theme.cardSelected : theme.cardBg);
    gfx.drawText(gfx.fontSub, "Luminosite de l'ecran", 405.0f, 140.0f, { 255, 255, 255, 255 });

    // Barre de progression luminosité
    gfx.drawRoundedRect({ 880.0f, 145.0f, 240.0f, 14.0f }, 7.0f, { 15, 18, 25, 255 });
    gfx.drawRoundedRect({ 880.0f, 145.0f, 240.0f * (static_cast<float>(m_brightness) / 100.0f), 14.0f }, 7.0f, theme.accent);
    gfx.drawText(gfx.fontSmall, std::to_string(m_brightness) + "%", 1140.0f, 142.0f, theme.accent);

    // Option 1 : Compteur FPS
    SDL_FRect row1 = { 380.0f, 205.0f, 840.0f, 75.0f };
    if (m_inContentPanel && m_optionIndex == 1) gfx.drawRoundedOutline(row1, 14.0f, 2.0f, theme.accent);
    gfx.drawRoundedRect(row1, 14.0f, (m_inContentPanel && m_optionIndex == 1) ? theme.cardSelected : theme.cardBg);
    gfx.drawText(gfx.fontSub, "Afficher les performances (FPS)", 405.0f, 230.0f, { 255, 255, 255, 255 });
    gfx.drawText(gfx.fontSmall, m_showFps ? "ACTIVE" : "DESACTIVE", 1110.0f, 232.0f, m_showFps ? SDL_Color{ 74, 222, 128, 255 } : SDL_Color{ 140, 150, 170, 255 });
}

void SettingsScreen::renderAudioTab(const UIRenderer& gfx, const AppTheme& theme) const {
    gfx.drawText(gfx.fontTitle, "Son & Audio", 380, 50, { 245, 247, 250, 255 });

    SDL_FRect row0 = { 380.0f, 115.0f, 840.0f, 75.0f };
    if (m_inContentPanel) gfx.drawRoundedOutline(row0, 14.0f, 2.0f, theme.accent);
    gfx.drawRoundedRect(row0, 14.0f, m_inContentPanel ? theme.cardSelected : theme.cardBg);
    gfx.drawText(gfx.fontSub, "Volume Principal", 405.0f, 140.0f, { 255, 255, 255, 255 });

    gfx.drawRoundedRect({ 880.0f, 145.0f, 240.0f, 14.0f }, 7.0f, { 15, 18, 25, 255 });
    gfx.drawRoundedRect({ 880.0f, 145.0f, 240.0f * (static_cast<float>(m_volume) / 100.0f), 14.0f }, 7.0f, theme.accent);
    gfx.drawText(gfx.fontSmall, std::to_string(m_volume) + "%", 1140.0f, 142.0f, theme.accent);
}

void SettingsScreen::renderNetworkTab(const UIRenderer& gfx, const AppTheme& theme) const {
    gfx.drawText(gfx.fontTitle, "Reseau & Connectivite", 380, 50, { 245, 247, 250, 255 });

    bool connected = SystemMonitor::isNetworkConnected();
    SDL_FRect card = { 380.0f, 115.0f, 840.0f, 130.0f };
    gfx.drawRoundedRect(card, 14.0f, theme.cardBg);

    gfx.drawText(gfx.fontSub, "Statut de la connexion :", 405.0f, 140.0f, { 170, 180, 200, 255 });
    gfx.drawText(gfx.fontSub, connected ? "Connecte" : "Hors ligne", 660.0f, 140.0f, connected ? SDL_Color{ 74, 222, 128, 255 } : SDL_Color{ 244, 63, 94, 255 });

    gfx.drawText(gfx.fontSub, "Adresse IP locale :", 405.0f, 185.0f, { 170, 180, 200, 255 });
    gfx.drawText(gfx.fontSub, SystemMonitor::getLocalIPAddress(), 660.0f, 185.0f, { 255, 255, 255, 255 });
}

void SettingsScreen::renderCoresTab(const UIRenderer& gfx, const AppTheme& theme, const std::vector<CoreItem>& cores) const {
    gfx.drawText(gfx.fontTitle, "Cores Libretro", 380, 50, { 245, 247, 250, 255 });
    if (!m_coreStatusMessage.empty()) gfx.drawText(gfx.fontSmall, m_coreStatusMessage, 950, 60, theme.accent);

    SDL_FRect searchRect = { 380.0f, 115.0f, 840.0f, 42.0f };
    bool searchActive = (m_inContentPanel && m_coreSearchFocused);
    gfx.drawRoundedRect(searchRect, 10.0f, searchActive ? theme.cardSelected : theme.cardBg);
    gfx.drawRoundedOutline(searchRect, 10.0f, searchActive ? 2.0f : 1.0f, searchActive ? theme.accent : theme.bannerBorder);

    std::string cursor = (searchActive || m_keyboard.isActive()) ? "_" : "";
    std::string label = m_coreSearchQuery.empty() ? ("Rechercher un core (Haut ou Y)..." + cursor) : (m_coreSearchQuery + cursor);
    gfx.drawText(gfx.fontSub, label, 400.0f, 125.0f, m_coreSearchQuery.empty() ? SDL_Color{ 110, 120, 140, 255 } : SDL_Color{ 255, 255, 255, 255 });

    auto filtered = getFilteredCoreIndices(cores);
    for (int i = 0; i < 6; ++i) {
        int pos = m_coreScrollOffset + i;
        if (pos >= static_cast<int>(filtered.size())) break;

        const CoreItem& core = cores[filtered[pos]];
        bool sel = (m_inContentPanel && !m_coreSearchFocused && !m_keyboard.isActive() && pos == m_coreSelectedIndex);
        SDL_FRect row = { 380.0f, 172.0f + static_cast<float>(i) * 52.0f, 840.0f, 44.0f };

        if (sel) gfx.drawRoundedOutline(row, 10.0f, 2.0f, theme.accent);
        gfx.drawRoundedRect(row, 10.0f, sel ? theme.cardSelected : theme.cardBg);
        gfx.drawText(gfx.fontSub, core.name, 405.0f, row.y + 11.0f, sel ? SDL_Color{ 255, 255, 255, 255 } : SDL_Color{ 190, 200, 215, 255 });

        if (core.isInstalled) {
            gfx.drawRoundedRect({ 1050.0f, row.y + 9.0f, 150.0f, 26.0f }, 8.0f, { 20, 83, 45, 255 });
            gfx.drawText(gfx.fontSmall, "[✓] INSTALLE", 1125.0f, row.y + 13.0f, { 74, 222, 128, 255 }, true);
        }
        else {
            gfx.drawText(gfx.fontSmall, "Disponible", 1125.0f, row.y + 13.0f, { 100, 110, 130, 255 }, true);
        }
    }
}

void SettingsScreen::renderSystemTab(const UIRenderer& gfx, const AppTheme& theme) const {
    gfx.drawText(gfx.fontTitle, "Informations Systeme", 380, 50, { 245, 247, 250, 255 });

    SDL_FRect card = { 380.0f, 115.0f, 840.0f, 180.0f };
    gfx.drawRoundedRect(card, 14.0f, theme.cardBg);

    gfx.drawText(gfx.fontSub, "Systeme :", 405.0f, 140.0f, { 170, 180, 200, 255 });
    gfx.drawText(gfx.fontSub, "Console OS v1.0 (Linux x86_64)", 660.0f, 140.0f, { 255, 255, 255, 255 });

    gfx.drawText(gfx.fontSub, "Stockage interne :", 405.0f, 185.0f, { 170, 180, 200, 255 });
    gfx.drawText(gfx.fontSub, SystemMonitor::getFreeDiskSpaceStr(), 660.0f, 185.0f, theme.accent);

    gfx.drawText(gfx.fontSub, "Port Cartouche :", 405.0f, 230.0f, { 170, 180, 200, 255 });
    gfx.drawText(gfx.fontSub, "/media/cartouche", 660.0f, 230.0f, { 255, 255, 255, 255 });
}

void SettingsScreen::init(SDL_Renderer * renderer)
{
    shutdown();
    m_categories = {
        { SettingsTab::DISPLAY, "Affichage",      "../assets/icons/monitor.png", nullptr },
        { SettingsTab::AUDIO,   "Son",            "../assets/icons/headphones.png",   nullptr },
        { SettingsTab::NETWORK, "Reseau",         "../assets/icons/wifi.png",    nullptr },
        { SettingsTab::CORES,   "Cores Libretro", "../assets/icons/cpu.png",     nullptr },
        { SettingsTab::SYSTEM,  "Systeme",        "../assets/icons/info.png",    nullptr }
    };

    for (auto& cat : m_categories) {
        UIRenderer::reloadTexture(renderer, UIRenderer::getAssetPath(cat.iconRelPath), cat.texture);
    }
    refreshSystemValues();
}

void SettingsScreen::shutdown()
{
    for (auto& cat : m_categories) {
        if (cat.texture) {
            SDL_DestroyTexture(cat.texture);
            cat.texture = nullptr;
        }
    }
}

void SettingsScreen::refreshSystemValues()
{
    m_brightness = SystemMonitor::getBrightness();
    m_volume = SystemMonitor::getVolume();
}

bool SettingsScreen::handleInput(const InputState & input, CoreDownloader & downloader, const UIRenderer & gfx, const AppTheme & theme, const ButtonHintWidget & buttonHint)
{
    // 1. Gestion du clavier virtuel (dans l'onglet Cores)
    if (m_keyboard.isActive()) {
        if (input.up) m_keyboard.moveUp();
        if (input.down) m_keyboard.moveDown();
        if (input.left) m_keyboard.moveLeft();
        if (input.right) m_keyboard.moveRight();
        if (input.select) m_keyboard.pressSelectedKey();
        if (input.back) m_keyboard.close();
        return false;
    }

    // 2. Navigation dans la barre latérale (à gauche)
    if (!m_inContentPanel) {
        if (input.up && m_activeTab > 0) m_activeTab--;
        if (input.down && m_activeTab < static_cast<int>(m_categories.size()) - 1) m_activeTab++;

        if (input.right || input.select) {
            m_inContentPanel = true;
            m_optionIndex = 0;
            m_coreSearchFocused = false;

            // Si on entre dans Cores Libretro et que la liste est vide, on la charge
            if (static_cast<SettingsTab>(m_activeTab) == SettingsTab::CORES && downloader.getCores().empty()) {
                m_coreStatusMessage = "Chargement de la liste...";
                SDL_SetRenderDrawColor(gfx.renderer, theme.bgMain.r, theme.bgMain.g, theme.bgMain.b, 255);
                SDL_RenderClear(gfx.renderer);
                render(gfx, theme, buttonHint, downloader.getCores());
                SDL_RenderPresent(gfx.renderer);

                m_coreStatusMessage = downloader.fetchAvailableCores() ? "" : "Erreur reseau";
            }
            else if (static_cast<SettingsTab>(m_activeTab) == SettingsTab::CORES) {
                downloader.refreshLocalStatus();
            }
        }
        else if (input.back) {
            return true; // Quitte les paramètres -> retour Dashboard
        }
        return false;
    }

    // 3. Navigation dans le panneau de droite selon l'onglet actif
    SettingsTab currentTab = static_cast<SettingsTab>(m_activeTab);

    if (currentTab == SettingsTab::CORES) {
        const auto& cores = downloader.getCores();
        auto filtered = getFilteredCoreIndices(cores);
        int total = static_cast<int>(filtered.size());

        if (!input.textInput.empty() && m_coreSearchFocused) {
            for (char c : input.textInput) {
                if (c >= 32 && c <= 126 && m_coreSearchQuery.size() < 24) {
                    m_coreSearchQuery += c;
                    m_coreSelectedIndex = 0;
                    m_coreScrollOffset = 0;
                }
            }
        }
        if (input.backspace && m_coreSearchFocused && !m_coreSearchQuery.empty()) {
            m_coreSearchQuery.pop_back();
            m_coreSelectedIndex = 0;
            m_coreScrollOffset = 0;
        }
        if (input.toggleKeyboard) {
            m_coreSearchFocused = true;
            m_keyboard.open(&m_coreSearchQuery, "Rechercher un core", 24, [this]() {
                m_coreSelectedIndex = 0;
                m_coreScrollOffset = 0;
                });
        }
        if (input.back || (input.left && !m_coreSearchFocused)) {
            m_inContentPanel = false;
            m_coreSearchFocused = false;
            m_coreStatusMessage.clear();
            return false;
        }
        if (input.up) {
            if (!m_coreSearchFocused) {
                if (m_coreSelectedIndex > 0) {
                    if (--m_coreSelectedIndex < m_coreScrollOffset) m_coreScrollOffset = m_coreSelectedIndex;
                }
                else {
                    m_coreSearchFocused = true;
                }
            }
        }
        if (input.down) {
            if (m_coreSearchFocused && total > 0) {
                m_coreSearchFocused = false;
                m_coreSelectedIndex = 0;
            }
            else if (!m_coreSearchFocused && m_coreSelectedIndex < total - 1) {
                if (++m_coreSelectedIndex >= m_coreScrollOffset + 6) m_coreScrollOffset = m_coreSelectedIndex - 5;
            }
        }
        if (input.select) {
            if (m_coreSearchFocused) {
                m_keyboard.open(&m_coreSearchQuery, "Rechercher un core", 24, [this]() {
                    m_coreSelectedIndex = 0;
                    m_coreScrollOffset = 0;
                    });
            }
            else if (total > 0 && m_coreSelectedIndex < total) {
                int realIdx = filtered[m_coreSelectedIndex];
                m_coreStatusMessage = "Telechargement...";
                SDL_SetRenderDrawColor(gfx.renderer, theme.bgMain.r, theme.bgMain.g, theme.bgMain.b, 255);
                SDL_RenderClear(gfx.renderer);
                render(gfx, theme, buttonHint, cores);
                SDL_RenderPresent(gfx.renderer);

                m_coreStatusMessage = downloader.installCore(realIdx) ? "Core installe !" : "Echec.";
            }
        }
        return false;
    }

    // Onglets Affichage, Son, Réseau, Système
    if (input.back) {
        m_inContentPanel = false;
        return false;
    }

    if (currentTab == SettingsTab::DISPLAY) {
        if (input.up && m_optionIndex > 0) m_optionIndex--;
        if (input.down && m_optionIndex < 1) m_optionIndex++;

        if (m_optionIndex == 0 && (input.left || input.right)) {
            m_brightness += input.right ? 10 : -10;
            m_brightness = std::clamp(m_brightness, 10, 100);
            SystemMonitor::setBrightness(m_brightness);
        }
        else if (m_optionIndex == 1 && (input.left || input.right || input.select)) {
            m_showFps = !m_showFps;
        }
    }
    else if (currentTab == SettingsTab::AUDIO) {
        if (input.left || input.right) {
            m_volume += input.right ? 5 : -5;
            m_volume = std::clamp(m_volume, 0, 100);
            SystemMonitor::setVolume(m_volume);
        }
    }

    return false;
}

void SettingsScreen::render(const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint, const std::vector<CoreItem>& cores) const {
    renderSidebar(gfx, theme);

    switch (static_cast<SettingsTab>(m_activeTab)) {
    case SettingsTab::DISPLAY: renderDisplayTab(gfx, theme); break;
    case SettingsTab::AUDIO:   renderAudioTab(gfx, theme); break;
    case SettingsTab::NETWORK: renderNetworkTab(gfx, theme); break;
    case SettingsTab::CORES:   renderCoresTab(gfx, theme, cores); break;
    case SettingsTab::SYSTEM:  renderSystemTab(gfx, theme); break;
    default: break;
    }

    m_keyboard.render(gfx);

    if (m_inContentPanel) {
        buttonHint.render(gfx, {
            { GamepadIcon::DPAD_ALL, "Ajuster" },
            { GamepadIcon::B,        "Categories" }
            }, theme);
    }
    else {
        buttonHint.render(gfx, {
            { GamepadIcon::DPAD_UD, "Categories" },
            { GamepadIcon::A,       "Ouvrir" },
            { GamepadIcon::B,       "Dashboard" }
            }, theme);
    }
}
