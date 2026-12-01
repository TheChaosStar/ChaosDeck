#pragma once
#include "../UIRenderer.h"
#include "../../system/LibraryManager.h"
#include <vector>
#include <string>

struct MenuTile {
	std::string title;
	std::string subtitle;
	std::string actionType;
	std::string iconPath;
	SDL_Texture* texture = nullptr;
	SDL_Color accentColor = { 60, 65, 78, 255 };
	int gameIndex = -1;
};

class CarouselWidget {
private:
	std::vector<MenuTile> m_tiles;
	int m_selectedIndex = 0;
	float m_visualOffset = 0.0f;

public:
	void init(SDL_Renderer* renderer);
	void shutdown();

	void syncCartridge(SDL_Renderer* renderer, const std::vector<GameEntry>& games);
	void moveLeft();
	void moveRight();

	std::string getSelectedAction() const;
	int getSelectedGameIndex() const;

	void updateAndRender(const UIRenderer& gfx, float deltaTime, bool isFocused, float animTime);
};