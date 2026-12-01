#include "DockWidget.h"
#include <cmath>

void DockWidget::init(SDL_Renderer* renderer) {
    shutdown();
    m_items.clear();

    m_items.push_back({ "Parametres", "settings", UIRenderer::getAssetPath("../assets/icons/settings.png"), nullptr,{ 250, 204, 21, 255 } });
    m_items.push_back({ "Boutique en ligne", "store", UIRenderer::getAssetPath("../assets/icons/store.png"), nullptr,{ 56, 189, 248, 255 } });
    m_items.push_back({ "Mode Terminal", "quit", UIRenderer::getAssetPath("../assets/icons/square-terminal.png"), nullptr,{ 244, 63, 94, 255 } });
    m_items.push_back({ "Eteindre la console", "poweroff", UIRenderer::getAssetPath("../assets/icons/power.png"), nullptr,{ 239, 68, 68, 255 } });

    for (auto& item : m_items) {
        UIRenderer::reloadTexture(renderer, item.iconPath, item.texture);
    }
}

void DockWidget::shutdown() {
    for (auto& item : m_items) {
        if (item.texture) { SDL_DestroyTexture(item.texture); item.texture = nullptr; }
    }
}

void DockWidget::moveLeft() { if (m_selectedIndex > 0) m_selectedIndex--; }
void DockWidget::moveRight() { if (m_selectedIndex < static_cast<int>(m_items.size()) - 1) m_selectedIndex++; }


std::string DockWidget::getSelectedAction() const {
    return m_items.empty() ? "" : m_items[m_selectedIndex].actionType;
}

void DockWidget::render(const UIRenderer& gfx, bool isFocused, float animTime) const {
    int count = static_cast<int>(m_items.size());
    if (count == 0) return;

    float radius = 25.0f, spacing = 80.0f, dockCenterY = 602.0f;
    float fCount = static_cast<float>(count - 1);
    float totalWidth = fCount * spacing + radius * 2.0f + 40.0f;

    SDL_FRect dockBg = { 640.0f - totalWidth / 2.0f, dockCenterY - radius - 12.0f, totalWidth, (radius + 12.0f) * 2.0f };
    gfx.drawRoundedRect(dockBg, radius + 12.0f, { 20, 23, 31, 220 });
    gfx.drawRoundedOutline(dockBg, radius + 12.0f, 1.0f, { 40, 45, 60, 180 });

    float startX = 640.0f - (fCount * spacing) / 2.0f;

    for (int i = 0; i < count; ++i) {
        float cx = startX + static_cast<float>(i) * spacing;
        bool selected = (isFocused && i == m_selectedIndex);
        float r = selected ? radius * 1.12f : radius;

        if (selected) {
            SDL_Color glow = m_items[i].accentColor;
            glow.a = static_cast<Uint8>(180 + 75 * std::sin(animTime * 4.5f));
            gfx.drawCircleOutline(cx, dockCenterY, r, 3.0f, glow);
        }

        gfx.drawCircle(cx, dockCenterY, r, selected ? SDL_Color{ 36, 42, 56, 255 } : SDL_Color{ 28, 32, 42, 255 });

        if (m_items[i].texture) {
            float iconSize = r * 1.05f;
            SDL_FRect dst = { cx - iconSize / 2.0f, dockCenterY - iconSize / 2.0f, iconSize, iconSize };
            SDL_RenderTexture(gfx.renderer, m_items[i].texture, nullptr, &dst);
        }
        else {
            SDL_Color dot = m_items[i].accentColor;
            dot.a = selected ? 255 : 140;
            gfx.drawCircle(cx, dockCenterY, r * 0.38f, dot);
        }
    }

    if (isFocused) {
        gfx.drawText(gfx.fontSmall, m_items[m_selectedIndex].label, 640.0f, dockCenterY - radius - 42.0f, m_items[m_selectedIndex].accentColor, true);
    }
}
