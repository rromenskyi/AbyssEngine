#include "LevelMap.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Desert.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Jungle.h"
#include "../common/Logging.h"
#include "../common/Maze.h"
#include "../common/Mesa.h"
#include "../common/Mountain.h"
#include "../common/Quests.h"
#include "../common/Regions.h"
#include "../common/Wilderness.h"
#include "../types/DS1.h"
#include "../types/DT1.h"
#include "../types/DataTable.h"
#include "../types/Palette.h"
#include "Detail.h"
#include "Draw.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TILE_HALF_WIDTH  80
#define TILE_HALF_HEIGHT 40
#define TILE_HEIGHT      (TILE_HALF_HEIGHT * 2)
#define MAX_TILE_SETS    32
#define MAX_LEVEL_TYPES  64
#define MAX_LAYERS       (DS1_MAX_WALLS * 2)
#define SHADOW_ALPHA     0x80
#define START_MAIN_INDEX 30
#define OBJECT_MARGIN    200 // How far the images of objects may reach to the side
#define ALL_TILE_SETS    0xFFFFFFFFU
#define OPEN_TILE_SETS   0x4003U // The floor, trees and stones of the wilderness
#define FLOOR_TILE_SETS  0x0001U
#define WAYPOINT_CENTER  3       // Of its layout, in tiles
#define WOODS_TILE_SETS  0x0011U // The floor and the groups of trees
#define CRYPT_TYPE       4       // Of tiles
#define DESERT_TYPE      16
#define JUNGLE_TYPE      21
#define KURAST_TYPE      22
#define ACT_3_WAYPOINT   1
#define ACT_4_WAYPOINT   1
#define RIVER_TYPE       28
#define MOUNTAIN_TYPE    31
#define MESA_TYPE        27
#define BRIDGE_PRESET    855 // From the river to Diablo
#define CROSSING_DEPTH   1   // Tiles behind the edge where the other map takes over
#define FIRST_KING_TOMB  66  // One of them is that of Tal Rasha
#define LAST_KING_TOMB   72
#define DESERT_TILE_SETS 0x180103U
#define ACT_2_WAYPOINT   10 // Number of the object in the layouts
#define FIRST_WILD_WAY   5  // Entrances in the wilderness have special tiles with these numbers
#define TOWER_WAY        2  // Only the Black Marsh has one with this number
#define LAST_WILD_WAY    6
#define GRAVEYARD_WAYS   2 // The first ones lead to the crypts
#define NEXT_WAY         1
#define DOWN_WAY         4
#define ICE_DOWN_WAY     2
#define WARP_WIDTH       (SUBTILES_PER_TILE * 3)
#define COURTYARD_FILE   2 // The one with the barracks in the north
#define MAX_LAYOUT_FILES 6 // In the table of layouts
#define MAX_WARPS        (WORLD_WAYS * 2)
#define MARKER_DARK      117 // Colors of the palettes
#define MARKER_LIGHT     129
#define FIRST_PAD_ID     2 // Teleporters of the sanctuary in the layouts
#define LAST_PAD_ID      5
#define PAD_REACH        9  // Subtiles
#define BLANK_MAIN_INDEX 30 // Floors with this index may stand for solid rock and have no tile
#define TREE_KINDS       13
#define FLAG_BLOCK_WALK  0x01
#define FLAG_BLOCK_SHOTS 0x04 // Set for walls, fences and trees, but not for water
#define FLAG_BLOCK_HERO  0x08

enum Orientation {
    ORIENTATION_FLOOR             = 0,
    ORIENTATION_CORNER_LEFT       = 3,
    ORIENTATION_CORNER_RIGHT      = 4,
    ORIENTATION_LEFT_DOOR         = 8,
    ORIENTATION_RIGHT_DOOR        = 9,
    ORIENTATION_SPECIAL_1         = 10,
    ORIENTATION_SPECIAL_2         = 11,
    ORIENTATION_STANDING          = 12, // Trees, pillars and the like
    ORIENTATION_SHADOW            = 13,
    ORIENTATION_TREE              = 14,
    ORIENTATION_ROOF              = 15,
    ORIENTATION_FIRST_LOWER_WALLS = 16
};

typedef struct MapTile {
    const DT1Tile *tile;
    SDL_Texture   *texture;
    bool           failed; // There cannot be a texture
    uint32_t       file;   // Bit of its file in the masks of the layouts
} MapTile;

// All tiles of a level type
typedef struct TileSets {
    int      type;
    DT1     *files[MAX_TILE_SETS]; // Shared with other maps
    MapTile *tiles;
    size_t   tile_count;
} TileSets;

// Tiles to draw, resolved once when the map is loaded. Unused entries are NULL.
typedef struct MapCell {
    MapTile *lower_walls[MAX_LAYERS];
    MapTile *floors[DS1_MAX_FLOORS];
    MapTile *shadow;
    MapTile *walls[MAX_LAYERS];
    MapTile *roofs[DS1_MAX_WALLS];
    int      house; // Number of the roof it is under, or zero
} MapCell;

// A way to another level as the table describes it. Special tiles tell where it is.
typedef struct Way {
    int      level;  // Zero if there is none
    SDL_Rect bounds; // Relative to the center of its tile
} Way;

typedef struct Warp {
    PathPoint  cell;
    const Way *way;
} Warp;

// Another map that continues this one
typedef struct Neighbor {
    const LevelMap *map; // NULL if there is none
    int             x;   // Where it begins, in tiles of this one
    int             y;
} Neighbor;

