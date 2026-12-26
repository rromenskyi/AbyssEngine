#include "LevelMap.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../types/DS1.h"
#include "../types/DT1.h"
#include "../types/DataTable.h"
#include "../types/Palette.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TILE_HALF_WIDTH  80
#define TILE_HALF_HEIGHT 40
#define TILE_HEIGHT      (TILE_HALF_HEIGHT * 2)
#define MAX_TILE_SETS    32
#define MAX_LAYOUTS      6
#define MAX_LAYERS       (DS1_MAX_WALLS * 2)
#define SHADOW_ALPHA     0x80
#define START_MAIN_INDEX 30
#define OBJECT_MARGIN    200 // How far the images of objects may reach to the side
#define FLAG_BLOCK_WALK  0x01
#define FLAG_BLOCK_HERO  0x08

enum Orientation {
    ORIENTATION_FLOOR             = 0,
    ORIENTATION_CORNER_LEFT       = 3,
    ORIENTATION_CORNER_RIGHT      = 4,
    ORIENTATION_SPECIAL_1         = 10,
    ORIENTATION_SPECIAL_2         = 11,
    ORIENTATION_STANDING          = 12, // Trees, pillars and the like
    ORIENTATION_SHADOW            = 13,
    ORIENTATION_ROOF              = 15,
    ORIENTATION_FIRST_LOWER_WALLS = 16
};

typedef struct MapTile {
    const DT1Tile *tile;
    SDL_Texture   *texture;
} MapTile;

// Tiles to draw, resolved once when the map is loaded. Unused entries are NULL.
typedef struct MapCell {
    MapTile *lower_walls[MAX_LAYERS];
    MapTile *floors[DS1_MAX_FLOORS];
    MapTile *shadow;
    MapTile *walls[MAX_LAYERS];
    MapTile *roofs[DS1_MAX_WALLS];
} MapCell;

struct LevelMap {
    char      *name;
    int        width;
    int        height;
    DT1       *tile_sets[MAX_TILE_SETS];
    MapTile   *tiles;
    size_t     tile_count;
    MapCell   *cells;
    uint8_t   *collision; // One entry per subtile, not zero if it is blocked
    PathPoint  start;
    DS1Object *objects;
    uint32_t   object_count;
    int        act;
    int        margin_x; // How far the images reach out of their cells
    int        margin_top;
    int        margin_bottom;
};

static DataTable *LevelMap__LoadTable(const char *path) {
    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(path, &size);
    DataTable *result = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result);
    free(data);
    return result;
}

// Empty cells of file columns hold a zero
static bool LevelMap__IsFile(const char *name) { return *name != '\0' && strcmp(name, "0") != 0; }

static uint32_t LevelMap__Hash(uint32_t value) {
    value ^= value >> 16;
    value *= 0x7FEB352DU;
    value ^= value >> 15;
    value *= 0x846CA68BU;
    return value ^ (value >> 16);
}

static bool LevelMap__LoadTileSets(LevelMap *map, const DataTable *types, int row, uint32_t mask) {
    for (int i = 0; i < MAX_TILE_SETS; i++) {
        char column[16];
        snprintf(column, sizeof(column), "File %d", i + 1);
        const char *file = DataTable_GetString(types, row, column);
        if ((mask & (1U << i)) == 0 || !LevelMap__IsFile(file)) {
            continue;
        }

        char path[512];
        snprintf(path, sizeof(path), TILES_PATH, file);
        size_t   size;
        uint8_t *data     = FileManager_ReadFile(path, &size);
        map->tile_sets[i] = DT1_Parse(data, size);
        free(data);
        if (map->tile_sets[i] == NULL) {
            LOG_ERROR("Invalid tile set '%s'", path);
            return false;
        }
        map->tile_count += map->tile_sets[i]->tile_count;
    }

    map->tiles = calloc(map->tile_count + 1, sizeof(MapTile));
    FAIL_IF_NULL(map->tiles);
    size_t index = 0;
    for (int i = 0; i < MAX_TILE_SETS; i++) {
        for (uint32_t t = 0; map->tile_sets[i] != NULL && t < map->tile_sets[i]->tile_count; t++) {
            map->tiles[index++].tile = &map->tile_sets[i]->tiles[t];
        }
    }
    return true;
}

