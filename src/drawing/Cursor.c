#include "Cursor.h"

#include "../common/Globals.h"
#include "../managers/InputManager.h"
#include "Sprite.h"
#ifdef __APPLE__
#include <CoreGraphics/CoreGraphics.h>
#endif

#define CURSOR_FRAME_NORMAL  0
#define CURSOR_FRAME_PRESSED 5
#define CURSOR_FRAME_HAND    6

struct Sprite  *cursor_sprite;
enum CursorType cursor_sprite_type;
bool            cursor_visible;

static SDL_Cursor *blank_cursor;

void Cursor_CreateSingleton(void) {
    cursor_sprite  = Sprite_Create(CURSOR_DEFAULT, PALETTE_UNITS);
    cursor_visible = true;
    Cursor_SetType(CURSOR_STANDARD);

    Sprite_SetBlendMode(cursor_sprite, SDL_BLENDMODE_BLEND);
}

void Cursor_Destroy(void) {
    Sprite_Destroy(&cursor_sprite);
    if (blank_cursor != NULL) {
        SDL_FreeCursor(blank_cursor);
        blank_cursor = NULL;
    }
}

void Cursor_HideSystemCursor(void) {
    // Even if the system shows the cursor against our will, there is nothing to see
    if (blank_cursor == NULL) {
        static const Uint8 empty[8] = {0};
        blank_cursor                = SDL_CreateCursor(empty, empty, 8, 8, 0, 0);
    }
    if (blank_cursor != NULL) {
        SDL_SetCursor(blank_cursor);
    }
    // SDL does nothing if it believes that the cursor is hidden already
    SDL_ShowCursor(SDL_ENABLE);
    SDL_ShowCursor(SDL_DISABLE);
}

static bool Cursor__IsMouseInWindow(void) { return SDL_GetMouseFocus() == sdl_window; }

void Cursor_Update(void) {
#ifdef __APPLE__
    // SDL only makes the cursor transparent, and the system may replace it at any time. So hide it for real, but only
    // while the mouse belongs to the game. Calls have to be balanced.
    static bool hidden = false;
    const bool  hide   = Cursor__IsMouseInWindow() && SDL_GetKeyboardFocus() == sdl_window;
    if (hide != hidden) {
        hidden = hide;
        hide ? CGDisplayHideCursor(kCGDirectMainDisplay) : CGDisplayShowCursor(kCGDirectMainDisplay);
    }
#endif
}

void Cursor_Draw(void) {
    // Outside of the window, for example on its title bar, the system shows its own cursor
    if (!cursor_visible || !Cursor__IsMouseInWindow()) {
        return;
    }
    int mouse_x;
    int mouse_y;
    InputManager_GetMousePosition(&mouse_x, &mouse_y);

    Sprite_Draw(cursor_sprite, cursor_sprite_type, mouse_x, mouse_y + 2);
}

void Cursor_SetType(enum CursorType cursor_type) { cursor_sprite_type = cursor_type; }

void Cursor_SetVisible(bool visible) { cursor_visible = visible; }
