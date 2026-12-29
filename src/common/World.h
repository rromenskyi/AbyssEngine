#ifndef ABYSS_WORLD_H
#define ABYSS_WORLD_H

#include "../types/DataTable.h"
#include <stdbool.h>

#define WORLD_WAYS     8 // Of a level in the table
#define WORLD_ACTS     5
#define WORLD_NO_LEVEL 0 // Also the id of the first row, which is no level
#define NO_WAYPOINT    (-1)

// How a level is put together, with the numbers of the table
typedef enum LevelBuild {
    LEVEL_BUILD_NONE,
    LEVEL_BUILD_MAZE,   // Rooms of the same size
    LEVEL_BUILD_PRESET, // A single layout
    LEVEL_BUILD_OUTDOOR
} LevelBuild;

// A door, stairs or a hole. Special tiles of the layouts have the index of the way.
typedef struct LevelWay {
    int level; // Or WORLD_NO_LEVEL
    int warp;  // Row id in the table of warps, negative if the levels only touch each other
} LevelWay;

typedef struct LevelInfo {
    int        id;
    int        act;     // Starts at 1
    int        palette; // The act whose colors it has, starts at 1
    LevelBuild build;
    int        type;  // Of its tiles
    int        width; // In tiles, zero if the generator decides
    int        height;
    int        rooms;      // Of mazes, zero for all others
    int        room_width; // The same
    int        room_height;
    int        waypoint; // Its number, or NO_WAYPOINT
    int        sound;    // Row id in the table of sound environments
    bool       inside;   // Dark, whatever the time of the day
    char       name[48]; // Key of its text
    LevelWay   ways[WORLD_WAYS];
} LevelInfo;

// All levels of the game, as the tables describe them
typedef struct World World;

World           *World_Create(const DataTable *levels, const DataTable *mazes); // Returns NULL if out of memory
void             World_Destroy(World **world);
int              World_GetCount(const World *world);
const LevelInfo *World_GetAt(const World *world, int index); // In the order of the table
const LevelInfo *World_Find(const World *world, int level);  // NULL if there is no such level
const LevelInfo *World_FindWaypoint(const World *world, int waypoint);

// The town is the first level of its act
const LevelInfo *World_GetTown(const World *world, int act);
bool             World_IsTown(const World *world, int level);

// Two levels may be joined by several ways, the first of one side belongs to the first of the other. Returns the index
// of the way back in the level that the given way leads to, or -1.
int World_FindWayBack(const World *world, int level, int way);

#endif // ABYSS_WORLD_H