static DS1 *LevelMap__LoadLayout(const DataTable *presets, int row, uint32_t seed) {
    const char *files[MAX_LAYOUTS];
    uint32_t    count = 0;
    for (int i = 0; i < MAX_LAYOUTS; i++) {
        char column[16];
        snprintf(column, sizeof(column), "File%d", i + 1);
        const char *file = DataTable_GetString(presets, row, column);
        if (LevelMap__IsFile(file)) {
            files[count++] = file;
        }
    }
    if (count == 0) {
        return NULL;
    }

    char path[512];
    snprintf(path, sizeof(path), TILES_PATH, files[LevelMap__Hash(seed) % count]);
    size_t   size;
    uint8_t *data   = FileManager_ReadFile(path, &size);
    DS1     *result = DS1_Parse(data, size);
    free(data);
    if (result == NULL) {
        LOG_ERROR("Invalid map '%s'", path);
    }
    return result;
}

static void LevelMap__CreateTexture(LevelMap *map, MapTile *map_tile, const Palette *palette) {
    const DT1Tile *tile = map_tile->tile;
    if (map_tile->texture != NULL || tile->width == 0) {
        return;
    }

    const size_t count  = (size_t)tile->width * tile->height;
    uint32_t    *pixels = malloc(count * sizeof(uint32_t));
    FAIL_IF_NULL(pixels);
    for (size_t i = 0; i < count; i++) {
        if (tile->pixels[i] == 0) {
            pixels[i] = 0;
        } else {
            pixels[i] = tile->orientation == ORIENTATION_SHADOW ? SHADOW_ALPHA : palette->entries[tile->pixels[i]];
        }
    }

    map_tile->texture = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC,
                                          (int)tile->width, (int)tile->height);
    if (map_tile->texture == NULL) {
        LOG_ERROR("Could not create a tile texture: %s", SDL_GetError());
    } else {
        SDL_UpdateTexture(map_tile->texture, NULL, pixels, (int)(tile->width * sizeof(uint32_t)));
        SDL_SetTextureBlendMode(map_tile->texture, SDL_BLENDMODE_BLEND);
    }
    free(pixels);

    const int left     = -tile->offset_x;
    const int right    = tile->offset_x + (int)tile->width - (TILE_HALF_WIDTH * 2);
    const int top      = tile->roof_height - tile->offset_y;
    const int bottom   = tile->offset_y + (int)tile->height;
    map->margin_x      = SDL_max(map->margin_x, SDL_max(left, right));
    map->margin_top    = SDL_max(map->margin_top, top);
    map->margin_bottom = SDL_max(map->margin_bottom, bottom);
}

// Several tiles may share the same indices, one of them is picked according to their rarity
static MapTile *LevelMap__FindTile(LevelMap *map, int orientation, const DS1Cell *cell, uint32_t random,
                                   const Palette *palette) {
    MapTile *first = NULL;
    uint32_t total = 0;
    for (int pass = 0; pass < 2; pass++) {
        uint32_t position = total > 0 ? random % total : 0;
        for (size_t i = 0; i < map->tile_count; i++) {
            const DT1Tile *tile = map->tiles[i].tile;
            if (tile->orientation != orientation || tile->main_index != cell->main_index ||
                tile->sub_index != cell->sub_index) {
                continue;
            }
            if (first == NULL) {
                first = &map->tiles[i];
            }
            // TODO: Animate tiles; until then always show the first one
            const uint32_t rarity = tile->animated || tile->rarity < 0 ? 0 : (uint32_t)tile->rarity & 0xFFFF;
            if (pass == 0) {
                total += rarity;
            } else if (position < rarity) {
                LevelMap__CreateTexture(map, &map->tiles[i], palette);
                return &map->tiles[i];
            } else {
                position -= rarity;
            }
        }
        if (total == 0) {
            break;
        }
    }

    if (first != NULL) {
        LevelMap__CreateTexture(map, first, palette);
    }
    return first;
}