struct LevelMap {
    bool           framed;     // Has room around it for the levels behind its edges
    int            open_house; // The hero is in there, or zero
    const Palette *palette;
    int            level_id; // Zero for the town and the Blood Moor
    int            type;     // Of the tiles
    bool           cave;
    bool           single;    // Has a layout of its own
    bool           town;      // The whole map is one
    char          *town_name; // Or the name of the only level
    char          *wilderness_name;
    int            width;
    int            height;
    int            town_x; // Position of the town in tiles
    int            town_y;
    TileSets       town_tiles;
    TileSets       wilderness_tiles;
    MapCell       *cells;
    uint8_t       *collision; // One entry per subtile, not zero if it is blocked
    uint8_t       *cover;     // The same for things that fly
    PathPoint      start;
    Way            ways[WORLD_WAYS];
    Warp           warps[MAX_WARPS];
    int            warp_count;
    WildernessPass passes[WILDERNESS_MAX_PASSES]; // Relative to the map
    int            pass_count;
    Neighbor       neighbors[WILDERNESS_MAX_PASSES]; // Behind the passes
    PathPoint      goal;                             // What the road of the wilderness leads to, in subtiles
    int            missing;                          // Number of tiles that were not found
    DS1Object     *objects;
    uint32_t       object_count;
    int            act;
    int            margin_x; // How far the images reach out of their cells
    int            margin_top;
    int            margin_bottom;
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

// Levels next to each other mostly have the same tiles, and reading them takes most of the time
static struct {
    DT1 *file;
    int  users;
} shared_files[MAX_LEVEL_TYPES][MAX_TILE_SETS];

static DT1 *LevelMap__ShareFile(int level_type, int index, const char *path) {
    if (shared_files[level_type][index].file == NULL) {
        size_t   size;
        uint8_t *data                        = FileManager_ReadFile(path, &size);
        shared_files[level_type][index].file = DT1_Parse(data, size);
        free(data);
    }
    shared_files[level_type][index].users += shared_files[level_type][index].file != NULL;
    return shared_files[level_type][index].file;
}

static bool LevelMap__LoadTileSets(TileSets *sets, const DataTable *types, int level_type, uint32_t mask) {
    if (level_type < 0 || level_type >= MAX_LEVEL_TYPES) {
        return false;
    }
    sets->type    = level_type;
    const int row = DataTable_FindRow(types, "Id", level_type);
    for (int i = 0; i < MAX_TILE_SETS; i++) {
        char column[16];
        snprintf(column, sizeof(column), "File %d", i + 1);
        const char *file = DataTable_GetString(types, row, column);
        if ((mask & (1U << i)) == 0 || !LevelMap__IsFile(file)) {
            continue;
        }

        char path[512];
        snprintf(path, sizeof(path), TILES_PATH, file);
        sets->files[i] = LevelMap__ShareFile(level_type, i, path);
        if (sets->files[i] == NULL) {
            LOG_ERROR("Invalid tile set '%s'", path);
            return false;
        }
        sets->tile_count += sets->files[i]->tile_count;
    }

    sets->tiles = calloc(sets->tile_count + 1, sizeof(MapTile));
    FAIL_IF_NULL(sets->tiles);
    size_t index = 0;
    for (int i = 0; i < MAX_TILE_SETS; i++) {
        for (uint32_t t = 0; sets->files[i] != NULL && t < sets->files[i]->tile_count; t++) {
            sets->tiles[index].tile   = &sets->files[i]->tiles[t];
            sets->tiles[index++].file = 1U << i;
        }
    }
    return sets->tile_count > 0;
}

static void LevelMap__ReleaseTextures(TileSets *sets) {
    for (size_t i = 0; sets->tiles != NULL && i < sets->tile_count; i++) {
        if (sets->tiles[i].texture != NULL) {
            SDL_DestroyTexture(sets->tiles[i].texture);
            sets->tiles[i].texture = NULL;
        }
    }
}

static void LevelMap__DestroyTileSets(TileSets *sets) {
    LevelMap__ReleaseTextures(sets);
    for (int i = 0; i < MAX_TILE_SETS; i++) {
        if (sets->files[i] != NULL && --shared_files[sets->type][i].users == 0) {
            DT1_Destroy(&shared_files[sets->type][i].file);
        }
        sets->files[i] = NULL;
    }
    free(sets->tiles);
}

// Files are numbered from 1
static DS1 *LevelMap__LoadLayout(const DataTable *presets, int row, int file_number) {
    char column[16];
    snprintf(column, sizeof(column), "File%d", file_number);
    const char *file = DataTable_GetString(presets, row, column);
    if (!LevelMap__IsFile(file)) {
        LOG_ERROR("Level preset %d has no file %d", DataTable_GetInt(presets, row, "Def"), file_number);
        return NULL;
    }

    char path[512];
    snprintf(path, sizeof(path), TILES_PATH, file);
    size_t   size;
    uint8_t *data   = FileManager_ReadFile(path, &size);
    DS1     *result = DS1_Parse(data, size);
    free(data);
    if (result == NULL) {
        LOG_ERROR("Invalid map '%s'", path);
    }
    return result;
}

// The images are made when they are drawn for the first time
static void LevelMap__UseTile(LevelMap *map, const MapTile *map_tile) {
    const DT1Tile *tile = map_tile->tile;
    if (tile->width == 0) {
        return;
    }
    const int left     = -tile->offset_x;
    const int right    = tile->offset_x + (int)tile->width - (TILE_HALF_WIDTH * 2);
    const int top      = tile->roof_height - tile->offset_y;
    const int bottom   = tile->offset_y + (int)tile->height;
    map->margin_x      = SDL_max(map->margin_x, SDL_max(left, right));
    map->margin_top    = SDL_max(map->margin_top, top);
    map->margin_bottom = SDL_max(map->margin_bottom, bottom);
}

// Some tiles are only filled with one of two shades of green. They mark a place and are not meant to be seen.
static bool LevelMap__IsMarker(const DT1Tile *tile) {
    const size_t count = (size_t)tile->width * tile->height;
    uint8_t      color = 0;
    for (size_t i = 0; i < count; i++) {
        const uint8_t pixel = tile->pixels[i];
        if (pixel != 0 && ((pixel != MARKER_DARK && pixel != MARKER_LIGHT) || (color != 0 && pixel != color))) {
            return false;
        }
        color = pixel != 0 ? pixel : color;
    }
    return color != 0;
}

static void LevelMap__CreateTexture(MapTile *map_tile, const Palette *palette) {
    const DT1Tile *tile  = map_tile->tile;
    const size_t   count = (size_t)tile->width * tile->height;
    if (count == 0 || map_tile->failed) {
        return;
    }
    if (LevelMap__IsMarker(tile)) {
        map_tile->failed = true;
        return;
    }
    uint32_t *pixels = malloc(count * sizeof(uint32_t));
    FAIL_IF_NULL(pixels);
    for (size_t i = 0; i < count; i++) {
        if (tile->pixels[i] == 0) {
            pixels[i] = 0;
        } else {
            pixels[i] = tile->orientation == ORIENTATION_SHADOW ? SHADOW_ALPHA : palette->entries[tile->pixels[i]];
        }
    }
    // Neighboring tiles have to fit together, so their edges stay as they are
    map_tile->texture = Detail_CreateTexture(pixels, (int)tile->width, (int)tile->height, false);
    map_tile->failed  = map_tile->texture == NULL;
    free(pixels);
}

typedef struct TileSource {
    TileSets      *sets;
    uint32_t       mask; // Files that may be used
    const Palette *palette;
} TileSource;

// Several tiles may share the same indices, one of them is picked according to their rarity
static MapTile *LevelMap__FindTile(LevelMap *map, const TileSource *source, int orientation, const DS1Cell *cell,
                                   uint32_t random) {
    MapTile *first = NULL;
    uint32_t total = 0;
    for (int pass = 0; pass < 2; pass++) {
        uint32_t position = total > 0 ? random % total : 0;
        for (size_t i = 0; i < source->sets->tile_count; i++) {
            MapTile       *candidate = &source->sets->tiles[i];
            const DT1Tile *tile      = candidate->tile;
            if (tile->orientation != orientation || tile->main_index != cell->main_index ||
                tile->sub_index != cell->sub_index || (candidate->file & source->mask) == 0) {
                continue;
            }
            if (first == NULL) {
                first = candidate;
            }
            // TODO: Animate tiles; until then always show the first one
            const uint32_t rarity = tile->animated || tile->rarity < 0 ? 0 : (uint32_t)tile->rarity & 0xFFFF;
            if (pass == 0) {
                total += rarity;
            } else if (position < rarity) {
                LevelMap__UseTile(map, candidate);
                return candidate;
            } else {
                position -= rarity;
            }
        }
        if (total == 0) {
            break;
        }
    }

    if (first != NULL) {
        LevelMap__UseTile(map, first);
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
        // The rows are stored from the bottom up
        const int     x          = left + (i % SUBTILES_PER_TILE);
        const int     y          = top + SUBTILES_PER_TILE - 1 - (i / SUBTILES_PER_TILE);
        const int     subtile    = (y * map->width * SUBTILES_PER_TILE) + x;
        const uint8_t flags      = map_tile->tile->subtile_flags[i];
        map->collision[subtile] |= (flags & (FLAG_BLOCK_WALK | FLAG_BLOCK_HERO)) != 0;
        map->cover[subtile]     |= (flags & FLAG_BLOCK_SHOTS) != 0;
    }
}

static void LevelMap__ClearCell(LevelMap *map, int cell) {
    const int stride = map->width * SUBTILES_PER_TILE;
    const int left   = (cell % map->width) * SUBTILES_PER_TILE;
    const int top    = (cell / map->width) * SUBTILES_PER_TILE;
    memset(&map->cells[cell], 0, sizeof(MapCell));
    for (int y = 0; y < SUBTILES_PER_TILE; y++) {
        memset(&map->collision[((top + y) * stride) + left], 0, SUBTILES_PER_TILE);
        memset(&map->cover[((top + y) * stride) + left], 0, SUBTILES_PER_TILE);
    }
}

// The number of a special tile tells which way of the level begins there
static bool LevelMap__IsWay(const LevelMap *map, int number) {
    bool possible = map->single || number == TOWER_WAY || (number >= FIRST_WILD_WAY && number <= LAST_WILD_WAY);
    if (map->cave || map->type == DESERT_TYPE || map->type == JUNGLE_TYPE || map->type == KURAST_TYPE ||
        map->type == MESA_TYPE || map->type == RIVER_TYPE || map->type == MOUNTAIN_TYPE) {
        possible = number < WORLD_WAYS;
    } else if (map->level_id == LEVEL_ID_GRAVEYARD) {
        possible = number < GRAVEYARD_WAYS;
    }
    return possible && number < WORLD_WAYS && map->ways[number].level > 0;
}

// Wide stairs have several special tiles, the first one is enough
static void LevelMap__AddWarp(LevelMap *map, PathPoint cell, const Way *way) {
    for (int i = 0; i < map->warp_count; i++) {
        const Warp *warp = &map->warps[i];
        if (warp->way == way && abs(warp->cell.x - cell.x) <= WARP_WIDTH && abs(warp->cell.y - cell.y) <= WARP_WIDTH) {
            return;
        }
    }
    if (map->warp_count < MAX_WARPS) {
        map->warps[map->warp_count++] = (Warp){cell, way};
    }
}

static void LevelMap__ResolveWall(LevelMap *map, const TileSource *source, const DS1Cell *wall, uint32_t layer,
                                  int index, uint32_t random) {
    MapCell        *cell        = &map->cells[index];
    const int       orientation = wall->orientation;
    const PathPoint center      = {((index % map->width) * SUBTILES_PER_TILE) + (SUBTILES_PER_TILE / 2),
                                   ((index / map->width) * SUBTILES_PER_TILE) + (SUBTILES_PER_TILE / 2)};
    const bool      special     = orientation == ORIENTATION_SPECIAL_1 || orientation == ORIENTATION_SPECIAL_2;
    if (wall->present && special) {
        if (wall->main_index == START_MAIN_INDEX) {
            map->start = center;
        } else if (LevelMap__IsWay(map, wall->main_index)) {
            LevelMap__AddWarp(map, center, &map->ways[wall->main_index]);
        }
    }
    if (!wall->present || wall->hidden || orientation == ORIENTATION_FLOOR) {
        return;
    }

    // Special tiles mark places like entrances. Most of them have no image, but the stairs of crypts do
    MapTile *tile = LevelMap__FindTile(map, source, orientation, wall, random);
    if (special && tile == NULL) {
        return;
    }
    map->missing += tile == NULL;
    LevelMap__AddCollision(map, index, tile);
    if (orientation == ORIENTATION_ROOF) {
        cell->roofs[layer] = tile;
    } else if (orientation >= ORIENTATION_FIRST_LOWER_WALLS) {
        cell->lower_walls[layer] = tile;
    } else {
        cell->walls[layer * 2] = tile;
        if (orientation == ORIENTATION_CORNER_LEFT) {
            // The other half of the corner is a separate tile
            cell->walls[(layer * 2) + 1] = LevelMap__FindTile(map, source, ORIENTATION_CORNER_RIGHT, wall, random);
            LevelMap__AddCollision(map, index, cell->walls[(layer * 2) + 1]);
        }
    }
}

// Objects outside of the given size belong to the edge that the next layout covers
static void LevelMap__TakeObjects(LevelMap *map, DS1 *layout, int left, int top, int width, int height) {
    if (layout->object_count == 0) {
        return;
    }
    DS1Object *objects = realloc(map->objects, ((size_t)map->object_count + layout->object_count) * sizeof(DS1Object));
    FAIL_IF_NULL(objects);
    map->objects = objects;
    for (uint32_t i = 0; i < layout->object_count; i++) {
        DS1Object *object = &layout->objects[i];
        if (object->position.x < 0 || object->position.y < 0 || object->position.x >= width * SUBTILES_PER_TILE ||
            object->position.y >= height * SUBTILES_PER_TILE) {
            continue;
        }
        object->position.x += left * SUBTILES_PER_TILE;
        object->position.y += top * SUBTILES_PER_TILE;
        for (uint32_t p = 0; p < object->path_length; p++) {
            // Nothing walks to places far outside, and these cannot overflow
            object->path[p].x = SDL_clamp(object->path[p].x, -10000, 10000) + (left * SUBTILES_PER_TILE);
            object->path[p].y = SDL_clamp(object->path[p].y, -10000, 10000) + (top * SUBTILES_PER_TILE);
        }
        map->objects[map->object_count++] = *object;
        object->path                      = NULL; // The map owns it now
    }
}

// Replaces a part of the map, positions and sizes are in tiles. Layouts have one more row and column than their size.
static void LevelMap__PlaceLayout(LevelMap *map, const TileSource *source, DS1 *layout, int left, int top, int width,
                                  int height, uint32_t seed) {
    width  = SDL_min(width, layout->width);
    height = SDL_min(height, layout->height);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (left + x < 0 || top + y < 0 || left + x >= map->width || top + y >= map->height) {
                continue;
            }
            const int      index  = ((top + y) * map->width) + left + x;
            const int      from   = (y * layout->width) + x;
            const uint32_t random = LevelMap__Hash(seed + (uint32_t)index + 1);
            MapCell       *cell   = &map->cells[index];
            LevelMap__ClearCell(map, index);

            for (uint32_t layer = 0; layer < layout->floor_count; layer++) {
                const DS1Cell *floor = &layout->floors[layer][from];
                if (floor->present && !floor->hidden) {
                    cell->floors[layer]  = LevelMap__FindTile(map, source, ORIENTATION_FLOOR, floor, random);
                    map->missing        += cell->floors[layer] == NULL && floor->main_index != BLANK_MAIN_INDEX;
                    LevelMap__AddCollision(map, index, cell->floors[layer]);
                }
            }
            const DS1Cell *shadow = &layout->shadows[from];
            if (shadow->present && !shadow->hidden) {
                cell->shadow  = LevelMap__FindTile(map, source, ORIENTATION_SHADOW, shadow, random);
                map->missing += cell->shadow == NULL;
            }
            for (uint32_t layer = 0; layer < layout->wall_count; layer++) {
                LevelMap__ResolveWall(map, source, &layout->walls[layer][from], layer, index, random);
            }
        }
    }
    LevelMap__TakeObjects(map, layout, left, top, width, height);
}

