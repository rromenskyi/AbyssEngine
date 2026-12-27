#ifndef ABYSS_TREASURE_H
#define ABYSS_TREASURE_H

#include "../types/DataTable.h"
#include "HeroSave.h"
#include <stdint.h>

#define TREASURE_CODE_MAX_LENGTH 31
#define TREASURE_DROPS_MAX       6 // Of a single monster

// Something a monster leaves behind
typedef struct TreasureDrop {
    char code[TREASURE_CODE_MAX_LENGTH + 1]; // Of an item, or the name of a group of items like "weap3"
    int  multiplier;                         // Of the amount of gold, 256 is the normal amount
} TreasureDrop;

// Rolls what a treasure class gives. Classes may refer to other classes. Returns the number of drops.
int Treasure_Roll(const DataTable *classes, const char *name, uint32_t *random, TreasureDrop drops[TREASURE_DROPS_MAX]);

// The amount of gold in a pile left by a monster of the given level.
int Treasure_RollGold(int level, int multiplier, uint32_t *random);

// Rolls the quality of an item from a monster of the given level. Magic find is in percent.
ItemQuality Treasure_RollQuality(int monster_level, int magic_find, uint32_t *random);

#endif // ABYSS_TREASURE_H