static void LevelMap__AddCollision(LevelMap *map, int cell, const MapTile *map_tile) {
    if (map_tile == NULL) {
        return;
    }
    const int left = (cell % map->width) * SUBTILES_PER_TILE;
    const int top  = (cell / map->width) * SUBTILES_PER_TILE;
    for (int i = 0; i < DT1_SUBTILE_COUNT; i++) {
        if ((map_tile->tile->subtile_flags[i] & (FLAG_BLOCK_WALK | FLAG_BLOCK_HERO)) != 0) {
            // The rows are stored from the bottom up
            const int x = left + (i % SUBTILES_PER_TILE);
            const int y = top + SUBTILES_PER_TILE - 1 - (i / SUBTILES_PER_TILE);
            map->collision[(y * map->width * SUBTILES_PER_TILE) + x] = 1;
        }
    }
}

static void LevelMap__ResolveCells(LevelMap *map, const DS1 *layout, const Palette *palette, uint32_t seed) {
    int missing = 0;
    map->cells  = calloc((size_t)map->width * (size_t)map->height, sizeof(MapCell));
    FAIL_IF_NULL(map->cells);
    map->collision = calloc((size_t)map->width * (size_t)map->height * DT1_SUBTILE_COUNT, 1);
    FAIL_IF_NULL(map->collision);
    map->start = (PathPoint){map->width * SUBTILES_PER_TILE / 2, map->height * SUBTILES_PER_TILE / 2};

    for (int i = 0; i < map->width * map->height; i++) {
        MapCell       *cell   = &map->cells[i];
        const uint32_t random = LevelMap__Hash(seed + (uint32_t)i + 1);

        for (uint32_t layer = 0; layer < layout->floor_count; layer++) {
            const DS1Cell *floor = &layout->floors[layer][i];
            if (floor->present && !floor->hidden) {
                cell->floors[layer]  = LevelMap__FindTile(map, ORIENTATION_FLOOR, floor, random, palette);
                missing             += cell->floors[layer] == NULL;
                LevelMap__AddCollision(map, i, cell->floors[layer]);
            }
        }

        const DS1Cell *shadow = &layout->shadows[i];
        if (shadow->present && !shadow->hidden) {
            cell->shadow  = LevelMap__FindTile(map, ORIENTATION_SHADOW, shadow, random, palette);
            missing      += cell->shadow == NULL;
        }

        for (uint32_t layer = 0; layer < layout->wall_count; layer++) {
            const DS1Cell *wall        = &layout->walls[layer][i];
            const int      orientation = wall->orientation;
            if (wall->present && orientation == ORIENTATION_SPECIAL_1 && wall->main_index == START_MAIN_INDEX) {
                map->start.x = ((i % map->width) * SUBTILES_PER_TILE) + (SUBTILES_PER_TILE / 2);
                map->start.y = ((i / map->width) * SUBTILES_PER_TILE) + (SUBTILES_PER_TILE / 2);
            }
            // Special tiles mark places like entrances and have no image of their own
            if (!wall->present || wall->hidden || orientation == ORIENTATION_FLOOR ||
                orientation == ORIENTATION_SPECIAL_1 || orientation == ORIENTATION_SPECIAL_2) {
                continue;
            }

            MapTile *tile  = LevelMap__FindTile(map, orientation, wall, random, palette);
            missing       += tile == NULL;
            LevelMap__AddCollision(map, i, tile);
            if (orientation == ORIENTATION_ROOF) {
                cell->roofs[layer] = tile;
            } else if (orientation >= ORIENTATION_FIRST_LOWER_WALLS) {
                cell->lower_walls[layer] = tile;
            } else {
                cell->walls[layer * 2] = tile;
                if (orientation == ORIENTATION_CORNER_LEFT) {
                    // The other half of the corner is a separate tile
                    cell->walls[(layer * 2) + 1] =
                        LevelMap__FindTile(map, ORIENTATION_CORNER_RIGHT, wall, random, palette);
                    LevelMap__AddCollision(map, i, cell->walls[(layer * 2) + 1]);
                }
            }
        }
    }

    if (missing > 0) {
        LOG_WARN("%d tiles of the map were not found", missing);
    }
}

