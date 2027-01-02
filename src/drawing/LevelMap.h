#ifndef ABYSS_LEVEL_MAP_H
#define ABYSS_LEVEL_MAP_H

#include "../common/PathFinder.h"
#include "../common/World.h"
#include "../types/DS1.h"
#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>

// Ids in the table of levels
#define HELL_GATE_ID 200 // Our own number for an object in the mountains, no layout has it

enum LevelId {
    LEVEL_ID_ACT_1_TOWN  = 1,
    LEVEL_ID_BLOOD_MOOR  = 2,
    LEVEL_ID_COLD_PLAINS = 3,
    LEVEL_ID_STONY_FIELD = 4,
    LEVEL_ID_DARK_WOOD   = 5,
    LEVEL_ID_BLACK_MARSH = 6,
    LEVEL_ID_TAMOE       = 7,
    LEVEL_ID_DEN_OF_EVIL = 8,
    LEVEL_ID_CAVE_1      = 9, // The caves have small levels below them
    LEVEL_ID_PASSAGE_1   = 10,
    LEVEL_ID_HOLE_1      = 11,
    LEVEL_ID_PIT_1       = 12,
    LEVEL_ID_CAVE_2      = 13,
    LEVEL_ID_PASSAGE_2   = 14,
    LEVEL_ID_HOLE_2      = 15,
    LEVEL_ID_PIT_2       = 16,
    LEVEL_ID_GRAVEYARD   = 17, // The Burial Grounds
    LEVEL_ID_CRYPT       = 18,
    LEVEL_ID_MAUSOLEUM   = 19,
    LEVEL_ID_COURTYARD   = 27, // Of the Monastery
    LEVEL_ID_TRISTRAM    = 38,
    LEVEL_ID_COWS        = 39,
    LEVEL_ID_ACT_2_TOWN  = 40,
    LEVEL_ID_ROCKY_WASTE = 41, // The levels of the desert follow
    LEVEL_ID_CANYON      = 46,
    LEVEL_ID_HAREM       = 50,
    LEVEL_ID_CELLAR_3    = 54,
    LEVEL_ID_SERPENT     = 61, // The second level of the Claw Viper Temple
    LEVEL_ID_DURIEL      = 73,
    LEVEL_ID_ARCANE      = 74,
    LEVEL_ID_ACT_3_TOWN  = 75,
    LEVEL_ID_JUNGLE      = 76, // The way to the north follows
    LEVEL_ID_TRAVINCAL   = 83,
    LEVEL_ID_DURANCE     = 100,
    LEVEL_ID_MEPHISTO    = 102,
    LEVEL_ID_FORTRESS    = 103,
    LEVEL_ID_STEPPES     = 104, // The plains follow
    LEVEL_ID_DAMNED      = 106, // The City of the Damned
    LEVEL_ID_RIVER       = 107,
    LEVEL_ID_SANCTUARY   = 108,
    LEVEL_ID_ACT_5_TOWN  = 109,
    LEVEL_ID_FOOTHILLS   = 110, // The way up the mountain follows
    LEVEL_ID_HIGHLANDS   = 111,
    LEVEL_ID_PLATEAU     = 112,
    LEVEL_ID_ICE_CELLAR  = 114, // Where Anya is
    LEVEL_ID_TUNDRA      = 117,
    LEVEL_ID_SUMMIT      = 120,
    LEVEL_ID_TEMPLE      = 121, // Of Nihlathak
    LEVEL_ID_HELL_1      = 125, // Behind the gates in the mountains
    LEVEL_ID_KEEP        = 128, // Of the Worldstone
    LEVEL_ID_THRONE      = 131,
    LEVEL_ID_WORLDSTONE  = 132,
};

#define SUBTILES_PER_TILE 5 // Subtiles are the units of movement and collision

typedef struct LevelMap LevelMap;

#define LEVEL_MAP_MAX_TILES 6 // Of a cell, for the automap

// What the tile files call a tile
typedef struct TileId {
    int orientation;
    int main_index;
    int sub_index;
} TileId;

// Something that stands on the map and may be hidden by walls
typedef struct MapObject {
    double x; // In subtiles
    double y;
    void (*draw)(void *context, int screen_x, int screen_y);
    void *context;
    bool  flat; // Lies on the ground, everything else is in front of it
    void (*draw_shadow)(void *context, int screen_x, int screen_y); // NULL if there is none
} MapObject;

