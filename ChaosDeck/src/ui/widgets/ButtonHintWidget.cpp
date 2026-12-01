#include "ButtonHintWidget.h"

void ButtonHintWidget::init(SDL_Renderer* renderer)
{
	shutdown();

	const std::vector<std::pair<GamepadIcon, std::string>> mapping = {
		{ GamepadIcon::A,				"../assets/buttons/btn_a.png" },
		{ GamepadIcon::B,				"../assets/buttons/btn_b.png" },
		{ GamepadIcon::X,				"../assets/buttons/btn_x.png" },
		{ GamepadIcon::Y,				"../assets/buttons/btn_y.png" },
		{ GamepadIcon::LB,				"../assets/buttons/btn_lb.png" },
		{ GamepadIcon::RB,				"../assets/buttons/btn_rb.png" },
		{ GamepadIcon::LT,				"../assets/buttons/btn_lt.png" },
		{ GamepadIcon::RT,				"../assets/buttons/btn_rt.png" },
		{ GamepadIcon::LS,				"../assets/buttons/btn_ls.png" },
		{ GamepadIcon::RS,				"../assets/buttons/btn_rs.png" },
		{ GamepadIcon::START,			"../assets/buttons/btn_start.png" },
		{ GamepadIcon::SELECT,			"../assets/buttons/btn_select.png" },
		{ GamepadIcon::MENU,			"../assets/buttons/btn_menu.png" },
		{ GamepadIcon::SHARE,			"../assets/buttons/btn_share.png" },
		{ GamepadIcon::DPAD_ALL,		"../assets/buttons/d-pad_all.png" },
		{ GamepadIcon::DPAD_UD,			"../assets/buttons/d-pad_up-down.png" },
		{ GamepadIcon::DPAD_UP,			"../assets/buttons/d-pad_up.png" },
		{ GamepadIcon::DPAD_DOWN,		"../assets/buttons/d-pad_down.png" },
		{ GamepadIcon::DPAD_LR,			"../assets/buttons/d-pad_left-right.png" },
		{ GamepadIcon::DPAD_LEFT,		"../assets/buttons/d-pad_left.png" },
		{ GamepadIcon::DPAD_RIGHT,		"../assets/buttons/d-pad_right.png" }
	};

	for (const auto& [icon, relPath] : mapping) {
		SDL_Texture* tex = nullptr;
		UIRenderer::reloadTexture(renderer, UIRenderer::getAssetPath(relPath), tex);
		if (tex) m_textures[icon] = tex;
	}

}

void ButtonHintWidget::shutdown()
{
	for (auto& [icon, tex] : m_textures) {
		if (tex) SDL_DestroyTexture(tex);
	}
	m_textures.clear();
}

void ButtonHintWidget::render(const UIRenderer& gfx, const std::vector<HintItem>& hints, const AppTheme& theme, float y) const
{
	if (hints.empty() || !gfx.fontSmall) return;

	// 0. Fond de la barre inférieure + ombre portée vers le haut
	const float barTop = y - 16.0f;
	const int shadowHeight = 28;

	// Ombre portée en dégradé au-dessus de la barre
	for (int i = 0; i < shadowHeight; ++i) {
		float ratio = static_cast<float>(i) / static_cast<float>(shadowHeight);
		Uint8 alpha = static_cast<Uint8>(160.0f * (ratio * ratio));
		SDL_SetRenderDrawColor(gfx.renderer, 5, 7, 10, alpha);
		float lineY = barTop - static_cast<float>(shadowHeight - i);
		SDL_RenderLine(gfx.renderer, 0.0f, lineY, 1280.0f, lineY);
	}

	// Fine ligne de démarcation en haut de la barre de hints (couleur du thème)
	SDL_SetRenderDrawColor(gfx.renderer, theme.bannerBorder.r, theme.bannerBorder.g, theme.bannerBorder.b, theme.bannerBorder.a);
	SDL_RenderLine(gfx.renderer, 0.0f, barTop, 1280.0f, barTop);

	// Fond de la barre inférieure (couleur du thème)
	SDL_SetRenderDrawColor(gfx.renderer, theme.bannerBg.r, theme.bannerBg.g, theme.bannerBg.b, theme.bannerBg.a);
	SDL_FRect bottomBg = { 0.0f, barTop + 1.0f, 1280.0f, 720.0f - (barTop + 1.0f) };
	SDL_RenderFillRect(gfx.renderer, &bottomBg);

	// 1. Calcul et rendu des icônes et libellés
	const float iconSize = 24.0f;
	const float iconTextGap = 8.0f;
	const float itemSpacing = 28.0f;

	float totalWidth = 0.0f;
	std::vector<float> textWidths;
	textWidths.reserve(hints.size());

	for (size_t i = 0; i < hints.size(); ++i) {
		int w = 0, h = 0;
		TTF_GetStringSize(gfx.fontSmall, hints[i].label.c_str(), 0, &w, &h);
		float fw = static_cast<float>(w);
		textWidths.push_back(fw);
		totalWidth += iconSize + iconTextGap + fw;
		if (i + 1 < hints.size()) totalWidth += itemSpacing;
	}

	float currentX = 640.0f - totalWidth / 2.0f;
	for (size_t i = 0; i < hints.size(); ++i) {
		auto it = m_textures.find(hints[i].icon);
		if (it != m_textures.end() && it->second) {
			SDL_FRect dst = { currentX, y - 3.0f, iconSize, iconSize };
			SDL_RenderTexture(gfx.renderer, it->second, nullptr, &dst);
		}
		currentX += iconSize + iconTextGap;

		gfx.drawText(gfx.fontSmall, hints[i].label, currentX, y, { 160, 170, 190, 255 }, false);
		currentX += textWidths[i] + itemSpacing;
	}
}