LevelMap *LevelMap_Create(int level_id, const char *palette_name, uint32_t seed) {
    DataTable *levels  = LevelMap__LoadTable(TABLE_LEVELS);
    DataTable *types   = LevelMap__LoadTable(TABLE_LEVEL_TYPES);
    DataTable *presets = LevelMap__LoadTable(TABLE_LEVEL_PRESETS);
    LevelMap  *result  = calloc(1, sizeof(LevelMap));
    FAIL_IF_NULL(result);

    const int level  = DataTable_FindRow(levels, "Id", level_id);
    const int type   = DataTable_FindRow(types, "Id", DataTable_GetInt(levels, level, "LevelType"));
    const int preset = DataTable_FindRow(presets, "LevelId", level_id);
    DS1      *layout = NULL;
    if (level == DATA_TABLE_NOT_FOUND || type == DATA_TABLE_NOT_FOUND || preset == DATA_TABLE_NOT_FOUND) {
        LOG_ERROR("Level %d has no fixed layout", level_id);
    } else if (LevelMap__LoadTileSets(result, types, type, (uint32_t)DataTable_GetInt(presets, preset, "Dt1Mask"))) {
        layout = LevelMap__LoadLayout(presets, preset, seed);
    }

    if (layout == NULL) {
        LevelMap_Destroy(&result);
    } else {
        result->name = strdup(DataTable_GetString(levels, level, "LevelName"));
        FAIL_IF_NULL(result->name);
        result->width  = layout->width;
        result->height = layout->height;
        result->act    = layout->act;
        // The map takes over the objects
        result->objects      = layout->objects;
        result->object_count = layout->object_count;
        layout->objects      = NULL;
        layout->object_count = 0;
        LevelMap__ResolveCells(result, layout, Palette_Get(palette_name), seed);
        LOG_INFO("Level loaded: %s, %dx%d tiles", result->name, result->width, result->height);
    }

    DS1_Destroy(&layout);
    DataTable_Destroy(&presets);
    DataTable_Destroy(&types);
    DataTable_Destroy(&levels);
    return result;
}

void LevelMap_Destroy(LevelMap **map) {
    if (*map == NULL) {
        return;
    }
    for (size_t i = 0; (*map)->tiles != NULL && i < (*map)->tile_count; i++) {
        if ((*map)->tiles[i].texture != NULL) {
            SDL_DestroyTexture((*map)->tiles[i].texture);
        }
    }
    for (int i = 0; i < MAX_TILE_SETS; i++) {
        DT1_Destroy(&(*map)->tile_sets[i]);
    }
    DS1_DestroyObjects(&(*map)->objects, (*map)->object_count);
    free((*map)->tiles);
    free((*map)->cells);
    free((*map)->collision);
    free((*map)->name);
    free(*map);
    *map = NULL;
}

const char *LevelMap_GetName(const LevelMap *map) { return map->name; }

PathGrid LevelMap_GetCollision(const LevelMap *map) {
    return (PathGrid){map->width * SUBTILES_PER_TILE, map->height * SUBTILES_PER_TILE, map->collision};
}

void LevelMap_Block(LevelMap *map, int x, int y, int width, int height) {
    const int map_width  = map->width * SUBTILES_PER_TILE;
    const int map_height = map->height * SUBTILES_PER_TILE;
    for (int row = SDL_max(y, 0); row < SDL_min(y + height, map_height); row++) {
        for (int column = SDL_max(x, 0); column < SDL_min(x + width, map_width); column++) {
            map->collision[(row * map_width) + column] = 1;
        }
    }
}