static MapTile *LevelMap__SetFloor(LevelMap *map, const TileSource *source, int index, int main_index, int sub_index,
                                   uint32_t random) {
    const DS1Cell floor = {.present = true, .main_index = (uint8_t)main_index, .sub_index = (uint8_t)sub_index};
    MapTile      *tile  = LevelMap__FindTile(map, source, ORIENTATION_FLOOR, &floor, random);
    if (tile != NULL) {
        LevelMap__ClearCell(map, index);
        map->cells[index].floors[0] = tile;
        LevelMap__AddCollision(map, index, tile);
    }
    return tile;
}

// Puts a tree with its shadow on open ground. The trunk is on the given tile, the top and the shadow reach to others.
static void LevelMap__AddTree(LevelMap *map, const TileSource *source, int x, int y, uint32_t random) {
    static const int8_t shadow_offsets[][2] = {
        {-1, 0 },
        {-1, -1},
        {0,  0 },
        {0,  -1},
        {0,  -2},
        {1,  0 },
        {1,  -1}
    };
    const int kind  = (int)(random % TREE_KINDS); // 8 kinds, then 5 more with the next index
    DS1Cell   part  = {.present = true, .main_index = (uint8_t)(1 + (kind / 8))};
    MapCell  *trunk = &map->cells[(y * map->width) + x];
    MapCell  *top   = &map->cells[((y - 1) * map->width) + x + 1];
    if (trunk->walls[0] != NULL || top->walls[0] != NULL) {
        return;
    }
    part.sub_index  = (uint8_t)((kind % 8) * 2);
    trunk->walls[0] = LevelMap__FindTile(map, source, ORIENTATION_TREE, &part, 0);
    LevelMap__AddCollision(map, (y * map->width) + x, trunk->walls[0]);
    part.sub_index++;
    top->walls[0] = LevelMap__FindTile(map, source, ORIENTATION_TREE, &part, 0);
    for (int i = 0; i < (int)(sizeof(shadow_offsets) / sizeof(shadow_offsets[0])); i++) {
        MapCell *cell  = &map->cells[((y + shadow_offsets[i][1]) * map->width) + x + shadow_offsets[i][0]];
        part.sub_index = (uint8_t)(((kind % 8) * 8) + i);
        if (cell->shadow == NULL) {
            cell->shadow = LevelMap__FindTile(map, source, ORIENTATION_SHADOW, &part, 0);
        }
    }
}

// Grass with the road, some stones and trees
static void LevelMap__PlaceOpenGround(LevelMap *map, const TileSource *source, const Wilderness *wilderness,
                                      const WildernessPiece *piece, uint32_t seed) {
    const int left = piece->x - wilderness->left;
    const int top  = piece->y - wilderness->top;
    for (int y = 0; y < piece->height; y++) {
        for (int x = 0; x < piece->width; x++) {
            const int      index  = ((top + y) * map->width) + left + x;
            const uint32_t random = LevelMap__Hash(seed + (uint32_t)index + 1);
            const int      road   = Wilderness_GetRoadTile(Wilderness_IsRoad(wilderness, piece->x + x, piece->y + y),
                                                           Wilderness_IsRoad(wilderness, piece->x + x + 1, piece->y + y),
                                                           Wilderness_IsRoad(wilderness, piece->x + x, piece->y + y + 1),
                                                           Wilderness_IsRoad(wilderness, piece->x + x + 1, piece->y + y + 1));
            const bool     stone  = road == 0 && random % 40 == 0;
            if (!stone || LevelMap__SetFloor(map, source, index, 12, 8 + (int)(random / 40 % 13), random) == NULL) {
                map->missing += LevelMap__SetFloor(map, source, index, 0, road, random) == NULL;
            }
        }
    }
    // No trees around a waypoint
    const bool waypoint = wilderness->waypoint.x > piece->x && wilderness->waypoint.x < piece->x + piece->width &&
                          wilderness->waypoint.y > piece->y && wilderness->waypoint.y < piece->y + piece->height;
    for (uint32_t i = 0; !waypoint && i < 3; i++) {
        // Leave room for the parts around the trunk
        const uint32_t random = LevelMap__Hash(seed ^ ((uint32_t)((top * map->width) + left) * 31U) ^ (i << 24));
        const int      x      = 1 + (int)(random % (uint32_t)(piece->width - 2));
        const int      y      = 2 + (int)(random / 16 % (uint32_t)(piece->height - 2));
        const int      tile_x = piece->x + x;
        const int      tile_y = piece->y + y;
        bool           road   = false;
        for (int corner = 0; corner < 4; corner++) {
            road = road || Wilderness_IsRoad(wilderness, tile_x + (corner % 2), tile_y + (corner / 2));
        }
        if (!road) {
            LevelMap__AddTree(map, source, left + x, top + y, random >> 8);
        }
    }
}

// Fills everything that is still empty with woods nobody can enter
static void LevelMap__PlaceWoods(LevelMap *map, const TileSource *source, uint32_t seed) {
    const int count = map->width * map->height;
    bool     *woods = calloc((size_t)count, sizeof(bool));
    FAIL_IF_NULL(woods);
    for (int i = 0; i < count; i++) {
        if (map->cells[i].floors[0] == NULL) {
            woods[i]      = true;
            map->missing += LevelMap__SetFloor(map, source, i, 5, 0, LevelMap__Hash(seed + (uint32_t)i + 1)) == NULL;
        }
    }
    // The groups of trees consist of three tiles in a diagonal line
    for (int y = 2; y < map->height; y++) {
        for (int x = 0; x < map->width - 2; x++) {
            const int cells[] = {(y * map->width) + x, ((y - 1) * map->width) + x + 1, ((y - 2) * map->width) + x + 2};
            const uint32_t random = LevelMap__Hash(~seed + (uint32_t)cells[0]);
            bool           free   = random % 4 == 0;
            for (int i = 0; i < 3; i++) {
                free = free && woods[cells[i]] && map->cells[cells[i]].walls[0] == NULL;
            }
            for (int i = 0; free && i < 3; i++) {
                const DS1Cell tree = {.present = true, .sub_index = (uint8_t)((random / 4 % 7 * 4) + (uint32_t)i)};
                map->cells[cells[i]].walls[0] = LevelMap__FindTile(map, source, ORIENTATION_TREE, &tree, 0);
            }
        }
    }
    free(woods);
}

// Sand without roads and trees
static void LevelMap__PlaceSand(LevelMap *map, const TileSource *source, int left, int top, int width, int height,
                                uint32_t seed) {
    for (int i = 0; i < width * height; i++) {
        const int index = ((top + (i / width)) * map->width) + left + (i % width);
        map->missing +=
            LevelMap__SetFloor(map, source, index, 0, 1, LevelMap__Hash(seed + (uint32_t)index + 1)) == NULL;
    }
}

static bool LevelMap__PlacePieces(LevelMap *map, const DataTable *presets, const Wilderness *wilderness,
                                  const Palette *palette, uint32_t seed) {
    for (int i = 0; i < wilderness->piece_count; i++) {
        const WildernessPiece *piece  = &wilderness->pieces[i];
        TileSource             source = {&map->wilderness_tiles, OPEN_TILE_SETS, palette};
        if (piece->preset == WILDERNESS_OPEN && map->type == DESERT_TYPE) {
            source.mask = DESERT_TILE_SETS;
            LevelMap__PlaceSand(map, &source, piece->x - wilderness->left, piece->y - wilderness->top, piece->width,
                                piece->height, seed);
        } else if (piece->preset == WILDERNESS_OPEN) {
            LevelMap__PlaceOpenGround(map, &source, wilderness, piece, seed);
        } else {
            const int row    = DataTable_FindRow(presets, "Def", piece->preset);
            DS1      *layout = LevelMap__LoadLayout(presets, row, piece->file);
            if (layout == NULL) {
                return false;
            }
            source.mask = (uint32_t)DataTable_GetInt(presets, row, "Dt1Mask");
            LevelMap__PlaceLayout(map, &source, layout, piece->x - wilderness->left, piece->y - wilderness->top,
                                  piece->width, piece->height, seed);
            DS1_Destroy(&layout);
        }
        if (piece->closed) {
            LevelMap_Block(map, (piece->x - wilderness->left) * SUBTILES_PER_TILE,
                           (piece->y - wilderness->top) * SUBTILES_PER_TILE, piece->width * SUBTILES_PER_TILE,
                           piece->height * SUBTILES_PER_TILE);
        }
    }
    return true;
}

static void LevelMap__AllocateCells(LevelMap *map) {
    const size_t count = (size_t)map->width * (size_t)map->height;
    map->cells         = calloc(count, sizeof(MapCell));
    map->collision     = calloc(count * DT1_SUBTILE_COUNT, 1);
    map->cover         = calloc(count * DT1_SUBTILE_COUNT, 1);
    FAIL_IF_NULL(map->cells);
    FAIL_IF_NULL(map->collision);
    FAIL_IF_NULL(map->cover);
}

// Layouts tell where some of the unique monsters are
static void LevelMap__FindInhabitant(LevelMap *map, uint32_t id) {
    for (uint32_t i = 0; i < map->object_count; i++) {
        const DS1Object *object = &map->objects[i];
        if (id != 0 && object->type == DS1_OBJECT_CHARACTER && object->id == id) {
            map->goal = (PathPoint){object->position.x, object->position.y};
        }
    }
}

