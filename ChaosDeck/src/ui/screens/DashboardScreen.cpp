#include "DashboardScreen.h"

void DashboardScreen::init(SDL_Renderer* renderer) {
    m_topBar.init(renderer);
    m_carousel.init(renderer);
    m_dock.init(renderer);
}

void DashboardScreen::shutdown() {
    m_topBar.shutdown();
    m_carousel.shutdown();
    m_dock.shutdown();
}

void DashboardScreen::syncCartridge(SDL_Renderer* renderer, const std::vector<GameEntry>& games) {
    m_carousel.syncCartridge(renderer, games);
}

std::string DashboardScreen::handleInput(const InputState& input) {
    if (input.up) {
        if (m_focusZone == FocusZone::BOTTOM_DOCK) m_focusZone = FocusZone::CENTER_GAMES;
        else if (m_focusZone == FocusZone::CENTER_GAMES) m_focusZone = FocusZone::TOP_PROFILE;
    }
    if (input.down) {
        if (m_focusZone == FocusZone::TOP_PROFILE) m_focusZone = FocusZone::CENTER_GAMES;
        else if (m_focusZone == FocusZone::CENTER_GAMES) m_focusZone = FocusZone::BOTTOM_DOCK;
    }
    if (input.left) {
        if (m_focusZone == FocusZone::CENTER_GAMES) m_carousel.moveLeft();
        else if (m_focusZone == FocusZone::BOTTOM_DOCK) m_dock.moveLeft();
    }
    if (input.right) {
        if (m_focusZone == FocusZone::CENTER_GAMES) m_carousel.moveRight();
        else if (m_focusZone == FocusZone::BOTTOM_DOCK) m_dock.moveRight();
    }
    if (input.select) {
        if (m_focusZone == FocusZone::TOP_PROFILE) return "profile";
        if (m_focusZone == FocusZone::BOTTOM_DOCK) return m_dock.getSelectedAction();
        return m_carousel.getSelectedAction();
    }
    return "";
}

int DashboardScreen::getSelectedGameIndex() const {
    return (m_focusZone == FocusZone::CENTER_GAMES) ? m_carousel.getSelectedGameIndex() : -1;
}

void DashboardScreen::updateAndRender(const UIRenderer& gfx, const ButtonHintWidget& buttonHint, float deltaTime, float animTime) {
    m_topBar.render(gfx, m_focusZone == FocusZone::TOP_PROFILE, animTime);
    m_carousel.updateAndRender(gfx, deltaTime, m_focusZone == FocusZone::CENTER_GAMES, animTime);
    m_dock.render(gfx, m_focusZone == FocusZone::BOTTOM_DOCK, animTime);

    buttonHint.render(gfx, {
        { GamepadIcon::DPAD_ALL, "Naviguer" },
        { GamepadIcon::A,        "Selectionner" },
        { GamepadIcon::B,        "Quitter" }
    }, m_topBar.getProfile().theme);
}
