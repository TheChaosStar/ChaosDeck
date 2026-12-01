#include "UIRenderer.h"
#include <SDL3_image/SDL_image.h>
#include <filesystem>
#include <fstream>
#include <cmath>
#include <ctime>
#include <cstdio>

namespace fs = std::filesystem;

void UIRenderer::clearTextCache()
{
    for (auto& [key, entry] : m_textCache) {
        if (entry.texture) {
            SDL_DestroyTexture(entry.texture);
        }
    }
    m_textCache.clear();
}


void UIRenderer::drawText(TTF_Font* font, const std::string& text, float x, float y, SDL_Color color, bool center) const
{
    if (!font || text.empty() || !renderer) return;

    // Clé basée sur la police, la couleur RGB et le texte (l'alpha est géré dynamiquement)
    std::string key = std::to_string(reinterpret_cast<uintptr_t>(font)) + "|"
        + std::to_string(color.r) + "," + std::to_string(color.g) + "," + std::to_string(color.b) + "|"
        + text;

    auto it = m_textCache.find(key);
    if (it == m_textCache.end()) {
        // Évite une croissance infinie si l'utilisateur tape beaucoup de texte
        if (m_textCache.size() >= 256) {
            for (auto& [k, entry] : m_textCache) {
                if (entry.texture) SDL_DestroyTexture(entry.texture);
            }
            m_textCache.clear();
        }

        SDL_Color opaqueColor = { color.r, color.g, color.b, 255 };
        SDL_Surface* surf = TTF_RenderText_Blended(font, text.c_str(), 0, opaqueColor);
        if (!surf) return;

        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
        float w = static_cast<float>(surf->w);
        float h = static_cast<float>(surf->h);
        SDL_DestroySurface(surf);

        if (!tex) return;
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);

        it = m_textCache.emplace(key, CachedText{ tex, w, h }).first;
    }

    const CachedText& cached = it->second;
    SDL_SetTextureAlphaMod(cached.texture, color.a);

    SDL_FRect dst = { center ? x - cached.w / 2.0f : x, y, cached.w, cached.h };
    SDL_RenderTexture(renderer, cached.texture, nullptr, &dst);
}

void UIRenderer::drawRoundedRect(SDL_FRect rect, float radius, SDL_Color color) const
{
    if (radius > rect.w / 2.0f) radius = rect.w / 2.0f;
    if (radius > rect.h / 2.0f) radius = rect.h / 2.0f;

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_FRect centerRect = { rect.x + radius, rect.y, rect.w - 2 * radius, rect.h };
    SDL_FRect leftRect = { rect.x, rect.y + radius, radius, rect.h - 2 * radius };
    SDL_FRect rightRect = { rect.x + rect.w - radius, rect.y + radius, radius, rect.h - 2 * radius };

    SDL_RenderFillRect(renderer, &centerRect);
    SDL_RenderFillRect(renderer, &leftRect);
    SDL_RenderFillRect(renderer, &rightRect);

    int r = static_cast<int>(radius);
    for (int dy = -r; dy <= r; dy++) {
        float fdy = static_cast<float>(dy);
        float fdx = std::sqrt(static_cast<float>(r * r - dy * dy));
        SDL_RenderLine(renderer, rect.x + radius - fdx, rect.y + radius + fdy, rect.x + radius, rect.y + radius + fdy);
        SDL_RenderLine(renderer, rect.x + rect.w - radius, rect.y + radius + fdy, rect.x + rect.w - radius + fdx, rect.y + radius + fdy);
        SDL_RenderLine(renderer, rect.x + radius - fdx, rect.y + rect.h - radius + fdy, rect.x + radius, rect.y + rect.h - radius + fdy);
        SDL_RenderLine(renderer, rect.x + rect.w - radius, rect.y + rect.h - radius + fdy, rect.x + rect.w - radius + fdx, rect.y + rect.h - radius + fdy);
    }
}

void UIRenderer::drawRoundedOutline(SDL_FRect rect, float radius, float thickness, SDL_Color color) const
{
    SDL_FRect outer = { rect.x - thickness, rect.y - thickness, rect.w + thickness * 2, rect.h + thickness * 2 };
    drawRoundedRect(outer, radius + thickness, color);
}

void UIRenderer::drawCircle(float cx, float cy, float radius, SDL_Color color) const
{
    drawRoundedRect({ cx - radius, cy - radius, radius * 2.0f, radius * 2.0f }, radius, color);
}

void UIRenderer::drawCircleOutline(float cx, float cy, float radius, float thickness, SDL_Color color) const
{
    drawRoundedOutline({ cx - radius, cy - radius, radius * 2.0f, radius * 2.0f }, radius, thickness, color);
}

std::string UIRenderer::getAssetPath(const std::string & relativePath)
{
    const char* base = SDL_GetBasePath();
    fs::path searchDir = base ? fs::path(base) : fs::current_path();

    for (int i = 0; i < 4; ++i) {
        fs::path candidate = searchDir / relativePath;
        if (fs::exists(candidate)) {
            return candidate.string();
        }
        if (searchDir.has_parent_path()) {
            searchDir = searchDir.parent_path();
        }
    }
    return relativePath;
}

void UIRenderer::reloadTexture(SDL_Renderer* renderer, const std::string& path, SDL_Texture*& tex)
{
    if (tex) { SDL_DestroyTexture(tex); tex = nullptr; }
    if (!path.empty() && fs::exists(path) && renderer) {
        tex = IMG_LoadTexture(renderer, path.c_str());
    }
}