PathPoint LevelMap_GetStart(const LevelMap *map) { return map->start; }

int LevelMap_GetAct(const LevelMap *map) { return map->act; }

const DS1Object *LevelMap_GetObjects(const LevelMap *map, uint32_t *count) {
    *count = map->object_count;
    return map->objects;
}

static void LevelMap__TileToWorld(int tile_x, int tile_y, int *world_x, int *world_y) {
    *world_x = (tile_x - tile_y) * TILE_HALF_WIDTH;
    *world_y = (tile_x + tile_y) * TILE_HALF_HEIGHT;
}

static int LevelMap__FloorDivide(int value, int divisor) { return (value / divisor) - (value % divisor < 0 ? 1 : 0); }

void LevelMap_SubtileToWorld(double x, double y, double *world_x, double *world_y) {
    *world_x = (x - y) * TILE_HALF_WIDTH / SUBTILES_PER_TILE;
    *world_y = (x + y) * TILE_HALF_HEIGHT / SUBTILES_PER_TILE;
}

void LevelMap_WorldToSubtile(double world_x, double world_y, double *x, double *y) {
    const double difference = world_x * SUBTILES_PER_TILE / TILE_HALF_WIDTH;
    const double sum        = world_y * SUBTILES_PER_TILE / TILE_HALF_HEIGHT;
    *x                      = (sum + difference) / 2;
    *y                      = (sum - difference) / 2;
}

static void LevelMap__DrawTile(const MapTile *map_tile, int x, int y) {
    if (map_tile == NULL || map_tile->texture == NULL) {
        return;
    }
    const DT1Tile *tile = map_tile->tile;
    const SDL_Rect dest = {x - TILE_HALF_WIDTH + tile->offset_x, y + tile->offset_y, (int)tile->width,
                           (int)tile->height};
    SDL_RenderCopy(sdl_renderer, map_tile->texture, NULL, &dest);
}

enum DrawPass { PASS_LOWER_WALLS, PASS_FLOORS, PASS_SHADOWS, PASS_WALLS, PASS_ROOFS, PASS_COUNT };

static void LevelMap__DrawCell(const MapCell *cell, enum DrawPass pass, int x, int y) {
    switch (pass) {
    case PASS_LOWER_WALLS:
        for (int i = 0; i < MAX_LAYERS; i++) {
            LevelMap__DrawTile(cell->lower_walls[i], x, y + TILE_HEIGHT);
        }
        break;
    case PASS_FLOORS:
        for (int i = 0; i < DS1_MAX_FLOORS; i++) {
            LevelMap__DrawTile(cell->floors[i], x, y);
        }
        break;
    case PASS_SHADOWS:
        LevelMap__DrawTile(cell->shadow, x, y + TILE_HEIGHT);
        break;
    case PASS_WALLS:
        for (int i = 0; i < MAX_LAYERS; i++) {
            LevelMap__DrawTile(cell->walls[i], x, y + TILE_HEIGHT);
        }
        break;
    case PASS_ROOFS:
        for (int i = 0; i < DS1_MAX_WALLS; i++) {
            if (cell->roofs[i] != NULL) {
                LevelMap__DrawTile(cell->roofs[i], x, y - cell->roofs[i]->tile->roof_height);
            }
        }
        break;
    default:
        break;
    }
}

