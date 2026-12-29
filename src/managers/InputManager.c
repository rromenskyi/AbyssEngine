#include "InputManager.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Globals.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define MAX_TEXT_INPUT_LENGTH 100

typedef struct InputManager {
    int     mouse_x;
    int     mouse_y;
    bool    key_pressed[SDL_SCANCODE_COUNT];
    char    text_input[MAX_TEXT_INPUT_LENGTH + 1];
    uint8_t mouse_buttons;
    int     mouse_wheel;
    bool    typing; // Letters belong to a text
} InputManager;

InputManager *input_manager;

void InputManager_InitializeSingleton(void) {
    input_manager = malloc(sizeof(InputManager));
    memset(input_manager, 0, sizeof(InputManager));
}

void InputManager_DestroySingleton(void) {
    assert(input_manager != NULL);

    free(input_manager);
}

bool InputManager_ProcessSdlEvent(SDL_Event *sdl_event) {
    switch (sdl_event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        input_manager->mouse_x = (int)sdl_event->motion.x;
        input_manager->mouse_y = (int)sdl_event->motion.y;
        return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        input_manager->mouse_x        = (int)sdl_event->button.x;
        input_manager->mouse_y        = (int)sdl_event->button.y;
        input_manager->mouse_buttons |= SDL_BUTTON_MASK(sdl_event->button.button);
        return true;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        input_manager->mouse_x        = (int)sdl_event->button.x;
        input_manager->mouse_y        = (int)sdl_event->button.y;
        input_manager->mouse_buttons &= ~SDL_BUTTON_MASK(sdl_event->button.button);
        return true;
    case SDL_EVENT_MOUSE_WHEEL:
        input_manager->mouse_wheel += sdl_event->wheel.integer_y;
        return true;
    case SDL_EVENT_KEY_DOWN:
        if (sdl_event->key.key == SDLK_RETURN &&
            (sdl_event->key.mod == SDL_KMOD_LALT || sdl_event->key.mod == SDL_KMOD_RALT)) {
            const bool is_fullscreen = AbyssConfiguration_GetFullScreen();
            SDL_SetWindowFullscreen(sdl_window, !is_fullscreen);
            AbyssConfiguration_SetFullScreen(!is_fullscreen);
        }
        // if in text input, handle backspace
        if (strlen(input_manager->text_input) > 0 && sdl_event->key.key == SDLK_BACKSPACE) {
            input_manager->text_input[strlen(input_manager->text_input) - 1] = '\0';
        }
        input_manager->key_pressed[sdl_event->key.scancode] = true;

        return true;
    case SDL_EVENT_KEY_UP:
        input_manager->key_pressed[sdl_event->key.scancode] = false;
        return true;
    case SDL_EVENT_TEXT_INPUT:
        if (strlen(input_manager->text_input) + strlen(sdl_event->text.text) < MAX_TEXT_INPUT_LENGTH) {
            strcat(input_manager->text_input, sdl_event->text.text);
        }
        return true;
    default:
        return false;
    }
}

void InputManager_StartTextInput(void) {
    memset(input_manager->text_input, 0, sizeof(input_manager->text_input));
    input_manager->typing = true;
    SDL_StartTextInput(sdl_window);
}

void InputManager_StopTextInput(void) {
    memset(input_manager->text_input, 0, sizeof(input_manager->text_input));
    input_manager->typing = false;
    SDL_StopTextInput(sdl_window);
}

bool InputManager_IsTextInputActive(void) { return SDL_TextInputActive(sdl_window); }

const char *InputManager_GetTextInput(void) { return input_manager->text_input; }

void InputManager_SetTextInput(const char *text) {
    snprintf(input_manager->text_input, sizeof(input_manager->text_input), "%s", text);
}

bool InputManager_IsKeyPressed(SDL_Scancode scancode) {
    // Everything that writes something must not do anything else at the same time
    const bool letter = (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_0) ||
                        (scancode >= SDL_SCANCODE_SPACE && scancode <= SDL_SCANCODE_SLASH);
    return input_manager->key_pressed[scancode] && !(letter && input_manager->typing);
}

void InputManager_GetMousePosition(int *mouse_x, int *mouse_y) {
    if (mouse_x != NULL) {
        *mouse_x = input_manager->mouse_x;
    }

    if (mouse_y != NULL) {
        *mouse_y = input_manager->mouse_y;
    }
}

void InputManager_GetMouseButtons(bool *left, bool *middle, bool *right) {
    if (left != NULL) {
        *left = (input_manager->mouse_buttons & SDL_BUTTON_LMASK) > 0;
    }

    if (middle != NULL) {
        *middle = (input_manager->mouse_buttons & SDL_BUTTON_MMASK) > 0;
    }

    if (right != NULL) {
        *right = (input_manager->mouse_buttons & SDL_BUTTON_RMASK) > 0;
    }
}

int InputManager_TakeMouseWheel(void) {
    const int result           = input_manager->mouse_wheel;
    input_manager->mouse_wheel = 0;
    return result;
}

void InputManager_ResetMouseButtons(void) {
    input_manager->mouse_buttons = 0;
    input_manager->mouse_wheel   = 0;
}
