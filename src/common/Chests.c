#include "Chests.h"
#include "Combat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HIDDEN_FUNCTION 14    // What the table of objects calls places with a small treasure
#define SLOTS           8     // Groups of a level, and objects of a group
#define MAX_CHANCE      100   // Percent
#define CLEAR_RADIUS    3     // Cells around a chest that have to be free, so that it never closes a way
#define MIN_DISTANCE    25    // Between two chests
#define RANDOM_HALF     32768 // Single random numbers are too small for the sum of all chances
#define PLACE_ATTEMPTS  20000

static int Chests__GetSlot(const DataTable *table, int row, const char *column, int slot) {
    char name[16];
    snprintf(name, sizeof(name), "%s%d", column, slot);
    return DataTable_GetInt(table, row, name);
}

static uint32_t Chests__GetChance(const DataTable *table, int row, const char *column, int slot) {
    const int chance = Chests__GetSlot(table, row, column, slot);
    return chance < 0 ? 0 : (uint32_t)(chance > MAX_CHANCE ? MAX_CHANCE : chance);
}

// Bodies, rocks and other places where something may be hidden have a function in common
static bool Chests__IsChest(const DataTable *objects, int table_id) {
    const int row = DataTable_FindRow(objects, "Id", table_id);
    return row != DATA_TABLE_NOT_FOUND && (strcmp(DataTable_GetString(objects, row, "Name"), "chest") == 0 ||
                                           DataTable_GetInt(objects, row, "OperateFn") == HIDDEN_FUNCTION);
}

// Picks one of the chests of all groups of the level. The random state is only used if there are any.
static bool Chests__Pick(const ChestTables *tables, int level, uint32_t *random, int *table_id) {
    uint32_t total = 0;
    for (int i = 0; i < SLOTS * SLOTS; i++) {
        const int group =
            DataTable_FindRow(tables->groups, "Offset", Chests__GetSlot(tables->levels, level, "ObjGrp", i / SLOTS));
        if (group == DATA_TABLE_NOT_FOUND) {
            continue;
        }
        const int      id     = Chests__GetSlot(tables->groups, group, "ID", i % SLOTS);
        const uint32_t chance = Chests__GetChance(tables->levels, level, "ObjPrb", i / SLOTS) *
                                Chests__GetChance(tables->groups, group, "PROB", i % SLOTS);
        if (chance == 0 || !Chests__IsChest(tables->objects, id)) {
            continue;
        }
        // Each one ends up here with a chance in proportion to its own
        total                += chance;
        const uint32_t value  = (Combat_Random(random, RANDOM_HALF) * RANDOM_HALF) + Combat_Random(random, RANDOM_HALF);
        if (value % total < chance) {
            *table_id = id;
        }
    }
    return total > 0;
}

static bool Chests__IsClear(const PathGrid *grid, const bool *allowed, PathPoint cell) {
    for (int y = cell.y - CLEAR_RADIUS; y <= cell.y + CLEAR_RADIUS; y++) {
        for (int x = cell.x - CLEAR_RADIUS; x <= cell.x + CLEAR_RADIUS; x++) {
            if (PathFinder_IsBlocked(grid, x, y) || !allowed[(y * grid->width) + x]) {
                return false;
            }
        }
    }
    return true;
}

static bool Chests__IsApart(const ChestPlace *places, int count, PathPoint cell) {
    for (int i = 0; i < count; i++) {
        if (abs(places[i].cell.x - cell.x) < MIN_DISTANCE && abs(places[i].cell.y - cell.y) < MIN_DISTANCE) {
            return false;
        }
    }
    return true;
}

int Chests_Place(const ChestTables *tables, int level_id, const PathGrid *grid, const bool *allowed, uint32_t seed,
                 ChestPlace places[CHESTS_MAX]) {
    const int level  = DataTable_FindRow(tables->levels, "Id", level_id);
    uint32_t  random = seed;
    int       count  = 0;
    int       table_id;
    if (level == DATA_TABLE_NOT_FOUND || grid->width <= 0 || grid->height <= 0 ||
        !Chests__Pick(tables, level, &random, &table_id)) {
        return 0;
    }
    // The files do not tell where chests are, so these places are our own choice
    for (int i = 0; i < PLACE_ATTEMPTS && count < CHESTS_MAX; i++) {
        const int       x    = (int)Combat_Random(&random, (uint32_t)grid->width);
        const int       y    = (int)Combat_Random(&random, (uint32_t)grid->height);
        const PathPoint cell = {x, y};
        if (Chests__IsClear(grid, allowed, cell) && Chests__IsApart(places, count, cell)) {
            places[count++] = (ChestPlace){table_id, cell};
            Chests__Pick(tables, level, &random, &table_id);
        }
    }
    return count;
}

bool Chests_FindTreasure(const DataTable *classes, int act, int area_level, char name[CHEST_CLASS_MAX_LENGTH + 1]) {
    bool found = false;
    int  best  = 0;
    for (char letter = 'A'; letter <= 'C'; letter++) {
        char candidate[CHEST_CLASS_MAX_LENGTH + 1];
        snprintf(candidate, sizeof(candidate), "Act %d Chest %c", act, letter);
        const int row = DataTable_FindRowByText(classes, "Treasure Class", candidate);
        if (row == DATA_TABLE_NOT_FOUND) {
            continue;
        }
        const int level = DataTable_GetInt(classes, row, "level");
        if (level <= area_level && (!found || level > best)) {
            memcpy(name, candidate, sizeof(candidate));
            best  = level;
            found = true;
        }
    }
    return found;
}
