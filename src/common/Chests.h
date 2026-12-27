#ifndef ABYSS_CHESTS_H
#define ABYSS_CHESTS_H

#include "../types/DataTable.h"
#include "PathFinder.h"

#define CHESTS_MAX             12 // On a level
#define CHEST_CLASS_MAX_LENGTH 31

typedef struct ChestPlace {
    int       table_id; // In the object table
    PathPoint cell;
} ChestPlace;

// The tables that tell which chests a level has
typedef struct ChestTables {
    const DataTable *levels;
    const DataTable *groups;
    const DataTable *objects;
} ChestTables;

// Picks chests for a level and places where they do not block the way. Only cells marked as allowed are used, one entry
// per cell. The same seed gives the same result. Returns the number of chests, zero if the level has none.
int Chests_Place(const ChestTables *tables, int level_id, const PathGrid *grid, const bool *allowed, uint32_t seed,
                 ChestPlace places[CHESTS_MAX]);

// Finds the best treasure class for chests of an act that the level of the area permits. Returns false if there is
// none.
bool Chests_FindTreasure(const DataTable *classes, int act, int area_level, char name[CHEST_CLASS_MAX_LENGTH + 1]);

#endif // ABYSS_CHESTS_H
