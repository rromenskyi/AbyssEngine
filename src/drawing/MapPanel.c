#include "MapPanel.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../types/DS1.h"
#include "Label.h"
#include "LevelMap.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define CELL_SIZE   6                      // One tile on the map, in screen pixels
#define SEEN_RADIUS 7                      // Tiles around the hero that get revealed
#define BLINK_MS    400                    // How fast the hero marker blinks
#define MAP_WIDTH   240                    // Panel width in screen pixels
#define MAP_HEIGHT  180                    // Panel height in screen pixels
#define MAP_X       (800 - MAP_WIDTH - 10) // Top right corner
#define MAP_Y       10

// One byte per tile: bit 0 = seen, bit 1 = warp mark is here
struct MapPanel {
    int       width;
    int       height;
    bool      open;
    Label    *title;
    uint8_t  *seen;
    int       map_width;
    int       map_height;
    int       start_x; // Tile at the center of the screen
    int       start_y;
    PathPoint warp; // Subtile where the way out is
    bool      have_warp;
    uint64_t  last_blink;
};

static uint32_t MapPanel__LastTicks = 0;

static bool MapPanel__TileSeen(const MapPanel *panel, int tx, int ty) {
    return tx >= 0 && ty >= 0 && tx < panel->map_width && ty < panel->map_height &&
           (panel->seen[(ty * panel->map_width) + tx] & 1U) != 0;
}

static void MapPanel__SetSeen(MapPanel *panel, int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= panel->map_width || ty >= panel->map_height) {
        return;
    }
    panel->seen[(ty * panel->map_width) + tx] |= 1U;
}

static void MapPanel__RevealAround(MapPanel *panel, int center_tx, int center_ty) {
    for (int ty = center_ty - SEEN_RADIUS; ty <= center_ty + SEEN_RADIUS; ty++) {
        for (int tx = center_tx - SEEN_RADIUS; tx <= center_tx + SEEN_RADIUS; tx++) {
            MapPanel__SetSeen(panel, tx, ty);
        }
    }
}

