#include "CarouselWidget.h"
#include <algorithm>
#include <cctype>
#include <cmath>

static std::string gameTypeToString(const std::string& type) {
    std::string typeLabel = type;
    std::transform(typeLabel.begin(), typeLabel.end(), typeLabel.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
        });
    return typeLabel;
}

void CarouselWidget::init(SDL_Renderer* renderer) {
    for (auto& tile : m_tiles) {
        UIRenderer::reloadTexture(renderer, tile.iconPath, tile.texture);
    }
}

void CarouselWidget::shutdown() {
    for (auto& tile : m_tiles) {
        if (tile.texture) { SDL_DestroyTexture(tile.texture); tile.texture = nullptr; }
    }
}

void CarouselWidget::syncCartridge(SDL_Renderer* renderer, const std::vector<GameEntry>& games) {
    shutdown();
    m_tiles.clear();

    if (!games.empty()) {
        for (int i = 0; i < static_cast<int>(games.size()); ++i) {
            bool isCartridge = (games[i].source == GameSource::CARTRIDGE);
            std::string prefix = isCartridge ? "CARTOUCHE • " : "INSTALLE • ";
            SDL_Color badgeColor = isCartridge ? SDL_Color{ 52, 211, 153, 255 } : SDL_Color{ 250, 204, 21, 255 };

            m_tiles.push_back({
                games[i].title,
                prefix + gameTypeToString(games[i].type),
                "launch_game",
                games[i].iconPath,
                nullptr,
                badgeColor,
                i
                });
        }
    }
    else {
        m_tiles.push_back({ "Aucun jeu", "Inserez une cartouche ou ouvrez la boutique", "empty", "", nullptr,{ 100, 110, 130, 255 }, -1 });
    }

    init(renderer);
    if (m_selectedIndex >= static_cast<int>(m_tiles.size())) {
        m_selectedIndex = 0;
        m_visualOffset = 0.0f;
    }
}

void CarouselWidget::moveLeft() { if (m_selectedIndex > 0) m_selectedIndex--; }
void CarouselWidget::moveRight() { if (m_selectedIndex < static_cast<int>(m_tiles.size()) - 1) m_selectedIndex++; }


std::string CarouselWidget::getSelectedAction() const {
    return m_tiles.empty() ? "" : m_tiles[m_selectedIndex].actionType;
}

int CarouselWidget::getSelectedGameIndex() const {
    return (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_tiles.size())) ? m_tiles[m_selectedIndex].gameIndex : -1;
}

void CarouselWidget::updateAndRender(const UIRenderer& gfx, float deltaTime, bool isFocused, float animTime) {
    float factor = std::min(1.0f, 14.0f * deltaTime);
    float targetOffset = static_cast<float>(m_selectedIndex);
    m_visualOffset += (targetOffset - m_visualOffset) * factor;
    if (std::abs(targetOffset - m_visualOffset) < 0.001f) m_visualOffset = targetOffset;

    for (int i = 0; i < static_cast<int>(m_tiles.size()); i++) {
        float dist = static_cast<float>(i) - m_visualOffset;
        float proximity = std::max(0.0f, 1.0f - std::abs(dist));
        float scale = 0.80f + 0.20f * proximity;

        float size = 270.0f * scale;
        float centerX = 640.0f + dist * 320.0f;
        float centerY = 305.0f;
        SDL_FRect cardRect = { centerX - size / 2.0f, centerY - size / 2.0f, size, size };

        gfx.drawRoundedRect({ cardRect.x, cardRect.y + 10.0f * scale, cardRect.w, cardRect.h }, 24.0f * scale, { 6, 8, 12, 160 });

        if (i == m_selectedIndex && isFocused) {
            SDL_Color glowColor = m_tiles[i].accentColor;
            glowColor.a = static_cast<Uint8>(180 + 75 * std::sin(animTime * 4.0f));
            gfx.drawRoundedOutline(cardRect, 22.0f * scale, 3.5f, glowColor);
        }

        SDL_Color cardBg = (i == m_selectedIndex && isFocused) ? SDL_Color{ 30, 35, 48, 255 } : SDL_Color{ 21, 24, 32, 255 };
        gfx.drawRoundedRect(cardRect, 22.0f * scale, cardBg);

        if (m_tiles[i].texture) {
            float maxIconSize = size - (80.0f * scale);
            float texW = 0, texH = 0;
            SDL_GetTextureSize(m_tiles[i].texture, &texW, &texH);
            float ratio = std::min(maxIconSize / texW, maxIconSize / texH);
            SDL_FRect iconRect = { centerX - (texW * ratio) / 2.0f, centerY - (texH * ratio) / 2.0f, texW * ratio, texH * ratio };
            SDL_RenderTexture(gfx.renderer, m_tiles[i].texture, nullptr, &iconRect);
        }
        else {
            float badgeSize = 64.0f * scale;
            SDL_Color badgeBg = m_tiles[i].accentColor;
            badgeBg.a = (i == m_selectedIndex && isFocused) ? 220 : 80;
            gfx.drawRoundedRect({ centerX - badgeSize / 2.0f, centerY - badgeSize / 2.0f, badgeSize, badgeSize }, 16.0f * scale, badgeBg);
        }
    }

    if (isFocused && !m_tiles.empty()) {
        const MenuTile& current = m_tiles[m_selectedIndex];
        gfx.drawText(gfx.fontTitle, current.title, 640, 470, { 245, 247, 250, 255 }, true);
        gfx.drawText(gfx.fontSub, current.subtitle, 640, 512, current.accentColor, true);
    }
}