// Takes the size and the ways from a generated wilderness
static void LevelMap__UseWilderness(LevelMap *map, const Wilderness *wilderness) {
    map->width      = wilderness->right - wilderness->left;
    map->height     = wilderness->bottom - wilderness->top;
    map->pass_count = wilderness->pass_count;
    map->framed     = true;
    for (int i = 0; i < map->pass_count; i++) {
        map->passes[i]            = wilderness->passes[i];
        map->passes[i].x         -= wilderness->left;
        map->passes[i].y         -= wilderness->top;
        map->passes[i].arrival.x -= wilderness->left;
        map->passes[i].arrival.y -= wilderness->top;
    }
    map->goal = (PathPoint){(wilderness->goal.x - wilderness->left) * SUBTILES_PER_TILE,
                            (wilderness->goal.y - wilderness->top) * SUBTILES_PER_TILE};
    LevelMap__AllocateCells(map);
}

static WildernessSide LevelMap__GetTownSide(uint32_t seed) {
    return (WildernessSide)(LevelMap__Hash(seed) % WILDERNESS_SIDE_COUNT);
}

// Takes what the table says about a level that is alone on its map
static void LevelMap__Describe(LevelMap *map, const LevelInfo *info) {
    map->level_id  = info->id;
    map->type      = info->type;
    map->act       = info->act;
    map->cave      = info->inside;
    map->town_name = strdup(info->name);
    FAIL_IF_NULL(map->town_name);
}

static void LevelMap__LoadWays(LevelMap *map, const LevelInfo *info) {
    DataTable *warps = LevelMap__LoadTable(TABLE_LEVEL_WARPS);
    for (int i = 0; i < WORLD_WAYS; i++) {
        const int row = DataTable_FindRow(warps, "Id", info->ways[i].warp);
        if (row != DATA_TABLE_NOT_FOUND) {
            map->ways[i] = (Way){
                info->ways[i].level,
                {DataTable_GetInt(warps, row, "SelectX"), DataTable_GetInt(warps, row, "SelectY"),
                                 DataTable_GetInt(warps, row, "SelectDX"), DataTable_GetInt(warps, row, "SelectDY")}
            };
        }
    }
    DataTable_Destroy(&warps);
}

static bool LevelMap__LoadAct1(LevelMap *map, const World *world, const DataTable *types, const DataTable *presets,
                               const Palette *palette, uint32_t seed) {
    const LevelInfo *town = World_Find(world, LEVEL_ID_ACT_1_TOWN);
    const LevelInfo *wild = World_Find(world, LEVEL_ID_BLOOD_MOOR);
    if (town == NULL || wild == NULL) {
        return false;
    }
    const int  preset = DataTable_FindRow(presets, "LevelId", town->id);
    const int  side   = (int)LevelMap__GetTownSide(seed);
    TileSource source = {&map->town_tiles, (uint32_t)DataTable_GetInt(presets, preset, "Dt1Mask"), palette};
    if (!LevelMap__LoadTileSets(&map->town_tiles, types, town->type, source.mask) ||
        !LevelMap__LoadTileSets(&map->wilderness_tiles, types, wild->type, ALL_TILE_SETS)) {
        LOG_ERROR("The tiles of the first act cannot be loaded");
        return false;
    }

    LevelMap__LoadWays(map, wild);
    Wilderness wilderness;
    Wilderness_Generate(&wilderness, (WildernessSide)side, seed);
    map->town_name       = strdup(town->name);
    map->wilderness_name = strdup(wild->name);
    map->town_x          = -wilderness.left;
    map->town_y          = -wilderness.top;
    FAIL_IF_NULL(map->town_name);
    FAIL_IF_NULL(map->wilderness_name);
    LevelMap__UseWilderness(map, &wilderness);

    // The files of the town are in the order of the sides
    DS1 *layout = LevelMap__LoadLayout(presets, preset, side + 1);
    if (layout == NULL || !LevelMap__PlacePieces(map, presets, &wilderness, palette, seed)) {
        DS1_Destroy(&layout);
        return false;
    }
    map->type  = wild->type;
    map->act   = town->act;
    map->start = (PathPoint){(map->town_x + (WILDERNESS_TOWN_WIDTH / 2)) * SUBTILES_PER_TILE,
                             (map->town_y + (WILDERNESS_TOWN_HEIGHT / 2)) * SUBTILES_PER_TILE};
    LevelMap__PlaceLayout(map, &source, layout, map->town_x, map->town_y, WILDERNESS_TOWN_WIDTH, WILDERNESS_TOWN_HEIGHT,
                          seed);
    DS1_Destroy(&layout);
    source = (TileSource){&map->wilderness_tiles, WOODS_TILE_SETS, palette};
    LevelMap__PlaceWoods(map, &source, seed);
    return true;
}

// Puts the stones of a waypoint on open ground, with the center at the given corner of tiles
static void LevelMap__PlaceWaypoint(LevelMap *map, const TileSource *woods, int x, int y, uint32_t seed) {
    const TileSource source = {woods->sets, FLOOR_TILE_SETS, woods->palette};
    size_t           size;
    uint8_t         *data   = FileManager_ReadFile(WAYPOINT_LAYOUT, &size);
    DS1             *layout = DS1_Parse(data, size);
    const int        left   = x - WAYPOINT_CENTER;
    const int        top    = y - WAYPOINT_CENTER;
    free(data);
    if (layout == NULL) {
        LOG_ERROR("Invalid map '%s'", WAYPOINT_LAYOUT);
        return;
    }
    for (int i = 0; i < layout->width * layout->height; i++) {
        const DS1Cell *floor = &layout->floors[0][i];
        const int      index = ((top + (i / layout->width)) * map->width) + left + (i % layout->width);
        // Grass is there already
        if (floor->present && floor->sub_index != 0) {
            map->missing += LevelMap__SetFloor(map, &source, index, floor->main_index, floor->sub_index,
                                               LevelMap__Hash(seed + (uint32_t)index)) == NULL;
        }
    }
    LevelMap__TakeObjects(map, layout, left, top, layout->width, layout->height);
    DS1_Destroy(&layout);
}

static bool LevelMap__LoadWilderness(LevelMap *map, const LevelInfo *info, const DataTable *types,
                                     const DataTable *presets, const Palette *palette, uint32_t seed) {
    static const struct {
        int            level;
        WildernessPlan plan;
    } plans[] = {
        {LEVEL_ID_COLD_PLAINS, {WILDERNESS_CAMP, true, true, true, true, 0xC01DU, 0}                   },
        {LEVEL_ID_STONY_FIELD, {WILDERNESS_CAIRN, true, true, false, false, 0x570E1U, WILDERNESS_BOOK} },
        {LEVEL_ID_DARK_WOOD,   {WILDERNESS_TREE, false, true, true, false, 0xDA2CU, 0}                 },
        {LEVEL_ID_BLACK_MARSH, {WILDERNESS_COTTAGE, true, true, true, false, 0xB1ACU, WILDERNESS_TOWER}},
        {LEVEL_ID_TAMOE,       {WILDERNESS_CAMP_OF_CARVERS, true, true, true, false, 0x7A30EU, 0}      },
        {LEVEL_ID_COWS,        {WILDERNESS_CAMP_OF_CARVERS, true, false, false, false, 0xC035U, 0}     }
    };
    size_t index = 0;
    while (index + 1 < sizeof(plans) / sizeof(plans[0]) && plans[index].level != info->id) {
        index++;
    }
    if (!LevelMap__LoadTileSets(&map->wilderness_tiles, types, info->type, ALL_TILE_SETS)) {
        LOG_ERROR("The tiles of the wilderness cannot be loaded");
        return false;
    }
    Wilderness wilderness;
    const bool graveyard = info->id == LEVEL_ID_GRAVEYARD;
    if (graveyard) {
        Wilderness_GenerateGraveyard(&wilderness, LevelMap__GetTownSide(seed), seed);
    } else {
        Wilderness_GenerateLevel(&wilderness, &plans[index].plan, LevelMap__GetTownSide(seed), seed);
    }
    LevelMap__Describe(map, info);
    LevelMap__LoadWays(map, info);
    LevelMap__UseWilderness(map, &wilderness);
    if (!LevelMap__PlacePieces(map, presets, &wilderness, palette, seed)) {
        return false;
    }
    if (graveyard) {
        LevelMap__FindInhabitant(map, Regions_Find(info->id)->inhabitant);
    }
    map->start =
        graveyard || plans[index].plan.back || map->warp_count == 0 ? LevelMap_GetArrival(map, 0) : map->warps[0].cell;
    const TileSource source = {&map->wilderness_tiles, WOODS_TILE_SETS, palette};
    if (info->waypoint != NO_WAYPOINT) {
        LevelMap__PlaceWaypoint(map, &source, wilderness.waypoint.x - wilderness.left,
                                wilderness.waypoint.y - wilderness.top, seed);
    }
    if (info->id == LEVEL_ID_COWS) {
        map->pass_count = 0; // Only a portal leads there
        map->framed     = false;
    }
    LevelMap__PlaceWoods(map, &source, seed);
    return true;
}

// Rooms are placed row by row, because each one covers the additional edge of the one before
static void LevelMap__FillRock(LevelMap *map) {
    // There is solid rock around the rooms
    for (int i = 0; i < map->width * map->height; i++) {
        const int x    = (i % map->width) * SUBTILES_PER_TILE;
        const int y    = (i / map->width) * SUBTILES_PER_TILE;
        bool      open = false;
        for (int layer = 0; layer < DS1_MAX_FLOORS; layer++) { // Bridges only have the upper one
            open = open || map->cells[i].floors[layer] != NULL;
        }
        for (int row = 0; !open && row < SUBTILES_PER_TILE; row++) {
            const int subtile = ((y + row) * map->width * SUBTILES_PER_TILE) + x;
            memset(&map->collision[subtile], 1, SUBTILES_PER_TILE);
            memset(&map->cover[subtile], 1, SUBTILES_PER_TILE);
        }
    }
}

// Adds something that is in no layout, at the middle of a tile
static void LevelMap__AddObject(LevelMap *map, uint32_t type, uint32_t id, int x, int y) {
    DS1Object *objects = realloc(map->objects, ((size_t)map->object_count + 1) * sizeof(DS1Object));
    FAIL_IF_NULL(objects);
    map->objects                      = objects;
    map->objects[map->object_count++] = (DS1Object){
        .type     = type,
        .id       = id,
        .position = {(x * SUBTILES_PER_TILE) + (SUBTILES_PER_TILE / 2),
                     (y * SUBTILES_PER_TILE) + (SUBTILES_PER_TILE / 2)}
    };
}

