#include "MapPanel.h"
#include "../common/AutoMap.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "Draw.h"
#include "Label.h"
#include "Screen.h"
#include "Sprite.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MAPS     160 // One for each level
#define BLOCK_SIZE   8   // Tiles. Whole blocks of the map are revealed
#define HALF_WIDTH   8   // Of a tile on the automap
#define HALF_HEIGHT  4
#define IMAGE_HEIGHT 32
#define VIEW_HEIGHT  600
#define MARK_X       5 // Size of the crosses
#define MARK_Y       3

typedef struct SeenMap {
    const LevelMap *map;    // NULL if this one is not used
    int16_t        *images; // LEVEL_MAP_MAX_TILES entries per tile
    bool           *seen;   // One entry per tile
} SeenMap;

struct MapPanel {
    SeenMap  maps[MAX_MAPS];
    AutoMap *rules;
    Sprite  *sprite;
    Label   *label;
    bool     open;
    double   hero_x; // Subtiles
    double   hero_y;
};

MapPanel *MapPanel_Create(const char *palette_name) {
    MapPanel *result = calloc(1, sizeof(MapPanel));
    FAIL_IF_NULL(result);
    size_t     size;
    uint8_t   *data  = FileManager_ReadFile(TABLE_AUTO_MAP, &size);
    DataTable *table = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(table);
    result->rules = AutoMap_Create(table);
    FAIL_IF_NULL(result->rules);
    result->sprite = Sprite_Create(AUTO_MAP_IMAGES, palette_name);
    result->label  = Label_Create(FONTS_FONTFORMAL10, PALETTE_UNITS);
    Sprite_SetBlendMode(result->sprite, SDL_BLENDMODE_BLEND);
    Label_SetAlignment(result->label, LABEL_ALIGN_CENTER, LABEL_ALIGN_END);
    Label_SetColor(result->label, 0xD0, 0xA8, 0x60, 0xFF);
    DataTable_Destroy(&table);
    free(data);
    return result;
}

void MapPanel_Destroy(MapPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    MapPanel *old = *panel;
    for (int i = 0; i < MAX_MAPS; i++) {
        free(old->maps[i].images);
        free(old->maps[i].seen);
    }
    AutoMap_Destroy(&old->rules);
    Sprite_Destroy(&old->sprite);
    Label_Destroy(&old->label);
    free(old);
    *panel = NULL;
}

void MapPanel_Toggle(MapPanel *panel) { panel->open = !panel->open; }

bool MapPanel_IsOpen(const MapPanel *panel) { return panel->open; }

static const char *MapPanel__GetKind(const LevelMap *map, int level_id) {
    if (LevelMap_IsTown(map, level_id)) {
        return "1 Town";
    }
    if (level_id == LEVEL_ID_TRISTRAM) {
        return "1 Tristram";
    }
    if (LevelMap_IsCrypt(map)) {
        return "1 Crypt";
    }
    return LevelMap_IsCave(map) ? "1 Cave" : "1 Wilderness";
}

static int MapPanel__GetLevel(const LevelMap *map, int tile_x, int tile_y) {
    return LevelMap_GetLevelAt(map, tile_x * SUBTILES_PER_TILE, tile_y * SUBTILES_PER_TILE);
}

// Looks up the images of all tiles once
static void MapPanel__LoadMap(const MapPanel *panel, SeenMap *seen, const LevelMap *map) {
    const int    width  = LevelMap_GetWidth(map);
    const int    height = LevelMap_GetHeight(map);
    const size_t count  = (size_t)width * (size_t)height;
    const int    last   = (int)Sprite_GetFrameCount(panel->sprite);
    seen->map           = map;
    seen->seen          = calloc(count, sizeof(bool));
    seen->images        = malloc(count * LEVEL_MAP_MAX_TILES * sizeof(int16_t));
    FAIL_IF_NULL(seen->seen);
    FAIL_IF_NULL(seen->images);
    for (int i = 0; i < (int)count; i++) {
        TileId      tiles[LEVEL_MAP_MAX_TILES];
        const int   x     = i % width;
        const int   y     = i / width;
        const char *kind  = MapPanel__GetKind(map, MapPanel__GetLevel(map, x, y));
        const int   found = LevelMap_GetTiles(map, x, y, tiles);
        for (int k = 0; k < LEVEL_MAP_MAX_TILES; k++) {
            const int image = k < found ? AutoMap_Find(panel->rules, kind, tiles[k].orientation, tiles[k].main_index,
                                                       tiles[k].sub_index, ((uint32_t)x * 7) + ((uint32_t)y * 13))
                                        : AUTO_MAP_NOTHING;
            seen->images[(i * LEVEL_MAP_MAX_TILES) + k] = (int16_t)(image < last ? image : AUTO_MAP_NOTHING);
        }
    }
}

static const SeenMap *MapPanel__FindMap(const MapPanel *panel, const LevelMap *map) {
    for (int i = 0; i < MAX_MAPS; i++) {
        if (panel->maps[i].map == map) {
            return &panel->maps[i];
        }
    }
    return NULL;
}

