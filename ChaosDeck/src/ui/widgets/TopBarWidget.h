#pragma once
#include "../UIRenderer.h"
#include "../../models/UserProfile.h"
#include <string>

class TopBarWidget {
private:
	UserProfile m_profile;

	mutable Uint64 m_lastSysUpdate = 0;
	mutable std::string m_cachedTime = "--:--";
	mutable int m_cachedBattery = -1;
	mutable bool m_cachedWifi = false;

	void updateSystemCacheIfNeeded() const;

public:
	TopBarWidget();
	void init(SDL_Renderer* renderer);
	void shutdown();

	void setProfileName(const std::string& name) { m_profile.name = name; }
	UserProfile& getProfile() { return m_profile; }
	const UserProfile& getProfile() const { return m_profile; }

	void render(const UIRenderer& gfx, bool isFocused, float animTime) const;
};
