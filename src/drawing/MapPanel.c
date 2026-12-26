#include "MapPanel.h"
#include "../common/AbyssConfiguration.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../types/DS1.h"
#include "../types/DT1.h"
#include "../types/Palette.h"
#include "Label.h"
#include "Sprite.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_render.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define CELL_SIZE   8 // One tile on the map, in screen pixels
#define SEEN_RADIUS 7 // Tiles around the hero that get revealed
#define FRAME_HERO  12
#define FRAME_WARP  13

struct MapPanel {
    int     x;
    int     y;
    int     width;
    int     height;
    bool    open;
    Sprite *background;
    Label  *title;
    // One byte per tile: bit 0 = seen, bit 1 = warp mark is here
    uint8_t  *seen;
    int       map_width;
    int       map_height;
    int       start_x; // Tile of the panel center
    int       start_y;
    PathPoint warp; // Subtile where the way out is
    bool      have_warp;
};

static MapPanel *the_map_panel;

// One of these per palette until the panel is freed
typedef struct MapSprite {
    const char       *palette_name;
    Sprite           *sprite;
    struct MapSprite *next;
} MapSprite;

static MapSprite *map_sprites;

// The player's colour comes from the palette name: "units" is the classic automap look
static const char *MapPanel__PaletteName(const char *palette_name) { return palette_name; }

static Sprite *MapPanel__GetSprite(MapPanel *panel, const char *path, const char *palette_name) {
    for (MapSprite *s = map_sprites; s != NULL; s = s->next) {
        if (strcmp(s->palette_name, palette_name) == 0) {
            return s->sprite;
        }
    }
    Sprite *sprite = Sprite_Create(path, palette_name);
    if (sprite == NULL) {
        LOG_WARN("The automap sprite '%s' was not found", path);
    } else {
        MapSprite *s = calloc(1, sizeof(MapSprite));
        FAIL_IF_NULL(s);
        s->palette_name = palette_name;
        s->sprite       = sprite;
        s->next         = map_sprites;
        map_sprites     = s;
    }
    return sprite;
}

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

static void MapPanel__RevealAround(MapPanel *panel, const LevelMap *map, int center_tx, int center_ty) {
    for (int ty = center_ty - SEEN_RADIUS; ty <= center_ty + SEEN_RADIUS; ty++) {
        for (int tx = center_tx - SEEN_RADIUS; tx <= center_tx + SEEN_RADIUS; tx++) {
            MapPanel__SetSeen(panel, tx, ty);
        }
    }
}

MapPanel *MapPanel_Create(int x, int y, int width, int height, const char *palette_name) {
    MapPanel *result = calloc(1, sizeof(MapPanel));
    FAIL_IF_NULL(result);
    result->x      = x;
    result->y      = y;
    result->width  = width;
    result->height = height;
    result->open   = false;
    result->title  = Label_Create(FONTS_FONT16, palette_name);
    Label_SetAlignment(result->title, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetColor(result->title, 0xC8, 0xB0, 0x70, 0xFF);
    Label_SetText(result->title, "Automap");
    result->background = MapPanel__GetSprite(result, "/data/global/ui/MENU/automapbackground.dc6", palette_name);
    result->have_warp  = false;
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
    MapPanel__RevealAround(panel, map, tx, ty);
    panel->start_x = tx;
    panel->start_y = ty;

    panel->have_warp = false;
    if (LevelMap_GetLevelId(map) == LEVEL_ID_DEN_OF_EVIL) {
        panel->warp      = LevelMap_GetWarp(map);
        panel->have_warp = true;
    }
}

void MapPanel_Draw(MapPanel *panel, const LevelMap *map) {
    if (!panel->open || panel->seen == NULL) {
        return;
    }
    // Fits into half the screen so it never covers the whole picture
    const int scale = 1;
    const int pw    = panel->width * scale;
    const int ph    = panel->height * scale;
    const int cx    = panel->x + (panel->width / 2);
    const int cy    = panel->y + (panel->height / 2);

    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xC0);
    SDL_Rect back = {panel->x, panel->y, pw, ph};
    SDL_RenderFillRect(sdl_renderer, &back);
    SDL_SetRenderDrawColor(sdl_renderer, 0xC8, 0xB0, 0x70, 0xFF);
    SDL_RenderDrawRect(sdl_renderer, &back);
    Label_Draw(panel->title, cx, panel->y + 4);

    for (int ty = 0; ty < LevelMap_GetHeight(map); ty++) {
        for (int tx = 0; tx < LevelMap_GetWidth(map); tx++) {
            if (!MapPanel__TileSeen(panel, tx, ty)) {
                continue;
            }
            const int mx   = cx + (tx - panel->start_x) * CELL_SIZE;
            const int my   = cy + (ty - panel->start_y) * CELL_SIZE;
            SDL_Rect  rect = {mx, my, CELL_SIZE, CELL_SIZE};
            SDL_SetRenderDrawColor(sdl_renderer, 0x20, 0x20, 0x40, 0xFF);
            SDL_RenderFillRect(sdl_renderer, &rect);
        }
    }

    if (panel->have_warp) {
        const int wx = cx + ((panel->warp.x / SUBTILES_PER_TILE) - panel->start_x) * CELL_SIZE;
        const int wy = cy + ((panel->warp.y / SUBTILES_PER_TILE) - panel->start_y) * CELL_SIZE;
        SDL_SetRenderDrawColor(sdl_renderer, 0xC0, 0xC0, 0x00, 0xFF);
        SDL_Rect warp = {wx, wy, CELL_SIZE, CELL_SIZE};
        SDL_RenderDrawRect(sdl_renderer, &warp);
    }

    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
}