MapPanel *MapPanel_Create(const char *palette_name) {
    (void)palette_name;
    MapPanel *result = calloc(1, sizeof(MapPanel));
    FAIL_IF_NULL(result);
    result->width  = MAP_WIDTH;
    result->height = MAP_HEIGHT;
    result->open   = false;
    result->title  = Label_Create(FONTS_FONT16, "default");
    Label_SetAlignment(result->title, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetColor(result->title, 0xC8, 0xB0, 0x70, 0xFF);
    Label_SetText(result->title, "Automap");
    result->have_warp  = false;
    result->last_blink = SDL_GetTicks64();
    return result;
}

void MapPanel_Destroy(MapPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    MapPanel *old = *panel;
    Label_Destroy(&old->title);
    free(old->seen);
    free(old);
    *panel = NULL;
}

void MapPanel_Toggle(MapPanel *panel) { panel->open = !panel->open; }

bool MapPanel_IsOpen(const MapPanel *panel) { return panel->open; }

void MapPanel_Update(MapPanel *panel, const LevelMap *map, double hero_x, double hero_y) {
    const int tile_w = LevelMap_GetWidth(map) * SUBTILES_PER_TILE;
    const int tile_h = LevelMap_GetHeight(map) * SUBTILES_PER_TILE;
    if (panel->map_width != tile_w || panel->map_height != tile_h) {
        free(panel->seen);
        panel->map_width  = tile_w;
        panel->map_height = tile_h;
        panel->seen       = calloc((size_t)tile_w * tile_h, 1);
        if (panel->seen == NULL) {
            panel->map_width  = 0;
            panel->map_height = 0;
            return;
        }
    }
    int tx, ty;
    LevelMap_WorldToSubtile(hero_x, hero_y, (double *)&tx, (double *)&ty);
    tx = (int)floor(tx / SUBTILES_PER_TILE);
    ty = (int)floor(ty / SUBTILES_PER_TILE);
    MapPanel__RevealAround(panel, tx, ty);
    panel->start_x = tx;
    panel->start_y = ty;

    panel->have_warp = false;
    if (LevelMap_GetLevelId(map) == LEVEL_ID_DEN_OF_EVIL) {
        panel->warp      = LevelMap_GetWarp(map);
        panel->have_warp = true;
    }
}

static SDL_Color MapPanel__TileColor(uint8_t flags) {
    if ((flags & FLAG_BLOCK_WALK) != 0) {
        return (SDL_Color){0x60, 0x50, 0x40, 0xFF}; // Walls, trees, fences
    }
    if ((flags & FLAG_BLOCK_SHOTS) != 0) {
        return (SDL_Color){0x40, 0x60, 0x80, 0xFF}; // Water
    }
    return (SDL_Color){0x30, 0x30, 0x30, 0xFF}; // Floor
}

bool MapPanel_Draw(MapPanel *panel, const LevelMap *map) {
    if (!panel->open) {
        return false;
    }
    if (panel->seen == NULL) {
        panel->open = false;
        return false;
    }

    const int cx = MAP_X + panel->width / 2;
    const int cy = MAP_Y + panel->height / 2;

    // Panel background
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xC0);
    SDL_Rect back = {MAP_X, MAP_Y, panel->width, panel->height};
    SDL_RenderFillRect(sdl_renderer, &back);
    SDL_SetRenderDrawColor(sdl_renderer, 0xC8, 0xB0, 0x70, 0xFF);
    SDL_RenderDrawRect(sdl_renderer, &back);

    Label_Draw(panel->title, cx, MAP_Y + 6);

    const int map_tile_w = LevelMap_GetWidth(map);
    const int map_tile_h = LevelMap_GetHeight(map);
    const int visible_w  = panel->width / CELL_SIZE;
    const int visible_h  = panel->height / CELL_SIZE;
    const int start_tx   = panel->start_x - visible_w / 2;
    const int start_ty   = panel->start_y - visible_h / 2;

    for (int ty = 0; ty < visible_h; ty++) {
        const int map_ty = start_ty + ty;
        for (int tx = 0; tx < visible_w; tx++) {
            const int map_tx = start_tx + tx;
            if (!MapPanel__TileSeen(panel, map_tx, map_ty)) {
                continue;
            }
            const uint8_t   flags = LevelMap_GetTileFlags(map, map_tx, map_ty);
            const SDL_Color c     = MapPanel__TileColor(flags);
            SDL_SetRenderDrawColor(sdl_renderer, c.r, c.g, c.b, c.a);
            const int mx   = MAP_X + tx * CELL_SIZE;
            const int my   = MAP_Y + 20 + ty * CELL_SIZE;
            SDL_Rect  rect = {mx, my, CELL_SIZE, CELL_SIZE};
            SDL_RenderFillRect(sdl_renderer, &rect);
        }
    }

    if (panel->have_warp) {
        const int wx = MAP_X + (((panel->warp.x / SUBTILES_PER_TILE) - start_tx) * CELL_SIZE);
        const int wy = MAP_Y + 20 + (((panel->warp.y / SUBTILES_PER_TILE) - start_ty) * CELL_SIZE);
        SDL_SetRenderDrawColor(sdl_renderer, 0xC0, 0xC0, 0x00, 0xFF);
        SDL_Rect warp = {wx - 2, wy - 2, CELL_SIZE + 4, CELL_SIZE + 4};
        SDL_RenderDrawRect(sdl_renderer, &warp);
    }

    // Blinking hero in the center
    const uint64_t now = SDL_GetTicks64();
    if (now - panel->last_blink >= BLINK_MS) {
        panel->last_blink = now;
    }
    if (((now / BLINK_MS) % 2) == 0) {
        SDL_SetRenderDrawColor(sdl_renderer, 0xFF, 0xFF, 0xFF, 0xFF);
        SDL_Rect hero = {MAP_X + (visible_w / 2) * CELL_SIZE - 1, MAP_Y + 20 + (visible_h / 2) * CELL_SIZE - 1, 3, 3};
        SDL_RenderFillRect(sdl_renderer, &hero);
    }

    return true;
}
