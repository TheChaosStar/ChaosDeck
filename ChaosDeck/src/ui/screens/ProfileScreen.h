#pragma once
#include "../UIRenderer.h"
#include "../widgets/VirtualKeyboard.h"
#include "../widgets/ButtonHintWidget.h"
#include "../../models/UserProfile.h"
#include "../../core/InputManager.h"

class ProfileScreen {
private:
    VirtualKeyboard m_keyboard;
    int m_selectedRow = 0;

public:
    bool handleInput(const InputState& input, UserProfile& profile);
    void render(const UIRenderer& gfx, const ButtonHintWidget& buttonHint, const UserProfile& profile) const;
};