static bool LevelMap__LoadDesert(LevelMap *map, const LevelInfo *info, const DataTable *types, const DataTable *presets,
                                 const Palette *palette, uint32_t seed) {
    Wilderness desert;
    if (!LevelMap__LoadTileSets(&map->wilderness_tiles, types, info->type, ALL_TILE_SETS)) {
        LOG_ERROR("The tiles of the desert cannot be loaded");
        return false;
    }
    Desert_Generate(&desert, (DesertKind)(info->id - LEVEL_ID_ROCKY_WASTE), seed);
    LevelMap__Describe(map, info);
    LevelMap__LoadWays(map, info);
    LevelMap__UseWilderness(map, &desert);
    if (!LevelMap__PlacePieces(map, presets, &desert, palette, seed)) {
        return false;
    }
    if (desert.waypoint.x != 0) {
        LevelMap__AddObject(map, DS1_OBJECT_ITEM, ACT_2_WAYPOINT, desert.waypoint.x - desert.left,
                            desert.waypoint.y - desert.top);
    }
    LevelMap__FillRock(map);
    LevelMap__FindInhabitant(map, Regions_Find(info->id)->inhabitant);
    map->start = map->pass_count > 0 ? LevelMap_GetArrival(map, 0) : map->goal;
    return true;
}

// The jungle and the city behind it
static bool LevelMap__LoadJungle(LevelMap *map, const LevelInfo *info, const DataTable *types, const DataTable *presets,
                                 const Palette *palette, uint32_t seed) {
    Wilderness jungle;
    if (!LevelMap__LoadTileSets(&map->wilderness_tiles, types, info->type, ALL_TILE_SETS)) {
        LOG_ERROR("The tiles of the jungle cannot be loaded");
        return false;
    }
    Jungle_Generate(&jungle, (JungleKind)(info->id - LEVEL_ID_JUNGLE), seed);
    LevelMap__Describe(map, info);
    LevelMap__LoadWays(map, info);
    LevelMap__UseWilderness(map, &jungle);
    if (!LevelMap__PlacePieces(map, presets, &jungle, palette, seed)) {
        return false;
    }
    if (jungle.waypoint.x != 0) {
        LevelMap__AddObject(map, DS1_OBJECT_ITEM, ACT_3_WAYPOINT, jungle.waypoint.x - jungle.left,
                            jungle.waypoint.y - jungle.top);
    }
    LevelMap__FillRock(map);
    LevelMap__FindInhabitant(map, Regions_Find(info->id)->inhabitant);
    map->start = LevelMap_GetArrival(map, 0);
    return true;
}

// The plains in front of the river of flame, and the sanctuary behind it
static bool LevelMap__LoadMesa(LevelMap *map, const LevelInfo *info, const DataTable *types, const DataTable *presets,
                               const Palette *palette, uint32_t seed) {
    Wilderness     mesa;
    const MesaKind kind = info->id == LEVEL_ID_SANCTUARY ? MESA_SANCTUARY : (MesaKind)(info->id - LEVEL_ID_STEPPES);
    if (!LevelMap__LoadTileSets(&map->wilderness_tiles, types, info->type, ALL_TILE_SETS)) {
        LOG_ERROR("The tiles of the plains cannot be loaded");
        return false;
    }
    Mesa_Generate(&mesa, kind, seed);
    LevelMap__Describe(map, info);
    LevelMap__LoadWays(map, info);
    LevelMap__UseWilderness(map, &mesa);
    if (!LevelMap__PlacePieces(map, presets, &mesa, palette, seed)) {
        return false;
    }
    if (info->waypoint != NO_WAYPOINT) { // No layout has one
        const PathPoint arrival = mesa.passes[0].arrival;
        const PathPoint step    = {mesa.goal.x > arrival.x ? 1 : -1, mesa.goal.y > arrival.y ? 1 : -1};
        LevelMap__AddObject(map, DS1_OBJECT_ITEM, ACT_4_WAYPOINT, arrival.x + (step.x * 6) - mesa.left,
                            arrival.y + (step.y * 6) - mesa.top);
    }
    LevelMap__FillRock(map);
    LevelMap__FindInhabitant(map, Regions_Find(info->id)->inhabitant);
    map->start = LevelMap_GetArrival(map, 0);
    return true;
}

// What the rooms of a type of tiles look like. The numbers of rooms in the table are too small for our caves.
static const struct {
    int      type;
    MazeKind kind;
    int      rooms; // Zero for those of the table
    int      size;  // Of a room in tiles, also zero
} mazes[] = {
    {3,  MAZE_KIND_CAVE,         7,  24},
    {4,  MAZE_KIND_CRYPT,        12, 8 },
    {7,  MAZE_KIND_BARRACKS,     0,  0 },
    {8,  MAZE_KIND_JAIL,         0,  0 },
    {10, MAZE_KIND_CATACOMBS,    0,  0 },
    {19, MAZE_KIND_ARCANE,       0,  0 },
    {28, MAZE_KIND_LAVA,         0,  0 },
    {35, MAZE_KIND_PIT,          0,  0 },
    {14, MAZE_KIND_HAREM,        0,  0 },
    {15, MAZE_KIND_CELLAR,       0,  0 },
    {23, MAZE_KIND_SPIDER,       0,  0 },
    {32, MAZE_KIND_TEMPLE,       0,  0 },
    {34, MAZE_KIND_KEEP,         0,  0 },
    {13, MAZE_KIND_SEWER,        0,  0 },
    {17, MAZE_KIND_TOMB,         0,  0 },
    {18, MAZE_KIND_LAIR,         0,  0 },
    {22, MAZE_KIND_DURANCE,      0,  0 },
    {24, MAZE_KIND_DUNGEON,      0,  0 },
    {25, MAZE_KIND_KURAST_SEWER, 0,  0 },
    {33, MAZE_KIND_ICE,          0,  0 }
};

// Rooms that only single levels have
static const struct {
    int         level;
    MazeSpecial special;
} level_specials[] = {
    {LEVEL_ID_CRYPT,       MAZE_SPECIAL_BONEBREAK},
    {LEVEL_ID_MAUSOLEUM,   MAZE_SPECIAL_TREASURE },
    {LEVEL_ID_DEN_OF_EVIL, MAZE_SPECIAL_DEN      },
    {LEVEL_ID_CAVE_1,      MAZE_SPECIAL_COLDCROW },
    {28,                   MAZE_SPECIAL_FORGE    },
    {107,                  MAZE_SPECIAL_FORGE    },
    {107,                  MAZE_SPECIAL_NEXT     },
    {31,                   MAZE_SPECIAL_CATHEDRAL},
    {49,                   MAZE_SPECIAL_RADAMENT },
    {60,                   MAZE_SPECIAL_CUBE     },
    {54,                   MAZE_SPECIAL_PORTAL   },
    {61,                   MAZE_SPECIAL_ALTAR    },
    {64,                   MAZE_SPECIAL_TREASURE },
    {84,                   MAZE_SPECIAL_TREASURE },
    {85,                   MAZE_SPECIAL_EYE      },
    {92,                   MAZE_SPECIAL_DOWN     }
};

static void LevelMap__AddSpecial(MazePlan *plan, MazeSpecial special) {
    if (Maze_HasSpecial(plan->kind, special) && plan->special_count < MAZE_MAX_SPECIALS) {
        plan->specials[plan->special_count++] = special;
    }
}

// The levels below have the ids that follow. Caves tell with the number of the way whether it leads on or down.
static void LevelMap__ChooseSpecials(const LevelInfo *info, MazePlan *plan, uint32_t seed) {
    bool single = false;
    if (info->id >= FIRST_KING_TOMB && info->id <= LAST_KING_TOMB) {
        const bool real = info->id == Quests_GetTrueTomb(seed);
        LevelMap__AddSpecial(plan, real ? MAZE_SPECIAL_ORIFICE : MAZE_SPECIAL_TREASURE);
        LevelMap__AddSpecial(plan, MAZE_SPECIAL_CHEST);
    }
    for (size_t i = 0; i < SDL_arraysize(level_specials); i++) {
        if (level_specials[i].level == info->id) {
            LevelMap__AddSpecial(plan, level_specials[i].special);
            single = level_specials[i].special == MAZE_SPECIAL_CATHEDRAL;
        }
    }
    if (plan->kind == MAZE_KIND_CAVE) {
        if (info->ways[NEXT_WAY].level > 0) {
            LevelMap__AddSpecial(plan, MAZE_SPECIAL_NEXT);
        }
        if (info->ways[DOWN_WAY].level > 0) {
            LevelMap__AddSpecial(plan, MAZE_SPECIAL_DOWN);
        }
        return;
    }
    if (plan->kind == MAZE_KIND_ICE && info->ways[ICE_DOWN_WAY].level > 0) {
        LevelMap__AddSpecial(plan, MAZE_SPECIAL_DOWN); // A cellar beside the way through the mountain
    }
    bool onward = false;
    for (int i = 0; i < WORLD_WAYS; i++) {
        onward |=
            (plan->kind != MAZE_KIND_ICE || i == NEXT_WAY) && info->ways[i].level > info->id && info->ways[i].warp >= 0;
    }
    if (onward && !single) {
        LevelMap__AddSpecial(plan, MAZE_SPECIAL_NEXT);
    }
    if (info->waypoint != NO_WAYPOINT) {
        LevelMap__AddSpecial(plan, MAZE_SPECIAL_WAYPOINT);
    }
}

static bool LevelMap__LoadMountain(LevelMap *map, const LevelInfo *info, const DataTable *types,
                                   const DataTable *presets, const Palette *palette, uint32_t seed) {
    Wilderness         mountain;
    const MountainKind kind =
        info->id == LEVEL_ID_TUNDRA ? MOUNTAIN_TUNDRA : (MountainKind)(info->id - LEVEL_ID_FOOTHILLS);
    if (!LevelMap__LoadTileSets(&map->wilderness_tiles, types, info->type, ALL_TILE_SETS)) {
        LOG_ERROR("The tiles of the mountain cannot be loaded");
        return false;
    }
    Mountain_Generate(&mountain, kind, seed);
    LevelMap__Describe(map, info);
    LevelMap__LoadWays(map, info);
    LevelMap__UseWilderness(map, &mountain);
    if (!LevelMap__PlacePieces(map, presets, &mountain, palette, seed)) {
        return false;
    }
    if (mountain.portal.x != 0) {
        LevelMap__AddObject(map, DS1_OBJECT_ITEM, HELL_GATE_ID, mountain.portal.x - mountain.left,
                            mountain.portal.y - mountain.top);
    }
    LevelMap__FillRock(map);
    LevelMap__FindInhabitant(map, Regions_Find(info->id)->inhabitant);
    if (map->start.x == 0) {
        map->start = mountain.pass_count > 0 ? LevelMap_GetArrival(map, 0) : map->warps[0].cell;
    }
    return true;
}

