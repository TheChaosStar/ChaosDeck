#include "InGameOverlay.h"

OverlayAction InGameOverlay::handleInput(const InputState& input)
{
    if (input.up && m_selectedIndex > 0) m_selectedIndex--;
    if (input.down && m_selectedIndex < 3) m_selectedIndex++;

    // Appuyer à nouveau sur B ou Home reprend directement la partie
    if (input.back || input.homeButton) {
        return OverlayAction::RESUME;
    }

    if (input.select) {
        switch (m_selectedIndex) {
        case 0: return OverlayAction::RESUME;
        case 1: return OverlayAction::SAVE_STATE;
        case 2: return OverlayAction::LOAD_STATE;
        case 3: return OverlayAction::QUIT_GAME;
        }
    }
    return OverlayAction::NONE;
}

void InGameOverlay::render(const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint, const std::string& gameTitle) const
{
    // 1. Voile sombre semi-transparent sur tout l'écran (effet superposition)
    SDL_SetRenderDrawColor(gfx.renderer, 6, 8, 12, 215);
    SDL_FRect fullScreen = { 0.0f, 0.0f, 1280.0f, 720.0f };
    SDL_RenderFillRect(gfx.renderer, &fullScreen);

    // 2. Fenêtre centrale façon Nintendo Switch
    SDL_FRect modal = { 410.0f, 150.0f, 460.0f, 410.0f };
    gfx.drawRoundedOutline(modal, 20.0f, 2.5f, theme.accent);
    gfx.drawRoundedRect(modal, 20.0f, theme.bannerBg);

    gfx.drawText(gfx.fontSmall, "JEU EN PAUSE", 640.0f, 175.0f, theme.accent, true);
    gfx.drawText(gfx.fontTitle, gameTitle, 640.0f, 205.0f, { 255, 255, 255, 255 }, true);

    if (!m_statusMsg.empty()) {
        gfx.drawText(gfx.fontSmall, m_statusMsg, 640.0f, 248.0f, { 74, 222, 128, 255 }, true);
    }

    const std::vector<std::string> options = {
        "Reprendre la partie",
        "Sauvegarde rapide (Save State)",
        "Charger la sauvegarde rapide",
        "Quitter le jeu"
    };

    for (int i = 0; i < static_cast<int>(options.size()); ++i) {
        bool sel = (i == m_selectedIndex);
        SDL_FRect btn = { 445.0f, 280.0f + static_cast<float>(i) * 62.0f, 390.0f, 50.0f };

        SDL_Color bg = sel ? (i == 3 ? SDL_Color{ 220, 38, 38, 255 } : theme.accent) : theme.cardBg;
        SDL_Color fg = sel ? SDL_Color{ 13, 15, 20, 255 } : SDL_Color{ 230, 235, 245, 255 };
        if (sel && i == 3) fg = { 255, 255, 255, 255 };

        gfx.drawRoundedRect(btn, 12.0f, bg);
        gfx.drawText(gfx.fontSub, options[i], 640.0f, btn.y + 14.0f, fg, true);
    }

    buttonHint.render(gfx, {
        { GamepadIcon::DPAD_UD, "Choisir" },
        { GamepadIcon::A,       "Valider" },
        { GamepadIcon::B,       "Reprendre" }
        }, theme);
}
