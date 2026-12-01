#include "StoreScreen.h"
#include "../../system/SystemPaths.h"
#include <filesystem>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

std::vector<int> StoreScreen::getFilteredIndices() const
{
    std::vector<int> indices;
    std::string q = m_searchQuery;
    std::transform(q.begin(), q.end(), q.begin(), [](unsigned char c) { return std::tolower(c); });

    for (int i = 0; i < static_cast<int>(m_catalog.size()); ++i) {
        if (m_activeCategory != StoreCategory::ALL && m_catalog[i].category != m_activeCategory) {
            continue;
        }
        if (!q.empty()) {
            std::string title = m_catalog[i].title;
            std::transform(title.begin(), title.end(), title.begin(), [](unsigned char c) { return std::tolower(c); });
            if (title.find(q) == std::string::npos) continue;
        }
        indices.push_back(i);
    }
    return indices;
}

void StoreScreen::refreshInstalledStatus()
{
    for (auto& item : m_catalog) {
        if (item.category == StoreCategory::THEMES) {
            item.isInstalled = fs::exists(SystemPaths::getThemesDir() / item.id / "theme.ini");
        }
        else {
            item.isInstalled = fs::exists(SystemPaths::getInstalledGamesDir() / item.id / "manifest.ini");
        }
    }
}

void StoreScreen::loadDemoCatalog()
{
    m_catalog = {
        { "moonlight", "Moonlight PC", "Moonlight Team", "Streamez vos jeux PC en 60 FPS avec faible latence.", "v6.1", "12 Mo", StoreCategory::APPS, "APP", "", "", false },
        { "celeste_classic", "Celeste Classic", "Maddy Makes Games", "Grimpez au sommet du mont Celeste dans ce jeu de plateforme culte.", "v1.0", "8 Mo", StoreCategory::GAMES, "NATIF", "", "", false },
        { "zelda_totk", "Zelda Tears Theme", "Communaute", "Theme complet avec fond d'ecran et couleurs Zonai.", "v1.1", "3 Mo", StoreCategory::THEMES, "THEME", "", "", false },
        { "retro_radio", "Retro Synth Radio", "ConsoleOS Dev", "Ecoutez des webradios Chiptune et Synthwave en arriere-plan.", "v1.0", "5 Mo", StoreCategory::APPS, "APP", "", "", false },
        { "super_tux", "SuperTux", "SuperTux Team", "Aventure plateforme classique inspiree de Super Mario.", "v0.6", "140 Mo", StoreCategory::GAMES, "NATIF", "", "", false },
        { "cyberpunk_2077", "Night City Theme", "Communaute", "Ambiance jaune neon et bleu electrique haute visibilite.", "v1.0", "2 Mo", StoreCategory::THEMES, "THEME", "", "", false }
    };
}

void StoreScreen::init()
{
    loadDemoCatalog();
    refreshInstalledStatus();
}

