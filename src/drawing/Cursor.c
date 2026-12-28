#include "Cursor.h"

#include "../common/AbyssConfiguration.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/Platform.h"
#include "../common/ResourcePaths.h"
#include "../managers/InputManager.h"
#include "../util/PngImage.h"
#include "Screen.h"
#include "Sprite.h"

#ifdef ABYSS_MACOS
#include <CoreGraphics/CoreGraphics.h>
#endif

#define CURSOR_FRAME_NORMAL  0
#define CURSOR_FRAME_PRESSED 5
#define CURSOR_FRAME_HAND    6

#define ACTION_FRAME_IDENTIFY 0

struct Sprite  *cursor_sprite;
static Sprite  *action_sprite; // The cursors that wait for an item
enum CursorType cursor_sprite_type;
bool            cursor_visible;

static SDL_Cursor *blank_cursor;

static SDL_Texture *sharp_texture; // NULL if there is none
static int          sharp_size;    // Of a frame
static float        sharp_ink;     // Its width without the empty border

// The width of the first frame without its empty border
static float Cursor__MeasureInk(const uint8_t *pixels, int width, int size) {
    int left  = size;
    int right = 0;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            if (pixels[(((y * width) + x) * 4) + 3] > 0x40) {
                left  = SDL_min(left, x);
                right = SDL_max(right, x + 1);
            }
        }
    }
    return (float)SDL_max(right - left, 1);
}

static void Cursor__LoadSharp(void) {
    size_t   size   = 0;
    int      width  = 0;
    int      height = 0;
    uint8_t *data   = FileManager_FileExists(SHARP_CURSOR) ? FileManager_ReadFile(SHARP_CURSOR, &size) : NULL;
    uint8_t *pixels = PngImage_Decode(data, size, &width, &height);
    free(data);
    if (pixels == NULL || width < height) {
        free(pixels);
        return;
    }
    // Only the first frame is needed
    sharp_size = height;
    sharp_ink  = Cursor__MeasureInk(pixels, width, height);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    sharp_texture = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, height, height);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, AbyssConfiguration_GetScaleQuality());
    if (sharp_texture == NULL) {
        LOG_WARN("The sharp cursor cannot be used: %s", SDL_GetError());
    } else {
        SDL_UpdateTexture(sharp_texture, NULL, pixels, width * 4);
        SDL_SetTextureBlendMode(sharp_texture, SDL_BLENDMODE_BLEND);
    }
    free(pixels);
}

void Cursor_CreateSingleton(void) {
    cursor_sprite  = Sprite_Create(CURSOR_DEFAULT, PALETTE_UNITS);
    action_sprite  = Sprite_Create(CURSOR_ACTIONS, PALETTE_UNITS);
    cursor_visible = true;
    Cursor_SetType(CURSOR_STANDARD);

    Sprite_SetBlendMode(cursor_sprite, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(action_sprite, SDL_BLENDMODE_BLEND);
    Cursor__LoadSharp();
}

void Cursor_Destroy(void) {
    Sprite_Destroy(&cursor_sprite);
    Sprite_Destroy(&action_sprite);
    if (sharp_texture != NULL) {
        SDL_DestroyTexture(sharp_texture);
        sharp_texture = NULL;
    }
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

static bool Cursor__IsMouseInWindow(void) {
#ifdef ABYSS_IOS
    return false; // Fingers hide enough
#else
    return SDL_GetMouseFocus() == sdl_window;
#endif
}

void Cursor_Update(void) {
#ifdef ABYSS_MACOS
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

    if (cursor_sprite_type == CURSOR_IDENTIFY) {
        int width;
        int height;
        Sprite_GetFrameSize(action_sprite, ACTION_FRAME_IDENTIFY, &width, &height);
        Sprite_Draw(action_sprite, ACTION_FRAME_IDENTIFY, mouse_x,
                    mouse_y + height); // Its tip is the upper left corner
        return;
    }
    if (sharp_texture != NULL && Screen_GetScale() > 1) {
        int width;
        int height;
        Sprite_GetFrameSize(cursor_sprite, cursor_sprite_type, &width, &height);
        const float     size = (float)sharp_size * (float)width / sharp_ink;
        const SDL_FRect area = {(float)mouse_x, (float)mouse_y, size, size};
        Screen_DrawSharp(sharp_texture, NULL, &area);
        return;
    }
    Sprite_Draw(cursor_sprite, cursor_sprite_type, mouse_x, mouse_y + 2);
}

void Cursor_SetType(enum CursorType cursor_type) { cursor_sprite_type = cursor_type; }

void Cursor_SetVisible(bool visible) { cursor_visible = visible; }
