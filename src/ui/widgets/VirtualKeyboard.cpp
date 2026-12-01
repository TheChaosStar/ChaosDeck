#include "VirtualKeyboard.h"
#include <cctype>

std::vector<std::string> VirtualKeyboard::getCurrentRows() const
{
	if (m_uppercase) {
		return {
			"1234567890",
			"AZERTYUIOP",
			"QSDFGHJKLM",
			"^WXCVBN.<X"
		};
	}

	return {
		"1234567890",
		"azertyuiop",
		"qsdfghjklm",
		"^wxcvbn.<X"
	};
}

void VirtualKeyboard::open(std::string* target, const std::string& title, size_t maxLen, std::function<void()> onChange)
{
	m_targetBuffer = target;
	m_title = title;
	m_maxLength = maxLen;
	m_onTextChanged = onChange;
	m_row = 1;
	m_col = 0;
	m_active = true;
}

void VirtualKeyboard::close()
{
	m_active = false;
	m_targetBuffer = nullptr;
	m_onTextChanged = nullptr;
}

void VirtualKeyboard::moveUp()
{
	if (!m_active) return;
	if (m_row > 0) m_row--;
}

void VirtualKeyboard::moveDown()
{
	if (!m_active) return;
	auto rows = getCurrentRows();
	if (m_row < static_cast<int>(rows.size()) - 1) {
		m_row++;
		if (m_col >= static_cast<int>(rows[m_row].size())) {
			m_col = static_cast<int>(rows[m_row].size()) - 1;
		}
	}
}

void VirtualKeyboard::moveLeft()
{
	if (!m_active) return;
	if (m_col > 0) m_col--;
}

void VirtualKeyboard::moveRight()
{
	if (!m_active) return;
	auto rows = getCurrentRows();
	if (m_col < static_cast<int>(rows[m_row].size()) - 1) m_col++;
}

void VirtualKeyboard::pressSelectedKey()
{
	if (!m_active || !m_targetBuffer) return;

	auto rows = getCurrentRows();
	char key = rows[m_row][m_col];

	if (key == '^') {
		m_uppercase = !m_uppercase;
	}
	else if (key == '<') {
		if (!m_targetBuffer->empty()) {
			m_targetBuffer->pop_back();
			if (m_onTextChanged) m_onTextChanged();
		}
	}
	else if (key == 'X') {
		close();
	}
	else {
		if (m_targetBuffer->size() < m_maxLength) {
			m_targetBuffer->push_back(key);
			if (m_onTextChanged) m_onTextChanged();
		}
	}
}

void VirtualKeyboard::render(const UIRenderer& gfx, float centerX, float topY) const
{
	if (!m_active) return;

	auto rows = getCurrentRows();
	float boxW = 560.0f, boxH = 250.0f;
	float startX = centerX - boxW / 2.0f;

	gfx.drawRoundedRect({ startX, topY, boxW, boxH }, 16.0f, { 16, 19, 27, 248 });
	gfx.drawRoundedOutline({ startX, topY, boxW, boxH }, 16.0f, 2.0f, { 56, 189, 248, 255 });

	gfx.drawText(gfx.fontSmall, m_title, centerX, topY + 12.0f, { 160, 175, 195, 255 }, true);

	float keyW = 46.0f, keyH = 42.0f, gap = 6.0f;
	float keysStartY = topY + 42.0f;

	for (int r = 0; r < static_cast<int>(rows.size()); ++r) {
		float rowWidth = static_cast<float>(rows[r].size()) * (keyW + gap) - gap;
		float rowStartX = centerX - rowWidth / 2.0f;
		float y = keysStartY + static_cast<float>(r) * (keyH + gap);

		for (int c = 0; c < static_cast<int>(rows[r].size()); ++c) {
			float x = rowStartX + static_cast<float>(c) * (keyW + gap);
			bool sel = (r == m_row && c == m_col);

			char ch = rows[r][c];
			SDL_Color bg = { 30, 35, 46, 255 };
			SDL_Color fg = { 240, 244, 250, 255 };

			if (ch == 'X') bg = { 20, 83, 45, 255 };
			else if (ch == '<') bg = { 127, 29, 29, 255 };
			else if (ch == '^' && m_uppercase) bg = { 30, 64, 175, 255 };

			if (sel) {
				bg = { 56, 189, 248, 255 };
				fg = { 13, 15, 20, 255 };
			}

			gfx.drawRoundedRect({ x, y, keyW, keyH }, 8.0f, bg);

			std::string label;
			if (ch == '^') label = "MAJ";
			else if (ch == '<') label = "DEL";
			else if (ch == 'X') label = "OK";
			else label = std::string(1, ch);

			gfx.drawText(gfx.fontSmall, label, x + keyW / 2.0f, y + 12.0f, fg, true);
		}
	}
}
