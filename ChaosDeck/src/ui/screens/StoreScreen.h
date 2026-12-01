#pragma once
#include "../UIRenderer.h"
#include "../widgets/VirtualKeyboard.h"
#include "../widgets/ButtonHintWidget.h"
#include "../../core/InputManager.h"
#include "../../models/AppTheme.h"
#include "../../models/StoreItem.h"
#include <string>
#include <vector>

class StoreScreen {
private:
	StoreCategory m_activeCategory = StoreCategory::ALL;
	int m_selectedIndex = 0;
	int m_scrollRow = 0;
	bool m_searchFocused = false;
	std::string m_searchQuery = "";
	std::string m_statusMessage = "";
	VirtualKeyboard m_keyboard;

	std::vector<StoreItem> m_catalog;

	std::vector<int> getFilteredIndices() const;
	void refreshInstalledStatus();
	void loadDemoCatalog();

public:
	void init();
	bool handleInput(const InputState& input, const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint);
	void render(const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint) const;
};