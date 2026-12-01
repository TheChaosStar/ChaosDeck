#pragma once
#include "../UIRenderer.h"
#include "../widgets/TopBarWidget.h"
#include "../widgets/CarouselWidget.h"
#include "../widgets/DockWidget.h"
#include "../widgets/ButtonHintWidget.h"
#include "../../core/InputManager.h"

enum class FocusZone { TOP_PROFILE, CENTER_GAMES, BOTTOM_DOCK };

class DashboardScreen {
private:
    FocusZone m_focusZone = FocusZone::CENTER_GAMES;
    TopBarWidget m_topBar;
    CarouselWidget m_carousel;
    DockWidget m_dock;

public:
    void init(SDL_Renderer* renderer);
    void shutdown();

    void syncCartridge(SDL_Renderer* renderer, const std::vector<GameEntry>& games);
    std::string handleInput(const InputState& input);

    int getSelectedGameIndex() const;
    UserProfile& getProfile() { return m_topBar.getProfile(); }

    void updateAndRender(const UIRenderer& gfx, const ButtonHintWidget& buttonHint, float deltaTime, float animTime);
};