bool StoreScreen::handleInput(const InputState & input, const UIRenderer & gfx, const AppTheme & theme, const ButtonHintWidget & buttonHint)
{
    if (m_keyboard.isActive()) {
        if (input.up) m_keyboard.moveUp();
        if (input.down) m_keyboard.moveDown();
        if (input.left) m_keyboard.moveLeft();
        if (input.right) m_keyboard.moveRight();
        if (input.select) m_keyboard.pressSelectedKey();
        if (input.back) m_keyboard.close();
        return false;
    }

    // Saisie clavier physique dans la barre de recherche
    if (!input.textInput.empty() && m_searchFocused) {
        for (char c : input.textInput) {
            if (c >= 32 && c <= 126 && m_searchQuery.size() < 24) {
                m_searchQuery += c;
                m_selectedIndex = 0;
                m_scrollRow = 0;
            }
        }
    }
    if (input.backspace && m_searchFocused && !m_searchQuery.empty()) {
        m_searchQuery.pop_back();
        m_selectedIndex = 0;
        m_scrollRow = 0;
    }

    if (input.toggleKeyboard) {
        m_searchFocused = true;
        m_keyboard.open(&m_searchQuery, "Rechercher dans la boutique", 24, [this]() {
            m_selectedIndex = 0;
            m_scrollRow = 0;
            });
        return false;
    }

    if (input.back) {
        if (m_searchFocused) {
            m_searchFocused = false;
            return false;
        }
        m_statusMessage.clear();
        return true; // Retour au Dashboard
    }

    // Changement de catégorie avec LB / RB
    if (input.tabLeft || input.tabRight) {
        int cat = static_cast<int>(m_activeCategory);
        cat = input.tabRight ? (cat + 1) % 4 : (cat + 3) % 4;
        m_activeCategory = static_cast<StoreCategory>(cat);
        m_selectedIndex = 0;
        m_scrollRow = 0;
        m_searchFocused = false;
        return false;
    }

    auto filtered = getFilteredIndices();
    int total = static_cast<int>(filtered.size());

    // Navigation grille 2 colonnes
    if (input.left && !m_searchFocused && (m_selectedIndex % 2 == 1)) {
        m_selectedIndex--;
    }
    if (input.right && !m_searchFocused && (m_selectedIndex % 2 == 0) && (m_selectedIndex + 1 < total)) {
        m_selectedIndex++;
    }
    if (input.up) {
        if (!m_searchFocused) {
            if (m_selectedIndex >= 2) {
                m_selectedIndex -= 2;
                if (m_selectedIndex / 2 < m_scrollRow) m_scrollRow = m_selectedIndex / 2;
            }
            else {
                m_searchFocused = true;
            }
        }
    }
    if (input.down) {
        if (m_searchFocused && total > 0) {
            m_searchFocused = false;
            m_selectedIndex = 0;
        }
        else if (!m_searchFocused && (m_selectedIndex + 2 < total)) {
            m_selectedIndex += 2;
            if (m_selectedIndex / 2 >= m_scrollRow + 3) m_scrollRow = (m_selectedIndex / 2) - 2;
        }
    }

    if (input.select) {
        if (m_searchFocused) {
            m_keyboard.open(&m_searchQuery, "Rechercher dans la boutique", 24, [this]() {
                m_selectedIndex = 0;
                m_scrollRow = 0;
                });
        }
        else if (total > 0 && m_selectedIndex < total) {
            const StoreItem& item = m_catalog[filtered[m_selectedIndex]];
            if (item.isInstalled) {
                m_statusMessage = item.title + " est deja installe.";
            }
            else {
                // Point de branchement futur pour StoreManager::install(item)
                m_statusMessage = "Pret pour telechargement : " + item.title + " (" + item.sizeStr + ")";
            }
        }
    }

    return false;
}