static bool LevelMap__LoadMaze(LevelMap *map, const LevelInfo *info, const DataTable *types, const DataTable *presets,
                               const Palette *palette, uint32_t seed) {
    size_t style = 0;
    while (style < SDL_arraysize(mazes) && mazes[style].type != info->type) {
        style++;
    }
    if (style == SDL_arraysize(mazes)) {
        LOG_ERROR("Nothing is known about the rooms of level %d", info->id);
        return false;
    }
    LevelMap__Describe(map, info);
    LevelMap__LoadWays(map, info);
    // Other levels need other random numbers
    MazePlan plan = {.kind  = mazes[style].kind,
                     .rooms = mazes[style].rooms > 0 ? mazes[style].rooms : info->rooms,
                     .seed  = info->id == LEVEL_ID_DEN_OF_EVIL ? seed : seed ^ LevelMap__Hash((uint32_t)info->id)};
    LevelMap__ChooseSpecials(info, &plan, seed);
    Maze maze;
    Maze_Generate(&maze, &plan);
    if (!LevelMap__LoadTileSets(&map->town_tiles, types, info->type, ALL_TILE_SETS)) {
        LOG_ERROR("The tiles of level %d cannot be loaded", info->id);
        return false;
    }
    const int room_width  = mazes[style].size > 0 ? mazes[style].size : info->room_width;
    const int room_height = mazes[style].size > 0 ? mazes[style].size : info->room_height;
    map->width            = (maze.columns * room_width) + 1;
    map->height           = (maze.rows * room_height) + 1;
    LevelMap__AllocateCells(map);
    for (int i = 0; i < maze.room_count; i++) {
        const MazeRoom *room   = &maze.rooms[i];
        const int       row    = DataTable_FindRow(presets, "Def", room->preset);
        DS1            *layout = LevelMap__LoadLayout(presets, row, room->file);
        if (layout == NULL) {
            return false;
        }
        const TileSource source = {&map->town_tiles, (uint32_t)DataTable_GetInt(presets, row, "Dt1Mask"), palette};
        LevelMap__PlaceLayout(map, &source, layout, room->column * room_width, room->row * room_height, room_width + 1,
                              room_height + 1, seed);
        DS1_Destroy(&layout);
    }
    LevelMap__FillRock(map);
    // Only portals lead to some levels, they begin in the middle of the first room
    const MazeRoom *first = &maze.rooms[maze.entrance];
    map->start            = map->warp_count > 0
                                ? map->warps[0].cell
                                : (PathPoint){((first->column * room_width) + (room_width / 2)) * SUBTILES_PER_TILE,
                                              ((first->row * room_height) + (room_height / 2)) * SUBTILES_PER_TILE};
    if (plan.kind == MAZE_KIND_BARRACKS) {
        // The first room opens to the courtyard
        const int left   = first->column * room_width;
        const int bottom = (first->row + 1) * room_height;
        map->passes[0]   = (WildernessPass){
            WILDERNESS_SOUTH, left, bottom - 7, room_width, {left + (room_width / 2), bottom - 4}
        };
        map->pass_count = 1;
        map->start      = LevelMap_GetArrival(map, 0);
    }
    for (int i = 0; i < maze.room_count; i++) {
        if (maze.rooms[i].preset == BRIDGE_PRESET) {
            const int left = (maze.rooms[i].column * room_width) + WILDERNESS_CHUNK_SIZE;
            const int top  = maze.rooms[i].row * room_height;
            map->passes[0] = (WildernessPass){
                WILDERNESS_NORTH, left, top, WILDERNESS_CHUNK_SIZE, {left + 3, top + 6}
            };
            map->pass_count = 1;
        }
    }
    LevelMap__FindInhabitant(map, Regions_Find(info->id)->inhabitant);
    return true;
}

// Loads a level that always looks the same
static bool LevelMap__LoadPlace(LevelMap *map, const LevelInfo *info, const DataTable *types, const DataTable *presets,
                                const Palette *palette, uint32_t seed) {
    const int row = DataTable_FindRow(presets, "LevelId", info->id);
    map->single   = true;
    LevelMap__Describe(map, info);
    LevelMap__LoadWays(map, info);
    int file = 1;
    for (int i = MAX_LAYOUT_FILES; i > 0; i--) {
        char column[16];
        snprintf(column, sizeof(column), "File%d", i);
        file = LevelMap__IsFile(DataTable_GetString(presets, row, column)) ? i : file; // The first ones may be missing
    }
    file        = info->id == LEVEL_ID_COURTYARD ? COURTYARD_FILE : file;
    DS1 *layout = LevelMap__LoadLayout(presets, row, file);
    if (layout == NULL || !LevelMap__LoadTileSets(&map->town_tiles, types, info->type, ALL_TILE_SETS)) {
        LOG_ERROR("Level %d cannot be loaded", info->id);
        DS1_Destroy(&layout);
        return false;
    }
    map->width  = layout->width;
    map->height = layout->height;
    LevelMap__AllocateCells(map);
    const TileSource source = {&map->town_tiles, (uint32_t)DataTable_GetInt(presets, row, "Dt1Mask"), palette};
    LevelMap__PlaceLayout(map, &source, layout, 0, 0, map->width, map->height, seed);
    DS1_Destroy(&layout);
    for (int i = 0; i < WILDERNESS_MAX_PASSES && Regions_GetEdge(info->id, i) != NULL; i++) {
        map->passes[map->pass_count++] = *Regions_GetEdge(info->id, i);
    }
    LevelMap__FillRock(map);
    map->goal = (PathPoint){map->width * SUBTILES_PER_TILE / 2, map->height * SUBTILES_PER_TILE / 2};
    LevelMap__FindInhabitant(map, Regions_Find(info->id)->inhabitant);
    if (map->start.x == 0) { // Otherwise the layout tells it
        map->start = map->warp_count > 0 ? map->warps[0].cell : map->goal;
    }
    return true;
}

static bool LevelMap__HasRoof(const MapCell *cell) {
    for (int i = 0; i < DS1_MAX_WALLS; i++) {
        if (cell->roofs[i] != NULL) {
            return true;
        }
    }
    return false;
}

// Gives all tiles below the same roof a number
static void LevelMap__FindHouse(LevelMap *map, int first, int number) {
    int *open  = malloc((size_t)map->width * (size_t)map->height * sizeof(int));
    int  count = 1;
    FAIL_IF_NULL(open);
    open[0]                 = first;
    map->cells[first].house = number;
    while (count > 0) {
        const int index = open[--count];
        for (int i = 0; i < 9; i++) {
            const int x     = (index % map->width) + (i % 3) - 1;
            const int y     = (index / map->width) + (i / 3) - 1;
            const int other = (y * map->width) + x;
            if (x >= 0 && y >= 0 && x < map->width && y < map->height && map->cells[other].house == 0 &&
                LevelMap__HasRoof(&map->cells[other])) {
                map->cells[other].house = number;
                open[count++]           = other;
            }
        }
    }
    free(open);
}

static bool LevelMap__HasDoor(const MapCell *cell) {
    for (int i = 0; i < MAX_LAYERS; i++) {
        const MapTile *wall = cell->walls[i];
        if (wall != NULL &&
            (wall->tile->orientation == ORIENTATION_RIGHT_DOOR || wall->tile->orientation == ORIENTATION_LEFT_DOOR)) {
            return true;
        }
    }
    return false;
}

static void LevelMap__FindHouses(LevelMap *map) {
    static int numbers; // Maps that can be seen together have different ones
    for (int i = 0; i < map->width * map->height; i++) {
        if (map->cells[i].house == 0 && LevelMap__HasRoof(&map->cells[i])) {
            LevelMap__FindHouse(map, i, ++numbers);
        }
    }
    // Whoever stands in the door can look inside. Doors are at the edge of the roof or right beside it.
    for (int i = 0; i < map->width * map->height; i++) {
        for (int k = 0; k < 9 && map->cells[i].house == 0 && LevelMap__HasDoor(&map->cells[i]); k++) {
            const int x = (i % map->width) + (k % 3) - 1;
            const int y = (i / map->width) + (k / 3) - 1;
            if (x >= 0 && y >= 0 && x < map->width && y < map->height &&
                LevelMap__HasRoof(&map->cells[(y * map->width) + x])) {
                map->cells[i].house = map->cells[(y * map->width) + x].house;
            }
        }
    }
}

void LevelMap_OpenHouse(LevelMap *map, double x, double y) {
    const int  tile_x = (int)floor(x / SUBTILES_PER_TILE);
    const int  tile_y = (int)floor(y / SUBTILES_PER_TILE);
    const bool inside = tile_x >= 0 && tile_y >= 0 && tile_x < map->width && tile_y < map->height;
    map->open_house   = inside ? map->cells[(tile_y * map->width) + tile_x].house : 0;
}

