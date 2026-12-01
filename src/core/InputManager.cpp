#include "InputManager.h"

InputManager::~InputManager() { shutdown(); }

void InputManager::shutdown()
{
    if (m_gamepad) {
        SDL_CloseGamepad(m_gamepad);
        m_gamepad = nullptr;
    }
}

InputState InputManager::pollEvents()
{
    InputState state;
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) state.quit = true;

        if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
            if (!m_gamepad) {
                m_gamepad = SDL_OpenGamepad(e.gdevice.which);
            }
        }
        if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
            if (m_gamepad && e.gdevice.which == SDL_GetGamepadID(m_gamepad)) {
                SDL_CloseGamepad(m_gamepad);
                m_gamepad = nullptr;
            }
        }

        if (e.type == SDL_EVENT_TEXT_INPUT && e.text.text) {
            state.textInput += e.text.text;
        }

        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
            switch (e.key.key) {
            case SDLK_UP:        state.up = true; break;
            case SDLK_DOWN:      state.down = true; break;
            case SDLK_LEFT:      state.left = true; break;
            case SDLK_RIGHT:     state.right = true; break;
            case SDLK_RETURN:    state.select = true; break;
            case SDLK_ESCAPE:    state.back = true; break;
            case SDLK_BACKSPACE: state.backspace = true; break;
            case SDLK_TAB:       state.toggleKeyboard = true; break;
            case SDLK_PAGEUP:   state.tabLeft = true; break;
            case SDLK_PAGEDOWN: state.tabRight = true; break;
            case SDLK_HOME:
            case SDLK_F12:  state.homeButton = true; break;
            }
        }

        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
            switch (e.gbutton.button) {
            case SDL_GAMEPAD_BUTTON_DPAD_UP:    state.up = true; break;
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN:  state.down = true; break;
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:  state.left = true; break;
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: state.right = true; break;
            case SDL_GAMEPAD_BUTTON_SOUTH:      state.select = true; break;
            case SDL_GAMEPAD_BUTTON_EAST:       state.back = true; break;
            case SDL_GAMEPAD_BUTTON_NORTH:      state.toggleKeyboard = true; break;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:  state.tabLeft = true; break;
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: state.tabRight = true; break;
            case SDL_GAMEPAD_BUTTON_GUIDE: state.homeButton = true; break;
            }
        }
    }
    return state;
}
