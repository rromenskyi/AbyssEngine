#include "World.h"
#include <stdio.h>
#include <stdlib.h>

#define NO_WAYPOINT_NUMBER 255 // Of levels without one

struct World {
    LevelInfo *levels;
    int        count;
};

static void World__ReadWays(LevelInfo *info, const DataTable *levels, int row) {
    for (int i = 0; i < WORLD_WAYS; i++) {
        char column[8];
        snprintf(column, sizeof(column), "Vis%d", i);
        info->ways[i].level = DataTable_GetInt(levels, row, column);
        snprintf(column, sizeof(column), "Warp%d", i);
        info->ways[i].warp = DataTable_GetInt(levels, row, column);
    }
}

static void World__ReadLevel(LevelInfo *info, const DataTable *levels, const DataTable *mazes, int row) {
    const int waypoint = DataTable_GetInt(levels, row, "Waypoint");
    const int build    = DataTable_GetInt(levels, row, "DrlgType");
    const int width    = DataTable_GetInt(levels, row, "SizeX");
    const int height   = DataTable_GetInt(levels, row, "SizeY");
    info->id           = DataTable_GetInt(levels, row, "Id");
    info->act          = DataTable_GetInt(levels, row, "Act") + 1;
    info->palette      = DataTable_GetInt(levels, row, "Pal") + 1;
    info->build    = build >= LEVEL_BUILD_MAZE && build <= LEVEL_BUILD_OUTDOOR ? (LevelBuild)build : LEVEL_BUILD_NONE;
    info->type     = DataTable_GetInt(levels, row, "LevelType");
    info->width    = width > 0 ? width : 0;
    info->height   = height > 0 ? height : 0;
    info->waypoint = waypoint < NO_WAYPOINT_NUMBER ? waypoint : NO_WAYPOINT;
    info->sound    = DataTable_GetInt(levels, row, "SoundEnv");
    info->inside   = DataTable_GetInt(levels, row, "IsInside") != 0;
    snprintf(info->name, sizeof(info->name), "%s", DataTable_GetString(levels, row, "LevelName"));
    World__ReadWays(info, levels, row);

    const int maze = DataTable_FindRow(mazes, "Level", info->id);
    if (info->build == LEVEL_BUILD_MAZE && maze != DATA_TABLE_NOT_FOUND) {
        info->rooms       = DataTable_GetInt(mazes, maze, "Rooms");
        info->room_width  = DataTable_GetInt(mazes, maze, "SizeX");
        info->room_height = DataTable_GetInt(mazes, maze, "SizeY");
    }
}

World *World_Create(const DataTable *levels, const DataTable *mazes) {
    const int rows   = DataTable_GetRowCount(levels);
    World    *result = calloc(1, sizeof(World));
    if (result == NULL || (result->levels = calloc((size_t)rows + 1, sizeof(LevelInfo))) == NULL) {
        free(result);
        return NULL;
    }
    for (int row = 0; row < rows; row++) {
        // There are rows that only separate others
        if (DataTable_GetInt(levels, row, "Id") > WORLD_NO_LEVEL) {
            World__ReadLevel(&result->levels[result->count++], levels, mazes, row);
        }
    }
    return result;
}

void World_Destroy(World **world) {
    if (*world == NULL) {
        return;
    }
    free((*world)->levels);
    free(*world);
    *world = NULL;
}

int World_GetCount(const World *world) { return world->count; }

const LevelInfo *World_GetAt(const World *world, int index) { return &world->levels[index]; }

const LevelInfo *World_Find(const World *world, int level) {
    for (int i = 0; i < world->count; i++) {
        if (world->levels[i].id == level) {
            return &world->levels[i];
        }
    }
    return NULL;
}

const LevelInfo *World_FindWaypoint(const World *world, int waypoint) {
    for (int i = 0; i < world->count && waypoint != NO_WAYPOINT; i++) {
        if (world->levels[i].waypoint == waypoint) {
            return &world->levels[i];
        }
    }
    return NULL;
}

const LevelInfo *World_GetTown(const World *world, int act) {
    for (int i = 0; i < world->count; i++) {
        if (world->levels[i].act == act) {
            return &world->levels[i];
        }
    }
    return NULL;
}

bool World_IsTown(const World *world, int level) {
    const LevelInfo *info = World_Find(world, level);
    return info != NULL && World_GetTown(world, info->act) == info;
}

int World_FindWayBack(const World *world, int level, int way) {
    const LevelInfo *from = World_Find(world, level);
    const LevelInfo *to   = from == NULL ? NULL : World_Find(world, from->ways[way].level);
    if (to == NULL) {
        return -1;
    }
    int number = 0; // Of the ways to the same level before this one
    for (int i = 0; i < way; i++) {
        number += from->ways[i].level == to->id;
    }
    int result = -1;
    for (int i = 0; i < WORLD_WAYS && number >= 0; i++) {
        if (to->ways[i].level == level) {
            result = i; // The last one, if the other side has fewer
            number--;
        }
    }
    return result;
}
