#include "ProfileScreen.h"
#include "../../system/ProfileManager.h"

bool ProfileScreen::handleInput(const InputState& input, UserProfile& profile) {
    if (m_keyboard.isActive()) {
        if (input.up) m_keyboard.moveUp();
        if (input.down) m_keyboard.moveDown();
        if (input.left) m_keyboard.moveLeft();
        if (input.right) m_keyboard.moveRight();
        if (input.select) {
            m_keyboard.pressSelectedKey();
            if (!m_keyboard.isActive()) ProfileManager::save(profile);
        }
        if (input.back) {
            m_keyboard.close();
            ProfileManager::save(profile);
        }
        return false;
    }

    if (input.up || input.down) {
        m_selectedRow = (m_selectedRow == 0) ? 1 : 0;
    }

    if (m_selectedRow == 1 && (input.left || input.right)) {
        const auto& presets = AppTheme::getAllThemes();
        int total = static_cast<int>(presets.size());
        if (total > 0) {
            int idx = 0;
            for (int i = 0; i < total; ++i) {
                if (presets[i].id == profile.theme.id) { idx = i; break; }
            }
            if (input.right) idx = (idx + 1) % total;
            if (input.left)  idx = (idx - 1 + total) % total;

            profile.theme = presets[idx];
            ProfileManager::save(profile);
        }
    }

    if (input.select && m_selectedRow == 0) {
        m_keyboard.open(&profile.name, "Modifier le pseudo", 16);
        return false;
    }

    if (input.back) {
        m_selectedRow = 0;
        ProfileManager::save(profile);
        return true;
    }

    return false;
}

void ProfileScreen::render(const UIRenderer& gfx, const ButtonHintWidget& buttonHint, const UserProfile& profile) const {
    gfx.drawText(gfx.fontTitle, "Profil & Apparence", 80, 95, { 245, 247, 250, 255 });
    gfx.drawText(gfx.fontSub, "Personnalisez votre identite et le theme de la console.", 80, 140, { 140, 150, 170, 255 });

    // Carte 1 : Pseudo
    SDL_FRect cardPseudo = { 80, 195, 560, 130 };
    if (m_selectedRow == 0) gfx.drawRoundedOutline(cardPseudo, 16.0f, 2.5f, profile.theme.accent);
    gfx.drawRoundedRect(cardPseudo, 16.0f, m_selectedRow == 0 ? profile.theme.cardSelected : profile.theme.cardBg);
    gfx.drawCircle(145, 260, 38.0f, profile.theme.accent);
    gfx.drawText(gfx.fontTitle, profile.name, 210, 232, { 255, 255, 255, 255 });
    gfx.drawText(gfx.fontSmall, "Appuyez sur [A] pour renommer", 210, 276, profile.theme.accent);

    // Carte 2 : Sélecteur de Thème
    SDL_FRect cardTheme = { 80, 345, 560, 120 };
    if (m_selectedRow == 1) gfx.drawRoundedOutline(cardTheme, 16.0f, 2.5f, profile.theme.accent);
    gfx.drawRoundedRect(cardTheme, 16.0f, m_selectedRow == 1 ? profile.theme.cardSelected : profile.theme.cardBg);
    gfx.drawText(gfx.fontSmall, "THEME DE L'INTERFACE (< Gauche / Droite >)", 110, 365, { 150, 160, 180, 255 });
    gfx.drawText(gfx.fontTitle, profile.theme.name, 110, 398, { 255, 255, 255, 255 });

    // Pastilles des thèmes disponibles à droite de la carte
    const auto& presets = AppTheme::getAllThemes();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
        float px = 450.0f + static_cast<float>(i) * 34.0f;
        bool active = (presets[i].id == profile.theme.id);
        if (active) gfx.drawCircleOutline(px, 415.0f, 13.0f, 2.5f, { 255, 255, 255, 255 });
        gfx.drawCircle(px, 415.0f, 10.0f, presets[i].accent);
    }

    m_keyboard.render(gfx);
    buttonHint.render(gfx, {
        { GamepadIcon::DPAD_ALL, "Choisir" },
        { GamepadIcon::A,        "Modifier" },
        { GamepadIcon::B,        "Retour" }
        }, profile.theme);
}