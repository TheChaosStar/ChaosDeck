#pragma once
#include <SDL3/SDL.h>
#include <string>
#include "AppTheme.h"

struct UserProfile {
	std::string id = "player_1";
	std::string name = "Joueur 1";
	std::string avatarPath = "";
	SDL_Texture* avatarTex = nullptr;
	AppTheme theme = AppTheme::getPresets()[0];
};