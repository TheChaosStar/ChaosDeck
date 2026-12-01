#pragma once
#include "../UIRenderer.h"
#include "../widgets/VirtualKeyboard.h"
#include "../widgets/ButtonHintWidget.h"
#include "../../system/CoreDownloader.h"
#include "../../core/InputManager.h"
#include "../../models/AppTheme.h"
#include <string>
#include <vector>

enum class SettingsTab { DISPLAY, AUDIO, NETWORK, CORES, SYSTEM, COUNT };

struct SettingsCategory {
	SettingsTab tab;
	std::string label;
	std::string iconRelPath;
	SDL_Texture* texture = nullptr;
};

class SettingsScreen {
private:
	int m_activeTab = 0;
	bool m_inContentPanel = false;
	int m_optionIndex = 0;

	int m_brightness = 100;
	int m_volume = 80;
	bool m_showFps = false;

	int m_coreSelectedIndex = 0;
	int m_coreScrollOffset = 0;
	bool m_coreSearchFocused = false;
	std::string m_coreSearchQuery = "";
	std::string m_coreStatusMessage = "";
	VirtualKeyboard m_keyboard;

	std::vector<SettingsCategory> m_categories;

	std::vector<int> getFilteredCoreIndices(const std::vector<CoreItem>& cores) const;
	void renderSidebar(const UIRenderer& gfx, const AppTheme& theme) const;
	void renderDisplayTab(const UIRenderer& gfx, const AppTheme& theme) const;
	void renderAudioTab(const UIRenderer& gfx, const AppTheme& theme) const;
	void renderNetworkTab(const UIRenderer& gfx, const AppTheme& theme) const;
	void renderCoresTab(const UIRenderer& gfx, const AppTheme& theme, const std::vector<CoreItem>& cores) const;
	void renderSystemTab(const UIRenderer& gfx, const AppTheme& theme) const;

public:
	void init(SDL_Renderer* renderer);
	void shutdown();
	void refreshSystemValues();

	bool handleInput(const InputState& input, CoreDownloader& downloader, const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint);
	void render(const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint, const std::vector<CoreItem>& cores) const;
};