#include "GameMenu.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../managers/InputManager.h"
#include "Draw.h"
#include "Screen.h"
#include "Sprite.h"
#include <SDL3/SDL.h>
#include <stdlib.h>

#define VIEW_WIDTH  800
#define VIEW_HEIGHT 600
#define ENTRY_COUNT 2
#define FIRST_Y     210 // Top of the first line
#define LINE_HEIGHT 80
#define MARK_GAP    10
#define MARK_PERIOD 60 // Milliseconds for each image
#define SHADE       0x80

static const struct {
    const char    *path;
    GameMenuChoice choice;
} entries[ENTRY_COUNT] = {
    {MENU_EXIT,   GAME_MENU_EXIT  },
    {MENU_RETURN, GAME_MENU_RETURN}
};

struct GameMenu {
    Sprite  *texts[ENTRY_COUNT];
    SDL_Rect bounds[ENTRY_COUNT];
    Sprite  *mark;
    int      mark_width; // Of the widest image, the others are centered by their offsets
    uint64_t time;
    int      selected;
    int      mouse_x; // The mouse only chooses when it moves, so that it does not fight with the keys
    int      mouse_y;
    bool     mouse_was_down;
    bool     keys_were_down;
    bool     open;
};

GameMenu *GameMenu_Create(const char *palette_name) {
    GameMenu *result = calloc(1, sizeof(GameMenu));
    FAIL_IF_NULL(result);
    result->mark = Sprite_Create(MENU_MARK, palette_name);
    Sprite_SetBlendMode(result->mark, SDL_BLENDMODE_BLEND);
    for (uint32_t frame = 0; frame < Sprite_GetFrameCount(result->mark); frame++) {
        int width;
        int height;
        Sprite_GetFrameSize(result->mark, frame, &width, &height);
        result->mark_width = SDL_max(result->mark_width, width);
    }
    for (int i = 0; i < ENTRY_COUNT; i++) {
        SDL_Rect *bounds = &result->bounds[i];
        result->texts[i] = Sprite_Create(entries[i].path, palette_name);
        Sprite_SetBlendMode(result->texts[i], SDL_BLENDMODE_BLEND);
        // Long texts consist of several images next to each other
        for (uint32_t frame = 0; frame < Sprite_GetFrameCount(result->texts[i]); frame++) {
            int width;
            int height;
            Sprite_GetFrameSize(result->texts[i], frame, &width, &height);
            bounds->w += width;
            bounds->h  = SDL_max(bounds->h, height);
        }
        bounds->x = (VIEW_WIDTH - bounds->w) / 2;
        bounds->y = FIRST_Y + (i * LINE_HEIGHT);
    }
    return result;
}

void GameMenu_Destroy(GameMenu **menu) {
    if (*menu == NULL) {
        return;
    }
    for (int i = 0; i < ENTRY_COUNT; i++) {
        Sprite_Destroy(&(*menu)->texts[i]);
    }
    Sprite_Destroy(&(*menu)->mark);
    free(*menu);
    *menu = NULL;
}

bool GameMenu_IsOpen(const GameMenu *menu) { return menu != NULL && menu->open; }

void GameMenu_SetOpen(GameMenu *menu, bool open) {
    if (menu != NULL) {
        menu->open           = open;
        menu->selected       = ENTRY_COUNT - 1; // Nobody leaves the game by accident
        menu->mouse_was_down = true;
        menu->keys_were_down = true;
        InputManager_GetMousePosition(&menu->mouse_x, &menu->mouse_y);
    }
}

GameMenuChoice GameMenu_Update(GameMenu *menu, uint64_t delta) {
    int  x;
    int  y;
    bool down;
    InputManager_GetMousePosition(&x, &y);
    InputManager_GetMouseButtons(&down, NULL, NULL);
    menu->time           += delta;
    const bool click      = down && !menu->mouse_was_down;
    menu->mouse_was_down  = down;

    const SDL_Point point   = {x, y};
    int             pointed = -1;
    for (int i = 0; i < ENTRY_COUNT; i++) {
        pointed = SDL_PointInRect(&point, &menu->bounds[i]) ? i : pointed;
    }
    if (pointed >= 0 && (click || x != menu->mouse_x || y != menu->mouse_y)) {
        menu->selected = pointed;
    }
    menu->mouse_x = x;
    menu->mouse_y = y;

    const bool up        = InputManager_IsKeyPressed(SDL_SCANCODE_UP);
    const bool lower     = InputManager_IsKeyPressed(SDL_SCANCODE_DOWN);
    const bool enter     = InputManager_IsKeyPressed(SDL_SCANCODE_RETURN);
    const bool pressed   = !menu->keys_were_down;
    menu->keys_were_down = up || lower || enter;
    if (pressed && (up || lower)) {
        menu->selected = (menu->selected + (lower ? 1 : ENTRY_COUNT - 1)) % ENTRY_COUNT;
    }
    if ((click && pointed >= 0) || (pressed && enter)) {
        return entries[menu->selected].choice;
    }
    return GAME_MENU_NOTHING;
}

void GameMenu_Draw(const GameMenu *menu) {
    if (!GameMenu_IsOpen(menu)) {
        return;
    }
    const SDL_Rect screen = {-Screen_GetMargin(), 0, VIEW_WIDTH + (2 * Screen_GetMargin()), VIEW_HEIGHT};
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, SHADE);
    Draw_Fill(&screen);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
    for (int i = 0; i < ENTRY_COUNT; i++) {
        const SDL_Rect *bounds = &menu->bounds[i];
        Sprite_DrawMulti(menu->texts[i], 0, bounds->x, bounds->y, (int)Sprite_GetFrameCount(menu->texts[i]), 1);
        if (i == menu->selected && Sprite_GetFrameCount(menu->mark) > 0) {
            const uint32_t count = Sprite_GetFrameCount(menu->mark);
            const uint32_t frame = (uint32_t)(menu->time / MARK_PERIOD % count);
            int            width;
            int            height;
            Sprite_GetFrameSize(menu->mark, frame, &width, &height);
            const int y = bounds->y + ((bounds->h + height) / 2); // Its lower edge
            Sprite_Draw(menu->mark, frame, bounds->x - menu->mark_width - MARK_GAP, y);
            Sprite_Draw(menu->mark, count - 1 - frame, bounds->x + bounds->w + MARK_GAP, y); // Turns the other way
        }
    }
}
