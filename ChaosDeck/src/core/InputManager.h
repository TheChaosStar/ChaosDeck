#pragma once
#include <SDL3/SDL.h>
#include <string>

struct InputState {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool select = false;
    bool back = false;
    bool backspace = false;
    bool toggleKeyboard = false;
    bool tabLeft = false;
    bool tabRight = false;
    bool quit = false;
    bool homeButton = false;
    std::string textInput = "";
};

class InputManager {
private:
	SDL_Gamepad* m_gamepad = nullptr;

public:
	~InputManager();
	void shutdown();
	InputState pollEvents();
};