LevelMap *LevelMap_Create(const World *world, const char *palette_name, int level_id, uint32_t seed) {
    const LevelInfo *info = World_Find(world, level_id);
    if (info == NULL) {
        LOG_ERROR("There is no level %d", level_id);
        return NULL;
    }
    DataTable *types   = LevelMap__LoadTable(TABLE_LEVEL_TYPES);
    DataTable *presets = LevelMap__LoadTable(TABLE_LEVEL_PRESETS);
    LevelMap  *result  = calloc(1, sizeof(LevelMap));
    FAIL_IF_NULL(result);

    const Palette *palette = Palette_Get(palette_name);
    result->palette        = palette;
    result->town           = level_id != LEVEL_ID_BLOOD_MOOR && World_IsTown(world, level_id);
    bool loaded            = false;
    if (level_id == LEVEL_ID_BLOOD_MOOR) {
        loaded = LevelMap__LoadAct1(result, world, types, presets, palette, seed);
    } else if (info->build == LEVEL_BUILD_PRESET) {
        loaded = LevelMap__LoadPlace(result, info, types, presets, palette, seed);
    } else if (info->build == LEVEL_BUILD_MAZE) {
        loaded = LevelMap__LoadMaze(result, info, types, presets, palette, seed);
    } else if (info->build == LEVEL_BUILD_OUTDOOR && level_id >= LEVEL_ID_ROCKY_WASTE && level_id <= LEVEL_ID_CANYON) {
        loaded = LevelMap__LoadDesert(result, info, types, presets, palette, seed);
    } else if (info->build == LEVEL_BUILD_OUTDOOR && level_id >= LEVEL_ID_JUNGLE && level_id <= LEVEL_ID_TRAVINCAL) {
        loaded = LevelMap__LoadJungle(result, info, types, presets, palette, seed);
    } else if (info->build == LEVEL_BUILD_OUTDOOR &&
               ((level_id >= LEVEL_ID_STEPPES && level_id <= LEVEL_ID_DAMNED) || level_id == LEVEL_ID_SANCTUARY)) {
        loaded = LevelMap__LoadMesa(result, info, types, presets, palette, seed);
    } else if (info->build == LEVEL_BUILD_OUTDOOR &&
               ((level_id >= LEVEL_ID_FOOTHILLS && level_id <= LEVEL_ID_PLATEAU) || level_id == LEVEL_ID_TUNDRA)) {
        loaded = LevelMap__LoadMountain(result, info, types, presets, palette, seed);
    } else if (info->build == LEVEL_BUILD_OUTDOOR) {
        loaded = LevelMap__LoadWilderness(result, info, types, presets, palette, seed);
    }
    if (loaded) {
        LevelMap__FindHouses(result);
        LOG_INFO("Level loaded: %s, %dx%d tiles", result->town_name, result->width, result->height);
        if (result->missing > 0) {
            LOG_WARN("%d tiles of the map were not found", result->missing);
        }
    } else {
        LevelMap_Destroy(&result);
    }

    DataTable_Destroy(&presets);
    DataTable_Destroy(&types);
    return result;
}

void LevelMap_Destroy(LevelMap **map) {
    if (*map == NULL) {
        return;
    }
    LevelMap__DestroyTileSets(&(*map)->town_tiles);
    LevelMap__DestroyTileSets(&(*map)->wilderness_tiles);
    DS1_DestroyObjects(&(*map)->objects, (*map)->object_count);
    free((*map)->cells);
    free((*map)->collision);
    free((*map)->cover);
    free((*map)->town_name);
    free((*map)->wilderness_name);
    free(*map);
    *map = NULL;
}

void LevelMap_ReleaseImages(LevelMap *map) {
    LevelMap__ReleaseTextures(&map->town_tiles);
    LevelMap__ReleaseTextures(&map->wilderness_tiles);
}

int LevelMap_GetLevelAt(const LevelMap *map, double x, double y) {
    if (map->level_id != 0) {
        return map->level_id;
    }
    const double tile_x = (x / SUBTILES_PER_TILE) - map->town_x;
    const double tile_y = (y / SUBTILES_PER_TILE) - map->town_y;
    return tile_x >= 0 && tile_y >= 0 && tile_x < WILDERNESS_TOWN_WIDTH && tile_y < WILDERNESS_TOWN_HEIGHT
               ? LEVEL_ID_ACT_1_TOWN
               : LEVEL_ID_BLOOD_MOOR;
}

const char *LevelMap_GetName(const LevelMap *map, int level_id) {
    return level_id != LEVEL_ID_BLOOD_MOOR ? map->town_name : map->wilderness_name;
}

int LevelMap_GetWarpCount(const LevelMap *map) { return map->warp_count; }

PathPoint LevelMap_GetWarp(const LevelMap *map, int warp) { return map->warps[warp].cell; }

int LevelMap_GetWarpLevel(const LevelMap *map, int warp) { return map->warps[warp].way->level; }

SDL_Rect LevelMap_GetWarpBounds(const LevelMap *map, int warp) {
    SDL_Rect result = map->warps[warp].way->bounds;
    double   x;
    double   y;
    LevelMap_SubtileToWorld(map->warps[warp].cell.x + 0.5, map->warps[warp].cell.y + 0.5, &x, &y);
    result.x += (int)floor(x);
    result.y += (int)floor(y);
    return result;
}

int LevelMap_GetWarpWay(const LevelMap *map, int warp) { return (int)(map->warps[warp].way - map->ways); }

int LevelMap_FindWarpOfWay(const LevelMap *map, int way) {
    for (int i = 0; i < map->warp_count; i++) {
        if (LevelMap_GetWarpWay(map, i) == way) {
            return i;
        }
    }
    return NO_WARP;
}

int LevelMap_FindWarp(const LevelMap *map, int level_id) {
    for (int i = 0; i < map->warp_count; i++) {
        if (map->warps[i].way->level == level_id) {
            return i;
        }
    }
    return NO_WARP;
}

// The number of the teleporter on an object, or zero. Two with the same number that are close belong together.
static uint32_t LevelMap__GetPad(const LevelMap *map, const DS1Object *object) {
    return map->level_id == LEVEL_ID_ARCANE && object->type == DS1_OBJECT_ITEM && object->id >= FIRST_PAD_ID &&
                   object->id <= LAST_PAD_ID
               ? object->id
               : 0;
}

bool LevelMap_FindPad(const LevelMap *map, PathPoint from, PathPoint *to) {
    uint32_t pad      = 0;
    int      shortest = 0;
    for (uint32_t i = 0; i < map->object_count; i++) {
        const DS1Object *object = &map->objects[i];
        if (object->position.x == from.x && object->position.y == from.y) {
            pad = SDL_max(pad, LevelMap__GetPad(map, object));
        }
    }
    for (uint32_t i = 0; pad != 0 && i < map->object_count; i++) {
        const DS1Object *object   = &map->objects[i];
        const int        x        = object->position.x - from.x;
        const int        y        = object->position.y - from.y;
        const int        distance = (x * x) + (y * y);
        if (LevelMap__GetPad(map, object) == pad && distance > 0 && (shortest == 0 || distance < shortest)) {
            shortest = distance;
            *to      = (PathPoint){object->position.x, object->position.y};
        }
    }
    return shortest > 0;
}

static bool LevelMap__TouchesPad(const PathGrid *grid, const bool *reachable, PathPoint pad) {
    for (int i = 0; i < PAD_REACH * PAD_REACH; i++) {
        const int x = pad.x + (i % PAD_REACH) - (PAD_REACH / 2);
        const int y = pad.y + (i / PAD_REACH) - (PAD_REACH / 2);
        if (x >= 0 && y >= 0 && x < grid->width && y < grid->height && reachable[(y * grid->width) + x]) {
            return true;
        }
    }
    return false;
}

bool *LevelMap_FindReachable(const LevelMap *map, PathPoint start) {
    const PathGrid grid   = LevelMap_GetCollision(map);
    bool          *result = PathFinder_FindReachable(&grid, start);
    bool           grows  = result != NULL && map->level_id == LEVEL_ID_ARCANE;
    while (grows) {
        grows = false;
        for (uint32_t i = 0; i < map->object_count; i++) {
            PathPoint       other;
            const PathPoint pad = {map->objects[i].position.x, map->objects[i].position.y};
            if (LevelMap__GetPad(map, &map->objects[i]) == 0 || !LevelMap__TouchesPad(&grid, result, pad) ||
                !LevelMap_FindPad(map, pad, &other) || LevelMap__TouchesPad(&grid, result, other)) {
                continue;
            }
            bool *more = PathFinder_FindReachable(&grid, other);
            if (more == NULL) {
                return result;
            }
            for (int k = 0; k < grid.width * grid.height; k++) {
                grows     = grows || (more[k] && !result[k]);
                result[k] = result[k] || more[k];
            }
            free(more);
        }
    }
    return result;
}

bool LevelMap_IsTown(const LevelMap *map, int level_id) { return map->town || level_id == LEVEL_ID_ACT_1_TOWN; }

bool LevelMap_IsTownAt(const LevelMap *map, double x, double y) {
    return LevelMap_IsTown(map, LevelMap_GetLevelAt(map, x, y));
}

bool LevelMap_IsCave(const LevelMap *map) { return map->cave; }

bool LevelMap_IsCrypt(const LevelMap *map) { return map->type == CRYPT_TYPE; }

int LevelMap_GetPassAt(const LevelMap *map, double x, double y) {
    for (int i = 0; i < map->pass_count; i++) {
        if (map->neighbors[i].map == NULL &&
            Wilderness_IsInPass(&map->passes[i], x / SUBTILES_PER_TILE, y / SUBTILES_PER_TILE)) {
            return i;
        }
    }
    return NO_PASS;
}

static bool LevelMap__CanJoin(const LevelMap *map, int pass) {
    return map->framed && !map->town && pass >= 0 && pass < map->pass_count &&
           map->passes[pass].width >= WILDERNESS_CHUNK_SIZE;
}

bool LevelMap_Join(LevelMap *map, int pass, const LevelMap *other, int other_pass) {
    if (!LevelMap__CanJoin(map, pass) || !LevelMap__CanJoin(other, other_pass) ||
        other->passes[other_pass].side !=
            (WildernessSide)((map->passes[pass].side + (WILDERNESS_SIDE_COUNT / 2)) % WILDERNESS_SIDE_COUNT) ||
        other->passes[other_pass].width != map->passes[pass].width) {
        return false;
    }
    // What is behind the edge here is the chunk before the edge there
    const PathPoint       next  = Wilderness_GetNext(&map->passes[pass]);
    const WildernessPass *there = &other->passes[other_pass];
    map->neighbors[pass]        = (Neighbor){other, next.x - there->x, next.y - there->y};
    const bool along_x          = there->side == WILDERNESS_NORTH || there->side == WILDERNESS_SOUTH;
    const int  size             = (along_x ? there->width : WILDERNESS_CHUNK_SIZE) * SUBTILES_PER_TILE;
    const int  rows             = (along_x ? WILDERNESS_CHUNK_SIZE : there->width) * SUBTILES_PER_TILE;
    for (int y = 0; y < rows; y++) {
        const int from =
            (((there->y * SUBTILES_PER_TILE) + y) * other->width * SUBTILES_PER_TILE) + (there->x * SUBTILES_PER_TILE);
        const int to =
            (((next.y * SUBTILES_PER_TILE) + y) * map->width * SUBTILES_PER_TILE) + (next.x * SUBTILES_PER_TILE);
        memcpy(&map->collision[to], &other->collision[from], (size_t)size);
        memcpy(&map->cover[to], &other->cover[from], (size_t)size);
    }
    return true;
}

