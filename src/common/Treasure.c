#include "Treasure.h"
#include "Combat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ENTRIES       10
#define MAX_DEPTH         16 // Broken tables may refer to themselves
#define MAX_PROBABILITY   100000
#define NORMAL_MULTIPLIER 256

// Our own numbers, chosen for the balance of this game
#define QUALITY_UNIT      10000 // Chances are parts of this
#define QUALITY_LEVEL_MAX 60
#define UNIQUE_CHANCE     40
#define UNIQUE_GAIN       3
#define SET_CHANCE        50
#define SET_GAIN          4
#define RARE_CHANCE       150
#define RARE_GAIN         10 // For each level of the monster
#define MAGIC_CHANCE      1800
#define MAGIC_GAIN        40
#define GOLD_BASE         10
#define GOLD_PER_LEVEL    4

typedef struct TreasureRoll {
    const DataTable *classes;
    uint32_t        *random;
    TreasureDrop    *drops;
    int              count;
} TreasureRoll;

static int Treasure__GetNumber(const DataTable *classes, int row, const char *column) {
    const int result = DataTable_GetInt(classes, row, column);
    return result < 0 ? 0 : (result > MAX_PROBABILITY ? MAX_PROBABILITY : result);
}

// Entries may be quoted and followed by options, as in "gld,mul=512"
static void Treasure__ParseEntry(const char *text, TreasureDrop *drop) {
    text += text[0] == '"' ? 1 : 0;
    snprintf(drop->code, sizeof(drop->code), "%.*s", (int)strcspn(text, ",\""), text);
    const char *option = strstr(text, "mul=");
    const long  value  = option == NULL ? NORMAL_MULTIPLIER : strtol(option + 4, NULL, 10);
    drop->multiplier   = value < 1 || value > MAX_PROBABILITY ? NORMAL_MULTIPLIER : (int)value;
}

static void Treasure__RollClass(TreasureRoll *roll, int row, int depth);

static void Treasure__TakeEntry(TreasureRoll *roll, int row, int entry, int depth) {
    char         column[16];
    TreasureDrop drop;
    snprintf(column, sizeof(column), "Item%d", entry + 1);
    Treasure__ParseEntry(DataTable_GetString(roll->classes, row, column), &drop);
    if (drop.code[0] == '\0' || roll->count >= TREASURE_DROPS_MAX) {
        return;
    }
    const int other = DataTable_FindRowByText(roll->classes, "Treasure Class", drop.code);
    if (other == DATA_TABLE_NOT_FOUND) {
        roll->drops[roll->count++] = drop;
    } else if (depth < MAX_DEPTH) {
        Treasure__RollClass(roll, other, depth + 1);
    }
}

static void Treasure__RollClass(TreasureRoll *roll, int row, int depth) {
    int probabilities[MAX_ENTRIES];
    int total = Treasure__GetNumber(roll->classes, row, "NoDrop");
    for (int i = 0; i < MAX_ENTRIES; i++) {
        char column[16];
        snprintf(column, sizeof(column), "Prob%d", i + 1);
        probabilities[i]  = Treasure__GetNumber(roll->classes, row, column);
        total            += probabilities[i];
    }

    const int picks = DataTable_GetInt(roll->classes, row, "Picks");
    if (picks < 0) {
        // Nothing is left to chance: the probabilities say how many of each entry there are
        int left = picks < -TREASURE_DROPS_MAX ? TREASURE_DROPS_MAX : -picks;
        for (int i = 0; i < MAX_ENTRIES; i++) {
            for (int k = 0; k < probabilities[i] && left > 0; k++, left--) {
                Treasure__TakeEntry(roll, row, i, depth);
            }
        }
        return;
    }
    for (int pick = 0; pick < picks && pick < TREASURE_DROPS_MAX && total > 0; pick++) {
        // Combat_Random has only 16 bits
        const uint32_t high  = Combat_Random(roll->random, 0x8000);
        int            value = (int)(((high << 15) | Combat_Random(roll->random, 0x8000)) % (uint32_t)total);
        for (int i = 0; i < MAX_ENTRIES; i++) {
            if (value < probabilities[i]) {
                Treasure__TakeEntry(roll, row, i, depth);
                break;
            }
            value -= probabilities[i]; // What remains after the last entry is the chance to get nothing
        }
    }
}

int Treasure_Roll(const DataTable *classes, const char *name, uint32_t *random,
                  TreasureDrop drops[TREASURE_DROPS_MAX]) {
    TreasureRoll roll = {classes, random, drops, 0};
    const int row = name[0] == '\0' ? DATA_TABLE_NOT_FOUND : DataTable_FindRowByText(classes, "Treasure Class", name);
    if (row != DATA_TABLE_NOT_FOUND) {
        Treasure__RollClass(&roll, row, 0);
    }
    return roll.count;
}

int Treasure_RollGold(int level, int multiplier, uint32_t *random) {
    // Our own approximation: grows with the level, from half to one and a half of the average
    const int     average = GOLD_BASE + (GOLD_PER_LEVEL * (level < 1 ? 1 : level));
    const int64_t amount  = (average / 2) + (int64_t)Combat_Random(random, (uint32_t)average + 1);
    const int64_t result  = amount * multiplier / NORMAL_MULTIPLIER;
    return result < 1 ? 1 : (result > INT32_MAX ? INT32_MAX : (int)result);
}

ItemQuality Treasure_RollQuality(int monster_level, int magic_find, uint32_t *random) {
    const int level = monster_level < 1 ? 1 : (monster_level > QUALITY_LEVEL_MAX ? QUALITY_LEVEL_MAX : monster_level);
    const int luck  = 100 + (magic_find < 0 ? 0 : magic_find);
    const int chances[ITEM_QUALITY_COUNT] = {
        [ITEM_QUALITY_UNIQUE] = UNIQUE_CHANCE + (UNIQUE_GAIN * level),
        [ITEM_QUALITY_SET]    = SET_CHANCE + (SET_GAIN * level),
        [ITEM_QUALITY_RARE]   = RARE_CHANCE + (RARE_GAIN * level),
        [ITEM_QUALITY_MAGIC]  = MAGIC_CHANCE + (MAGIC_GAIN * level),
    };
    int value = (int)Combat_Random(random, QUALITY_UNIT);
    for (int i = ITEM_QUALITY_UNIQUE; i > ITEM_QUALITY_NORMAL; i--) {
        const int chance = chances[i] * luck / 100;
        if (value < chance) {
            return (ItemQuality)i;
        }
        value -= chance;
    }
    return ITEM_QUALITY_NORMAL;
}
