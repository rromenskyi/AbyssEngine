#include "Treasure.h"
#include "Combat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ENTRIES       10
#define MAX_DEPTH         16 // Broken tables may refer to themselves
#define MAX_PROBABILITY   100000
#define NORMAL_MULTIPLIER 256

#define BASE_GOLD_AMOUNT 1280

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

static void Treasure__AssignQuality(TreasureRoll *roll, int monster_level) {
    for (int i = 0; i < roll->count; i++) {
        roll->drops[i].quality = Treasure_RollQuality(monster_level, roll->random);
    }
}

int Treasure_RollEx(const DataTable *classes, const char *name, int monster_level, uint32_t *random,
                    TreasureDrop drops[TREASURE_DROPS_MAX]) {
    TreasureRoll roll = {classes, random, drops, 0};
    const int row = name[0] == '\0' ? DATA_TABLE_NOT_FOUND : DataTable_FindRowByText(classes, "Treasure Class", name);
    if (row != DATA_TABLE_NOT_FOUND) {
        Treasure__RollClass(&roll, row, 0);
    }
    if (monster_level > 0) {
        Treasure__AssignQuality(&roll, monster_level);
    }
    return roll.count;
}

int Treasure_GoldBase(const DataTable *classes, const char *name) {
    const int row = DataTable_FindRowByText(classes, "Treasure Class", name);
    if (row == DATA_TABLE_NOT_FOUND) {
        return 0;
    }
    // If any entry is gold with a multiplier, its base is what we use.
    for (int i = 1; i <= MAX_ENTRIES; i++) {
        char column[16];
        snprintf(column, sizeof(column), "Item%d", i);
        const char *text = DataTable_GetString(classes, row, column);
        if (strstr(text, "gld") == text) {
            return BASE_GOLD_AMOUNT;
        }
    }
    return 0;
}

int Treasure_RollGold(int level, int multiplier, uint32_t *random) {
    (void)level;
    (void)random;
    // Gold pile amount from the treasure-class multiplier.
    const int64_t amount = BASE_GOLD_AMOUNT;
    const int64_t result = amount * multiplier / NORMAL_MULTIPLIER;
    return result < 1 ? 1 : (result > INT32_MAX ? INT32_MAX : (int)result);
}

ItemQuality Treasure_RollQuality(int monster_level, uint32_t *random) {
    (void)monster_level;
    (void)random;
    // Item quality by itemratio.txt is not hooked up yet; everything drops as normal quality for now.
    return ITEM_QUALITY_NORMAL;
}

const DataTable *Treasure_ItemRatioTable(void) { return NULL; }
