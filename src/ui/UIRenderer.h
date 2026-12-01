#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <string>
#include <unordered_map>

struct CachedText {
	SDL_Texture* texture = nullptr;
	float w = 0.0f;
	float h = 0.0f;
};

class UIRenderer
{
private:
	mutable std::unordered_map<std::string, CachedText> m_textCache;

public:
	SDL_Renderer* renderer = nullptr;
	TTF_Font* fontTitle = nullptr;
	TTF_Font* fontSub = nullptr;
	TTF_Font* fontSmall = nullptr;

	void clearTextCache();

	void drawText(TTF_Font* font, const std::string& text, float x, float y, SDL_Color color, bool center = false) const;
	void drawRoundedRect(SDL_FRect rect, float radius, SDL_Color color) const;
	void drawRoundedOutline(SDL_FRect rect, float radius, float thickness, SDL_Color color) const;
	void drawCircle(float cx, float cy, float radius, SDL_Color color) const;
	void drawCircleOutline(float cx, float cy, float radius, float thickness, SDL_Color color) const;

	static std::string getAssetPath(const std::string& relativePath);
	static void reloadTexture(SDL_Renderer* renderer, const std::string& path, SDL_Texture*& tex);
};