void StoreScreen::render(const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint) const
{
    // 1. Titre et message de statut
    gfx.drawText(gfx.fontTitle, "Boutique Console OS", 70, 42, { 245, 247, 250, 255 });
    if (!m_statusMessage.empty()) {
        gfx.drawText(gfx.fontSmall, m_statusMessage, 780, 52, theme.accent);
    }

    // 2. Onglets de catégories (Tout / Jeux / Applications / Thèmes)
    const std::vector<std::pair<StoreCategory, std::string>> tabs = {
        { StoreCategory::ALL,    "Tout" },
        { StoreCategory::GAMES,  "Jeux" },
        { StoreCategory::APPS,   "Applications" },
        { StoreCategory::THEMES, "Themes" }
    };

    float tabX = 70.0f;
    for (const auto& [cat, label] : tabs) {
        bool active = (m_activeCategory == cat);
        float tabW = 140.0f;
        SDL_FRect tabRect = { tabX, 95.0f, tabW, 36.0f };
        gfx.drawRoundedRect(tabRect, 10.0f, active ? theme.accent : theme.cardBg);
        gfx.drawText(gfx.fontSmall, label, tabX + tabW / 2.0f, 104.0f,
            active ? SDL_Color{ 13, 15, 20, 255 } : SDL_Color{ 180, 190, 210, 255 }, true);
        tabX += tabW + 12.0f;
    }

    // 3. Barre de recherche à droite des onglets
    SDL_FRect searchRect = { 690.0f, 95.0f, 520.0f, 36.0f };
    gfx.drawRoundedRect(searchRect, 10.0f, m_searchFocused ? theme.cardSelected : theme.cardBg);
    gfx.drawRoundedOutline(searchRect, 10.0f, m_searchFocused ? 2.0f : 1.0f, m_searchFocused ? theme.accent : theme.bannerBorder);
    std::string cursor = (m_searchFocused || m_keyboard.isActive()) ? "_" : "";
    std::string searchLabel = m_searchQuery.empty() ? ("Rechercher (Y)..." + cursor) : (m_searchQuery + cursor);
    gfx.drawText(gfx.fontSmall, searchLabel, 708.0f, 104.0f, m_searchQuery.empty() ? SDL_Color{ 120, 130, 150, 255 } : SDL_Color{ 255, 255, 255, 255 });

    // 4. Grille 2 colonnes x 3 lignes des cartes de la boutique
    auto filtered = getFilteredIndices();
    const float cardW = 558.0f;
    const float cardH = 145.0f;
    const float gapX = 24.0f;
    const float gapY = 18.0f;

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 2; ++col) {
            int idxInFiltered = (m_scrollRow + row) * 2 + col;
            if (idxInFiltered >= static_cast<int>(filtered.size())) break;

            const StoreItem& item = m_catalog[filtered[idxInFiltered]];
            bool selected = (!m_searchFocused && !m_keyboard.isActive() && idxInFiltered == m_selectedIndex);

            float x = 70.0f + static_cast<float>(col) * (cardW + gapX);
            float y = 152.0f + static_cast<float>(row) * (cardH + gapY);
            SDL_FRect card = { x, y, cardW, cardH };

            if (selected) gfx.drawRoundedOutline(card, 14.0f, 2.5f, theme.accent);
            gfx.drawRoundedRect(card, 14.0f, selected ? theme.cardSelected : theme.cardBg);

            // Badge type (APP / NATIF / THEME)
            gfx.drawRoundedRect({ x + 18.0f, y + 16.0f, 76.0f, 24.0f }, 6.0f, theme.bannerBg);
            gfx.drawText(gfx.fontSmall, item.badgeText, x + 56.0f, y + 19.0f, theme.accent, true);

            // Titre, auteur et taille
            gfx.drawText(gfx.fontSub, item.title, x + 106.0f, y + 16.0f, { 255, 255, 255, 255 });
            gfx.drawText(gfx.fontSmall, item.author + "  •  " + item.sizeStr, x + 106.0f, y + 42.0f, { 140, 150, 170, 255 });

            // Description courte
            gfx.drawText(gfx.fontSmall, item.description, x + 18.0f, y + 76.0f, { 180, 190, 205, 255 });

            // Bouton d'état en bas à droite de la carte
            if (item.isInstalled) {
                gfx.drawRoundedRect({ x + cardW - 145.0f, y + cardH - 38.0f, 127.0f, 26.0f }, 8.0f, { 20, 83, 45, 255 });
                gfx.drawText(gfx.fontSmall, "[✓] INSTALLE", x + cardW - 81.0f, y + cardH - 34.0f, { 74, 222, 128, 255 }, true);
            }
            else {
                gfx.drawRoundedRect({ x + cardW - 145.0f, y + cardH - 38.0f, 127.0f, 26.0f }, 8.0f, theme.accent);
                gfx.drawText(gfx.fontSmall, "TELECHARGER", x + cardW - 81.0f, y + cardH - 34.0f, { 13, 15, 20, 255 }, true);
            }
        }
    }
    m_keyboard.render(gfx);
    buttonHint.render(gfx, {
        { GamepadIcon::DPAD_ALL, "Naviguer" },
        { GamepadIcon::LB,       "Categorie" },
        { GamepadIcon::Y,        "Rechercher" },
        { GamepadIcon::A,        "Installer" },
        { GamepadIcon::B,        "Retour" }
    }, theme);
}