// Loads a level. The seed picks the layout and the tile variations. The Blood Moor comes with the town. Returns NULL if
// the level cannot be loaded.
LevelMap *LevelMap_Create(const World *world, const char *palette_name, int level_id, uint32_t seed);
void      LevelMap_Destroy(LevelMap **map);
void      LevelMap_ReleaseImages(LevelMap *map); // Those of a map nobody looks at. They are made again when it is drawn
int       LevelMap_GetLevelAt(const LevelMap *map, double x, double y); // Id of the level a subtile belongs to
const char *LevelMap_GetName(const LevelMap *map, int level_id);

// Entrances and stairs that lead to other levels
#define NO_WARP (-1)
int       LevelMap_GetWarpCount(const LevelMap *map);
PathPoint LevelMap_GetWarp(const LevelMap *map, int warp);       // The subtile in front of it
int       LevelMap_GetWarpLevel(const LevelMap *map, int warp);  // The id of the level behind it
SDL_Rect  LevelMap_GetWarpBounds(const LevelMap *map, int warp); // Where it can be clicked, in the world
int       LevelMap_FindWarp(const LevelMap *map, int level_id);  // The one to a level, or NO_WARP
int       LevelMap_GetWarpWay(const LevelMap *map, int warp);    // Its number in the table of levels
int       LevelMap_FindWarpOfWay(const LevelMap *map, int way);  // Returns NO_WARP if there is none
// Like PathFinder_FindReachable, but also with teleporters. Returns NULL if out of memory. Free the result with free().
bool *LevelMap_FindReachable(const LevelMap *map, PathPoint start);
bool  LevelMap_FindPad(const LevelMap *map, PathPoint from, PathPoint *to); // Where the teleporter at a place leads

bool LevelMap_IsTown(const LevelMap *map, int level_id); // Nobody fights there
bool LevelMap_IsTownAt(const LevelMap *map, double x, double y);
bool LevelMap_IsCave(const LevelMap *map);
bool LevelMap_IsCrypt(const LevelMap *map); // These are caves as well

// The levels of the wilderness are connected by passes at the edges of both maps
#define NO_PASS (-1)
int LevelMap_GetPassAt(const LevelMap *map, double x, double y); // Whoever gets there goes to the other map

// Lets the wilderness behind a pass continue this one, so that nobody sees an edge. Has to be done for both maps.
// Returns false if they do not fit together, then heroes have to arrive at the other side.
bool            LevelMap_Join(LevelMap *map, int pass, const LevelMap *other, int other_pass);
const LevelMap *LevelMap_GetNeighbor(const LevelMap *map, int pass, PathPoint *place); // Where it begins, in subtiles
int             LevelMap_GetPassCount(const LevelMap *map);
int             LevelMap_GetCrossing(const LevelMap *map, double x, double y); // The pass to the map one is on already
double          LevelMap_GetPassDistance(const LevelMap *map, int pass, double x, double y); // In tiles

PathPoint LevelMap_GetArrival(const LevelMap *map, int pass); // The subtile where those from there appear
PathPoint LevelMap_GetGoal(const LevelMap *map);              // The subtile the road of a wilderness leads to

PathGrid  LevelMap_GetCollision(const LevelMap *map); // One cell per subtile, valid as long as the map
PathGrid  LevelMap_GetCover(const LevelMap *map);     // The same for arrows, which fly over water
void      LevelMap_Block(LevelMap *map, int x, int y, int width, int height); // Marks subtiles as blocked
int       LevelMap_GetAct(const LevelMap *map);                               // Starts at 1
PathPoint LevelMap_GetStart(const LevelMap *map);  // The subtile where heroes enter the level
int       LevelMap_GetWidth(const LevelMap *map);  // Tiles
int       LevelMap_GetHeight(const LevelMap *map); // Tiles
int       LevelMap_GetLevelId(const LevelMap *map);

// Returns the number of floors and walls of a cell, from back to front
int LevelMap_GetTiles(const LevelMap *map, int tile_x, int tile_y, TileId result[LEVEL_MAP_MAX_TILES]);

// The things placed on the map by its layout, valid as long as the map
const DS1Object *LevelMap_GetObjects(const LevelMap *map, uint32_t *count);

// Converts between subtiles and world pixels
void LevelMap_SubtileToWorld(double x, double y, double *world_x, double *world_y);
void LevelMap_WorldToSubtile(double world_x, double world_y, double *x, double *y);

void LevelMap_OpenHouse(LevelMap *map, double x, double y); // Hides the roof above the hero, in subtiles

// Draws the part of the map whose top left corner is at the given world position. Objects on the same tile are drawn in
// the given order.
void LevelMap_Draw(const LevelMap *map, int world_x, int world_y, int view_width, int view_height,
                   const MapObject *objects, size_t object_count);

#endif // ABYSS_LEVEL_MAP_H
