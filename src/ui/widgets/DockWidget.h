#pragma once
#include "../UIRenderer.h"
#include <vector>
#include <string>

struct DockItem {
    std::string label;
    std::string actionType;
    std::string iconPath;
    SDL_Texture* texture = nullptr;
    SDL_Color accentColor;
};

class DockWidget {
private:
    std::vector<DockItem> m_items;
    int m_selectedIndex = 0;

public:
    void init(SDL_Renderer* renderer);
    void shutdown();

    void moveLeft();
    void moveRight();
    std::string getSelectedAction() const;

    void render(const UIRenderer& gfx, bool isFocused, float animTime) const;
};