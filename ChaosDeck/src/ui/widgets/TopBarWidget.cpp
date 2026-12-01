#include "TopBarWidget.h"
#include "../../system/SystemMonitor.h"
#include "../../system/ProfileManager.h"
#include <cstdlib>
#include <cctype>
#include <cmath>

void TopBarWidget::updateSystemCacheIfNeeded() const
{
    Uint64 now = SDL_GetTicks();
    if (m_lastSysUpdate == 0 || (now - m_lastSysUpdate) >= 1000) {
        m_lastSysUpdate = now;
        m_cachedTime = SystemMonitor::getCurrentTimeStr();
        m_cachedBattery = SystemMonitor::getBatteryPercentage();
        m_cachedWifi = SystemMonitor::isNetworkConnected();
    }
}


TopBarWidget::TopBarWidget()
{
    ProfileManager::load(m_profile);
	m_profile.avatarPath = UIRenderer::getAssetPath("../assets/avatar.png");
}

void TopBarWidget::init(SDL_Renderer * renderer)
{
	UIRenderer::reloadTexture(renderer, m_profile.avatarPath, m_profile.avatarTex);
}

void TopBarWidget::shutdown()
{
	if (m_profile.avatarTex) {
		SDL_DestroyTexture(m_profile.avatarTex);
		m_profile.avatarTex = nullptr;
	}
}

void TopBarWidget::render(const UIRenderer & gfx, bool isFocused, float animTime) const
{
    const AppTheme& theme = m_profile.theme;

    // 0. Fond de la barre supérieure + ombre portée vers le carrousel
    const float barHeight = 100.0f;
    const int shadowHeight = 32;

    // Fond de la TopBar issu du thème actif
    SDL_SetRenderDrawColor(gfx.renderer, theme.bannerBg.r, theme.bannerBg.g, theme.bannerBg.b, theme.bannerBg.a);
    SDL_FRect topBg = { 0.0f, 0.0f, 1280.0f, barHeight };
    SDL_RenderFillRect(gfx.renderer, &topBg);

    // Fine ligne de démarcation en bas de la TopBar
    SDL_SetRenderDrawColor(gfx.renderer, theme.bannerBorder.r, theme.bannerBorder.g, theme.bannerBorder.b, theme.bannerBorder.a);
    SDL_RenderLine(gfx.renderer, 0.0f, barHeight, 1280.0f, barHeight);

    // Ombre portée en dégradé entre la TopBar (y = 101) et le Carrousel (y = 133)
    for (int i = 0; i < shadowHeight; ++i) {
        float ratio = 1.0f - (static_cast<float>(i) / static_cast<float>(shadowHeight));
        Uint8 alpha = static_cast<Uint8>(160.0f * (ratio * ratio));
        SDL_SetRenderDrawColor(gfx.renderer, 5, 7, 10, alpha);
        float y = barHeight + 1.0f + static_cast<float>(i);
        SDL_RenderLine(gfx.renderer, 0.0f, y, 1280.0f, y);
    }

    // 1. Haut-Gauche : Tuile circulaire de profil
    float cx = 75.0f, cy = 50.0f, radius = 26.0f;

    // Ombre sous le cercle de profil
    gfx.drawCircle(cx, cy + 4.0f, radius, { 6, 8, 12, 160 });

    if (isFocused) {
        SDL_Color glow = theme.accent;
        glow.a = static_cast<Uint8>(180 + 75 * std::sin(animTime * 4.5f));
        gfx.drawCircleOutline(cx, cy, radius, 3.5f, glow);
    }

    gfx.drawCircle(cx, cy, radius, theme.cardSelected);

    if (m_profile.avatarTex) {
        SDL_FRect dst = { cx - radius + 3, cy - radius + 3, (radius - 3) * 2, (radius - 3) * 2 };
        SDL_RenderTexture(gfx.renderer, m_profile.avatarTex, nullptr, &dst);
    }
    else {
        std::string initial = "J";
        if (!m_profile.name.empty()) {
            char c = static_cast<char>(std::toupper(static_cast<unsigned char>(m_profile.name[0])));
            initial = std::string(1, c);
        }
        gfx.drawText(gfx.fontSub, initial, cx, cy - 11.0f, theme.accent, true);
    }

    SDL_Color nameColor = isFocused ? SDL_Color{ 255, 255, 255, 255 } : SDL_Color{ 170, 180, 200, 255 };
    gfx.drawText(gfx.fontSmall, m_profile.name, cx + radius + 14.0f, cy - 9.0f, nameColor);

    // 2. Haut-Droite : Heure, Batterie, Wi-Fi (centrés autour de Y = 40..42)
    updateSystemCacheIfNeeded();
    float rightX = 1220.0f;
    gfx.drawText(gfx.fontSub, m_cachedTime, rightX - 55.0f, 39.0f, { 240, 244, 250, 255 });

    int bat = m_cachedBattery;
    float batX = rightX - 155.0f, batY = 41.0f;
    SDL_Color batColor = (bat >= 0 && bat <= 20) ? SDL_Color{ 244, 63, 94, 255 } : SDL_Color{ 74, 222, 128, 255 };

    SDL_SetRenderDrawColor(gfx.renderer, 180, 190, 210, 255);
    SDL_FRect batOutline = { batX, batY, 32.0f, 16.0f };
    SDL_RenderRect(gfx.renderer, &batOutline);
    SDL_FRect batTip = { batX + 32.0f, batY + 4.0f, 3.0f, 8.0f };
    SDL_RenderFillRect(gfx.renderer, &batTip);

    float fillRatio = (bat < 0) ? 1.0f : (static_cast<float>(bat) / 100.0f);
    SDL_SetRenderDrawColor(gfx.renderer, batColor.r, batColor.g, batColor.b, 255);
    SDL_FRect batFill = { batX + 2.0f, batY + 2.0f, 28.0f * fillRatio, 12.0f };
    SDL_RenderFillRect(gfx.renderer, &batFill);

    std::string batLabel = (bat < 0) ? "AC" : (std::to_string(bat) + "%");
    gfx.drawText(gfx.fontSmall, batLabel, batX - 45.0f, 40.0f, { 200, 210, 225, 255 });

    bool wifiOk = m_cachedWifi;
    float wifiX = batX - 95.0f;
    for (int b = 0; b < 3; ++b) {
        float fb = static_cast<float>(b);
        float barH = 6.0f + fb * 4.5f;
        SDL_FRect bar = { wifiX + fb * 7.0f, 57.0f - barH, 4.5f, barH };
        SDL_SetRenderDrawColor(gfx.renderer, wifiOk ? theme.accent.r : 70, wifiOk ? theme.accent.g : 75, wifiOk ? theme.accent.b : 90, 255);
        SDL_RenderFillRect(gfx.renderer, &bar);
    }
}