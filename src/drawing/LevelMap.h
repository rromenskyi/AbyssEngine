#ifndef ABYSS_LEVEL_MAP_H
#define ABYSS_LEVEL_MAP_H

#include "../common/PathFinder.h"
#include "../types/DS1.h"
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

#define LEVEL_ID_ACT_1_TOWN  1
#define LEVEL_ID_BLOOD_MOOR  2
#define LEVEL_ID_COLD_PLAINS 3
#define LEVEL_ID_DEN_OF_EVIL 8
#define SUBTILES_PER_TILE    5 // Subtiles are the units of movement and collision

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

// Loads the first town together with the Blood Moor around it. The seed picks the layout and the tile variations.
// Returns NULL if the levels cannot be loaded.
LevelMap   *LevelMap_CreateAct1(const char *palette_name, uint32_t seed);
LevelMap   *LevelMap_CreateDen(const char *palette_name, uint32_t seed);    // The Den of Evil
LevelMap   *LevelMap_CreatePlains(const char *palette_name, uint32_t seed); // The Cold Plains
void        LevelMap_Destroy(LevelMap **map);
int         LevelMap_GetLevelAt(const LevelMap *map, double x, double y); // Id of the level a subtile belongs to
const char *LevelMap_GetName(const LevelMap *map, int level_id);
PathPoint
LevelMap_GetWarp(const LevelMap *map); // The subtile at the way into the Den of Evil or out of it, negative without one
SDL_Rect LevelMap_GetWarpBounds(const LevelMap *map); // Where it can be clicked, in the world

// The Blood Moor and the Cold Plains are connected by a pass at the edge of both maps
bool      LevelMap_IsInPass(const LevelMap *map, double x, double y); // Whoever gets there goes to the other map
PathPoint LevelMap_GetArrival(const LevelMap *map);                   // The subtile where those from there appear
PathPoint LevelMap_GetGoal(const LevelMap *map);                      // The subtile the road of a wilderness leads to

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

// Draws the part of the map whose top left corner is at the given world position. Objects on the same tile are drawn in
// the given order.
void LevelMap_Draw(const LevelMap *map, int world_x, int world_y, int view_width, int view_height,
                   const MapObject *objects, size_t object_count);

#endif // ABYSS_LEVEL_MAP_H