void MapPanel_Update(MapPanel *panel, const LevelMap *map, double hero_x, double hero_y) {
    const int width  = LevelMap_GetWidth(map);
    const int height = LevelMap_GetHeight(map);
    const int tile_x = (int)floor(hero_x / SUBTILES_PER_TILE);
    const int tile_y = (int)floor(hero_y / SUBTILES_PER_TILE);
    SeenMap  *seen   = NULL;
    for (int i = 0; i < MAX_MAPS && seen == NULL; i++) {
        if (panel->maps[i].map == map || panel->maps[i].map == NULL) {
            seen = &panel->maps[i];
        }
    }
    if (seen == NULL) {
        return;
    }
    const bool fresh = seen->map == NULL;
    const bool moved = tile_x != (int)floor(panel->hero_x / SUBTILES_PER_TILE) ||
                       tile_y != (int)floor(panel->hero_y / SUBTILES_PER_TILE);
    panel->hero_x = hero_x;
    panel->hero_y = hero_y;
    if (fresh) {
        MapPanel__LoadMap(panel, seen, map);
    } else if (!moved) {
        return;
    }
    const bool in_town = LevelMap_IsTown(map, MapPanel__GetLevel(map, tile_x, tile_y));
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const bool close = abs((x / BLOCK_SIZE) - (tile_x / BLOCK_SIZE)) <= 1 &&
                               abs((y / BLOCK_SIZE) - (tile_y / BLOCK_SIZE)) <= 1;
            seen->seen[(y * width) + x] |=
                close || (in_town && fresh && LevelMap_IsTown(map, MapPanel__GetLevel(map, x, y)));
        }
    }
}

bool MapPanel_HasSeen(const MapPanel *panel, const LevelMap *map, PathPoint subtile) {
    const SeenMap *seen = MapPanel__FindMap(panel, map);
    const int      x    = subtile.x / SUBTILES_PER_TILE;
    const int      y    = subtile.y / SUBTILES_PER_TILE;
    return seen != NULL && x >= 0 && y >= 0 && x < LevelMap_GetWidth(map) && y < LevelMap_GetHeight(map) &&
           seen->seen[(y * LevelMap_GetWidth(map)) + x];
}

// The upper corner of a subtile on the screen
static SDL_Point MapPanel__GetPosition(const MapPanel *panel, double x, double y, int center_x, int center_y) {
    const double left = (x - panel->hero_x) / SUBTILES_PER_TILE;
    const double top  = (y - panel->hero_y) / SUBTILES_PER_TILE;
    return (SDL_Point){center_x + (int)lround((left - top) * HALF_WIDTH),
                       center_y + (int)lround((left + top) * HALF_HEIGHT)};
}

static void MapPanel__DrawCross(SDL_Point center, SDL_Color color) {
    center.x += Draw_GetOffset();
    SDL_SetRenderDrawColor(sdl_renderer, color.r, color.g, color.b, color.a);
    for (int i = 0; i < 2; i++) {
        SDL_RenderLine(sdl_renderer, center.x - MARK_X, center.y - MARK_Y + i, center.x + MARK_X,
                       center.y + MARK_Y + i);
        SDL_RenderLine(sdl_renderer, center.x - MARK_X, center.y + MARK_Y + i, center.x + MARK_X,
                       center.y - MARK_Y + i);
    }
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

void MapPanel_Draw(const MapPanel *panel, const LevelMap *map, int center_x, int center_y, const MapMark *marks,
                   int mark_count) {
    const SeenMap *seen = MapPanel__FindMap(panel, map);
    if (!panel->open || seen == NULL) {
        return;
    }
    const int width  = LevelMap_GetWidth(map);
    const int height = LevelMap_GetHeight(map);
    const int right  = SCREEN_GAME_WIDTH + Screen_GetMargin();
    // From back to front
    for (int row = 0; row <= width + height - 2; row++) {
        for (int x = SDL_max(0, row - height + 1); x <= SDL_min(row, width - 1); x++) {
            const int index = ((row - x) * width) + x;
            if (!seen->seen[index]) {
                continue;
            }
            const SDL_Point corner =
                MapPanel__GetPosition(panel, x * SUBTILES_PER_TILE, (row - x) * SUBTILES_PER_TILE, center_x, center_y);
            const int left = corner.x - HALF_WIDTH;
            const int top  = corner.y + (2 * HALF_HEIGHT) - IMAGE_HEIGHT;
            if (left <= -Screen_GetMargin() - (2 * HALF_WIDTH) || left >= right || top <= -IMAGE_HEIGHT ||
                top >= VIEW_HEIGHT) {
                continue;
            }
            for (int i = 0; i < LEVEL_MAP_MAX_TILES; i++) {
                const int image = seen->images[(index * LEVEL_MAP_MAX_TILES) + i];
                if (image != AUTO_MAP_NOTHING) {
                    Sprite_DrawMulti(panel->sprite, (uint32_t)image, left, top, 1, 1);
                }
            }
        }
    }
    for (int i = 0; i < mark_count; i++) {
        const int x = (int)floor(marks[i].x / SUBTILES_PER_TILE);
        const int y = (int)floor(marks[i].y / SUBTILES_PER_TILE);
        if (x < 0 || y < 0 || x >= width || y >= height || !seen->seen[(y * width) + x]) {
            continue;
        }
        const SDL_Point position = MapPanel__GetPosition(panel, marks[i].x, marks[i].y, center_x, center_y);
        if (marks[i].name == NULL) {
            MapPanel__DrawCross(position, (SDL_Color){0x40, 0xE0, 0x40, 0xFF});
            continue;
        }
        MapPanel__DrawCross(position, (SDL_Color){0xFF, 0xFF, 0xFF, 0xFF});
        Label_SetText(panel->label, marks[i].name);
        Label_Draw(panel->label, position.x, position.y - MARK_Y - 2);
    }
    MapPanel__DrawCross((SDL_Point){center_x, center_y}, (SDL_Color){0x50, 0x90, 0xFF, 0xFF});
}
