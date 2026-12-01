#pragma once
#include "../UIRenderer.h"
#include "../widgets/ButtonHintWidget.h"
#include "../../core/InputManager.h"
#include "../../models/AppTheme.h"
#include <string>
#include <vector>

enum class OverlayAction {
	NONE,
	RESUME,
	SAVE_STATE,
	LOAD_STATE,
	QUIT_GAME
};

class InGameOverlay {
private:
	int m_selectedIndex = 0;
	std::string m_statusMsg = "";

public:
	void reset() { m_selectedIndex = 0; m_statusMsg.clear(); }
	void setStatus(const std::string& msg) { m_statusMsg = msg; }

	OverlayAction handleInput(const InputState& input);
	void render(const UIRenderer& gfx, const AppTheme& theme, const ButtonHintWidget& buttonHint, const std::string& gameTitle) const;
};