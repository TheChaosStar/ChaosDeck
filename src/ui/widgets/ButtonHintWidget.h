#pragma once
#include "../UIRenderer.h"
#include "../../models/AppTheme.h"
#include <string>
#include <vector>
#include <unordered_map>

enum class GamepadIcon {
	A, B, X, Y,
	LB, RB, LT, RT, LS, RS,
	START, SELECT, MENU, SHARE,
	DPAD_ALL, 
	DPAD_UD, DPAD_UP, DPAD_DOWN,
	DPAD_LR, DPAD_LEFT, DPAD_RIGHT
};

struct HintItem {
	GamepadIcon icon;
	std::string label;
};

class ButtonHintWidget {
private:
	std::unordered_map<GamepadIcon, SDL_Texture*> m_textures;
	
public:
	void init(SDL_Renderer* renderer);
	void shutdown();

	void render(const UIRenderer& gfx, const std::vector<HintItem>& hints, const AppTheme& theme = AppTheme::getPresets()[0], float y = 680.0f) const;

};