// Walls are at the far edges of their tiles, so objects on the same tile are in front of them. Trees and pillars may be
// anywhere on the tile; the subtiles they block tell where.
static bool LevelMap__IsBehindTile(const LevelMap *map, const MapObject *object, int tile_x, int tile_y) {
    if (tile_x < 0 || tile_y < 0 || tile_x >= map->width || tile_y >= map->height) {
        return false;
    }
    const MapCell *cell  = &map->cells[(tile_y * map->width) + tile_x];
    double         depth = 0;
    int            count = 0;
    for (int i = 0; i < MAX_LAYERS; i++) {
        if (cell->walls[i] == NULL || cell->walls[i]->tile->orientation != ORIENTATION_STANDING) {
            continue;
        }
        for (int s = 0; s < DT1_SUBTILE_COUNT; s++) {
            if ((cell->walls[i]->tile->subtile_flags[s] & FLAG_BLOCK_WALK) != 0) {
                depth += (s % SUBTILES_PER_TILE) + SUBTILES_PER_TILE - (s / SUBTILES_PER_TILE);
                count++;
            }
        }
    }
    const double object_depth = object->x + object->y - ((tile_x + tile_y) * (double)SUBTILES_PER_TILE);
    return count > 0 && object_depth < depth / count;
}

static void LevelMap__DrawObject(const MapObject *object, int world_x, int world_y, int view_width) {
    double x;
    double y;
    LevelMap_SubtileToWorld(object->x, object->y, &x, &y);
    const int screen_x = (int)floor(x) - world_x;
    if (screen_x >= -OBJECT_MARGIN && screen_x < view_width + OBJECT_MARGIN) {
        object->draw(object->context, screen_x, (int)floor(y) - world_y);
    }
}

// Draws the objects on the tiles of a row, either those behind or those in front of the things standing on these tiles
static void LevelMap__DrawObjects(const LevelMap *map, const MapObject *objects, size_t count, int row, bool behind,
                                  int world_x, int world_y, int view_width) {
    for (size_t i = 0; i < count; i++) {
        const int tile_x = (int)floor(objects[i].x / SUBTILES_PER_TILE);
        const int tile_y = (int)floor(objects[i].y / SUBTILES_PER_TILE);
        if (objects[i].flat || tile_x + tile_y != row ||
            LevelMap__IsBehindTile(map, &objects[i], tile_x, tile_y) != behind) {
            continue;
        }
        LevelMap__DrawObject(&objects[i], world_x, world_y, view_width);
    }
}

void LevelMap_Draw(const LevelMap *map, int world_x, int world_y, int view_width, int view_height,
                   const MapObject *objects, size_t object_count) {
    const int left   = world_x - TILE_HALF_WIDTH - map->margin_x;
    const int right  = world_x + view_width + TILE_HALF_WIDTH + map->margin_x;
    const int top    = world_y - TILE_HEIGHT - map->margin_bottom;
    const int bottom = world_y + view_height + map->margin_top;

    // Rows of equal depth from back to front
    const int first_row = SDL_max(0, LevelMap__FloorDivide(top, TILE_HALF_HEIGHT));
    const int last_row  = SDL_min(map->width + map->height - 2, LevelMap__FloorDivide(bottom, TILE_HALF_HEIGHT) + 1);
    for (enum DrawPass pass = PASS_LOWER_WALLS; pass < PASS_COUNT; pass++) {
        for (size_t i = 0; pass == PASS_WALLS && i < object_count; i++) {
            if (objects[i].flat) {
                LevelMap__DrawObject(&objects[i], world_x, world_y, view_width);
            }
        }
        for (int row = first_row; row <= last_row; row++) {
            if (pass == PASS_WALLS) {
                LevelMap__DrawObjects(map, objects, object_count, row, true, world_x, world_y, view_width);
            }
            for (int x = SDL_max(0, row - map->height + 1); x <= SDL_min(row, map->width - 1); x++) {
                const int y = row - x;
                int       tile_x;
                int       tile_y;
                LevelMap__TileToWorld(x, y, &tile_x, &tile_y);
                if (tile_x >= left && tile_x <= right) {
                    LevelMap__DrawCell(&map->cells[(y * map->width) + x], pass, tile_x - world_x, tile_y - world_y);
                }
            }
            if (pass == PASS_WALLS) {
                LevelMap__DrawObjects(map, objects, object_count, row, false, world_x, world_y, view_width);
            }
        }
    }
}