const LevelMap *LevelMap_GetNeighbor(const LevelMap *map, int pass, PathPoint *place) {
    const Neighbor *neighbor = &map->neighbors[pass]; // Has no map for passes that do not exist
    *place                   = (PathPoint){neighbor->x * SUBTILES_PER_TILE, neighbor->y * SUBTILES_PER_TILE};
    return neighbor->map;
}

double LevelMap_GetPassDistance(const LevelMap *map, int pass, double x, double y) {
    const WildernessPass *place   = &map->passes[pass];
    const double          half    = WILDERNESS_CHUNK_SIZE / 2.0;
    const bool            along_x = place->side == WILDERNESS_NORTH || place->side == WILDERNESS_SOUTH;
    const double          more    = SDL_max(place->width - WILDERNESS_CHUNK_SIZE, 0);
    const double          tile_x  = x / SUBTILES_PER_TILE;
    const double          tile_y  = y / SUBTILES_PER_TILE;
    // The nearest place of a wide one
    const double near_x = SDL_clamp(tile_x, place->x + half, place->x + half + (along_x ? more : 0));
    const double near_y = SDL_clamp(tile_y, place->y + half, place->y + half + (along_x ? 0 : more));
    return hypot(tile_x - near_x, tile_y - near_y);
}

int LevelMap_GetPassCount(const LevelMap *map) { return map->pass_count; }

int LevelMap_GetCrossing(const LevelMap *map, double x, double y) {
    for (int i = 0; i < map->pass_count; i++) {
        // One step further than the edge, so that nobody goes back and forth all the time
        if (map->neighbors[i].map != NULL &&
            Wilderness_GetDepth(&map->passes[i], x / SUBTILES_PER_TILE, y / SUBTILES_PER_TILE) <= -CROSSING_DEPTH) {
            return i;
        }
    }
    return NO_PASS;
}

// The border around a wilderness only hides where it ends. Returns NULL if there is nothing.
static const MapCell *LevelMap__GetCell(const LevelMap *map, int x, int y) {
    const int  edge   = WILDERNESS_CHUNK_SIZE;
    const bool inside = x >= 0 && y >= 0 && x < map->width && y < map->height;
    if (inside && x >= edge && y >= edge && x < map->width - edge && y < map->height - edge) {
        return &map->cells[(y * map->width) + x];
    }
    const MapCell *result = inside ? &map->cells[(y * map->width) + x] : NULL;
    for (int i = 0; i < map->pass_count; i++) {
        const Neighbor *neighbor = &map->neighbors[i];
        if (neighbor->map == NULL) {
            continue;
        }
        const LevelMap *other   = neighbor->map;
        const int       other_x = x - neighbor->x;
        const int       other_y = y - neighbor->y;
        if (other_x < 0 || other_y < 0 || other_x >= other->width || other_y >= other->height) {
            continue;
        }
        const MapCell *cell = &other->cells[(other_y * other->width) + other_x];
        if (other_x >= edge && other_y >= edge && other_x < other->width - edge && other_y < other->height - edge) {
            return cell;
        }
        result = result == NULL ? cell : result;
    }
    return result;
}

PathPoint LevelMap_GetArrival(const LevelMap *map, int pass) {
    const PathPoint arrival = map->passes[pass].arrival;
    return (PathPoint){arrival.x * SUBTILES_PER_TILE, arrival.y * SUBTILES_PER_TILE};
}

PathPoint LevelMap_GetGoal(const LevelMap *map) { return map->goal; }

PathGrid LevelMap_GetCollision(const LevelMap *map) {
    return (PathGrid){map->width * SUBTILES_PER_TILE, map->height * SUBTILES_PER_TILE, map->collision};
}

PathGrid LevelMap_GetCover(const LevelMap *map) {
    return (PathGrid){map->width * SUBTILES_PER_TILE, map->height * SUBTILES_PER_TILE, map->cover};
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

int LevelMap_GetWidth(const LevelMap *map) { return map->width; }
int LevelMap_GetHeight(const LevelMap *map) { return map->height; }
int LevelMap_GetLevelId(const LevelMap *map) { return map->level_id; }

static int LevelMap__AddTileIds(MapTile *const *tiles, int size, TileId *result, int count) {
    for (int i = 0; i < size && count < LEVEL_MAP_MAX_TILES; i++) {
        if (tiles[i] != NULL) {
            const DT1Tile *tile = tiles[i]->tile;
            result[count++]     = (TileId){tile->orientation, tile->main_index, tile->sub_index};
        }
    }
    return count;
}

int LevelMap_GetTiles(const LevelMap *map, int tile_x, int tile_y, TileId result[LEVEL_MAP_MAX_TILES]) {
    const MapCell *cell  = &map->cells[(tile_y * map->width) + tile_x];
    int            count = LevelMap__AddTileIds(cell->floors, DS1_MAX_FLOORS, result, 0);
    count                = LevelMap__AddTileIds(cell->lower_walls, MAX_LAYERS, result, count);
    return LevelMap__AddTileIds(cell->walls, MAX_LAYERS, result, count);
}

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

// The part of the map that is drawn
typedef struct View {
    const Palette *palette;
    int            width;
    int            height;
    int            house; // Whose roof is not drawn, because the hero is there
} View;

static void LevelMap__DrawTile(const View *view, MapTile *map_tile, int x, int y) {
    if (map_tile == NULL) {
        return;
    }
    const DT1Tile *tile = map_tile->tile;
    const SDL_Rect dest = {x - TILE_HALF_WIDTH + tile->offset_x, y + tile->offset_y, (int)tile->width,
                           (int)tile->height};
    if (dest.x >= view->width || dest.y >= view->height || dest.x + dest.w <= 0 || dest.y + dest.h <= 0) {
        return;
    }
    if (map_tile->texture == NULL) {
        LevelMap__CreateTexture(map_tile, view->palette);
    }
    if (map_tile->texture != NULL) {
        Draw_Texture(map_tile->texture, NULL, &dest);
    }
}

enum DrawPass { PASS_LOWER_WALLS, PASS_FLOORS, PASS_SHADOWS, PASS_WALLS, PASS_ROOFS, PASS_COUNT };

static void LevelMap__DrawCell(const View *view, const MapCell *cell, enum DrawPass pass, int x, int y) {
    switch (pass) {
    case PASS_LOWER_WALLS:
        for (int i = 0; i < MAX_LAYERS; i++) {
            LevelMap__DrawTile(view, cell->lower_walls[i], x, y + TILE_HEIGHT);
        }
        break;
    case PASS_FLOORS:
        for (int i = 0; i < DS1_MAX_FLOORS; i++) {
            LevelMap__DrawTile(view, cell->floors[i], x, y);
        }
        break;
    case PASS_SHADOWS:
        LevelMap__DrawTile(view, cell->shadow, x, y + TILE_HEIGHT);
        break;
    case PASS_WALLS:
        for (int i = 0; i < MAX_LAYERS; i++) {
            LevelMap__DrawTile(view, cell->walls[i], x, y + TILE_HEIGHT);
        }
        break;
    case PASS_ROOFS:
        for (int i = 0; i < DS1_MAX_WALLS; i++) {
            if (cell->roofs[i] != NULL && (cell->house == 0 || cell->house != view->house)) {
                LevelMap__DrawTile(view, cell->roofs[i], x, y - cell->roofs[i]->tile->roof_height);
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
    const MapCell *cell = LevelMap__GetCell(map, tile_x, tile_y);
    if (cell == NULL) {
        return false;
    }
    double depth = 0;
    int    count = 0;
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

static void LevelMap__DrawObject(const MapObject *object, bool shadow, int world_x, int world_y, int view_width) {
    double x;
    double y;
    LevelMap_SubtileToWorld(object->x, object->y, &x, &y);
    const int screen_x = (int)floor(x) - world_x;
    if (screen_x >= -OBJECT_MARGIN && screen_x < view_width + OBJECT_MARGIN) {
        (shadow ? object->draw_shadow : object->draw)(object->context, screen_x, (int)floor(y) - world_y);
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
        LevelMap__DrawObject(&objects[i], false, world_x, world_y, view_width);
    }
}

void LevelMap_Draw(const LevelMap *map, int world_x, int world_y, int view_width, int view_height,
                   const MapObject *objects, size_t object_count) {
    const View view   = {map->palette, view_width, view_height, map->open_house};
    const int  left   = world_x - TILE_HALF_WIDTH - map->margin_x;
    const int  right  = world_x + view_width + TILE_HALF_WIDTH + map->margin_x;
    const int  top    = world_y - TILE_HEIGHT - map->margin_bottom;
    const int  bottom = world_y + view_height + map->margin_top;

    // Rows of equal depth from back to front
    const int first_row = LevelMap__FloorDivide(top, TILE_HALF_HEIGHT);
    const int last_row  = LevelMap__FloorDivide(bottom, TILE_HALF_HEIGHT) + 1;
    for (enum DrawPass pass = PASS_LOWER_WALLS; pass < PASS_COUNT; pass++) {
        for (size_t i = 0; pass == PASS_WALLS && i < object_count; i++) {
            if (objects[i].draw_shadow != NULL) {
                LevelMap__DrawObject(&objects[i], true, world_x, world_y, view_width);
            }
        }
        for (size_t i = 0; pass == PASS_WALLS && i < object_count; i++) {
            if (objects[i].flat) {
                LevelMap__DrawObject(&objects[i], false, world_x, world_y, view_width);
            }
        }
        for (int row = first_row; row <= last_row; row++) {
            if (pass == PASS_WALLS) {
                LevelMap__DrawObjects(map, objects, object_count, row, true, world_x, world_y, view_width);
            }
            // From left to right, the difference between x and y decides where a tile is
            for (int side = LevelMap__FloorDivide(left, TILE_HALF_WIDTH); side * TILE_HALF_WIDTH <= right; side++) {
                const int      x    = (row + side) / 2;
                const int      y    = row - x;
                const MapCell *cell = (row + side) % 2 == 0 ? LevelMap__GetCell(map, x, y) : NULL;
                int            tile_x;
                int            tile_y;
                if (cell != NULL) {
                    LevelMap__TileToWorld(x, y, &tile_x, &tile_y);
                    LevelMap__DrawCell(&view, cell, pass, tile_x - world_x, tile_y - world_y);
                }
            }
            if (pass == PASS_WALLS) {
                LevelMap__DrawObjects(map, objects, object_count, row, false, world_x, world_y, view_width);
            }
        }
    }
}
