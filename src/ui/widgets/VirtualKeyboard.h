#pragma once
#include "../UIRenderer.h"
#include <string>
#include <vector>
#include <functional>

class VirtualKeyboard {
private:
	bool m_active = false;
	bool m_uppercase = false;
	int m_row = 1;
	int m_col = 0;

	std::string* m_targetBuffer = nullptr;
	size_t m_maxLength = 24;
	std::string m_title = "Saisie de texte";
	std::function<void()> m_onTextChanged = nullptr;

	std::vector<std::string> getCurrentRows() const;

public:
	void open(std::string* target, const std::string& title = "Saisie", size_t maxLen = 24, std::function<void()> onChange = nullptr);
	void close();
	bool isActive() const { return m_active; }

	void moveUp();
	void moveDown();
	void moveLeft();
	void moveRight();

	void pressSelectedKey();

	void render(const UIRenderer& gfx, float centerX = 640.0f, float topY = 405.0f) const;

};