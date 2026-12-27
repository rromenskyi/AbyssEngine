#ifndef ABYSS_TREASURE_H
#define ABYSS_TREASURE_H

#include "../types/DataTable.h"
#include <stdint.h>

// Item quality after itemratio roll
typedef enum ItemQuality {
    ITEM_QUALITY_NORMAL,
    ITEM_QUALITY_MAGIC,
    ITEM_QUALITY_RARE,
    ITEM_QUALITY_SET,
    ITEM_QUALITY_UNIQUE,
    ITEM_QUALITY_COUNT
} ItemQuality;

#define TREASURE_CODE_MAX_LENGTH 31
#define TREASURE_DROPS_MAX       6 // Of a single monster

// Something a monster leaves behind
typedef struct TreasureDrop {
    char        code[TREASURE_CODE_MAX_LENGTH + 1]; // Of an item, or the name of a group of items like "weap3"
    int         multiplier;                         // Of the amount of gold, 256 is the normal amount
    ItemQuality quality;                            // Of the item, filled by Treasure_RollEx
} TreasureDrop;

// Rolls what a treasure class gives. Classes may refer to other classes. Returns the number of drops.
// monster_level is used to roll the quality of each item drop.
int Treasure_RollEx(const DataTable *classes, const char *name, int monster_level, uint32_t *random,
                    TreasureDrop drops[TREASURE_DROPS_MAX]);

// Same as Treasure_RollEx with monster_level = 0, which means normal quality only.
static inline int Treasure_Roll(const DataTable *classes, const char *name, uint32_t *random,
                                TreasureDrop drops[TREASURE_DROPS_MAX]) {
    return Treasure_RollEx(classes, name, 0, random, drops);
}

// Base gold amount before multiplier; 0 if this treasure class has no gold entry.
int Treasure_GoldBase(const DataTable *classes, const char *name);

// The amount of gold in a pile left by a monster of the given level.
int Treasure_RollGold(int level, int multiplier, uint32_t *random);

// Rolls the item quality of a drop from a monster of the given level; 0 if itemratio.txt is absent or says normal.
ItemQuality Treasure_RollQuality(int monster_level, uint32_t *random);

#endif // ABYSS_TREASURE_H
