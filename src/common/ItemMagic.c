#include "ItemMagic.h"
#include "Combat.h"
#include <stdio.h>
#include <string.h>

#define MAX_TYPE_DEPTH    8
#define INCLUDED_TYPES    7
#define EXCLUDED_TYPES    5
#define AFFIX_MODS        3
#define RARE_AFFIXES_MIN  3
#define RARE_AFFIXES_MAX  6
#define RARE_AFFIXES_SIDE 3 // Of prefixes and of suffixes
#define NAME_LENGTH       47

static bool ItemMagic__IsOfType(const DataTable *types, const char *type, const char *wanted, int depth) {
    if (type[0] == '\0' || depth > MAX_TYPE_DEPTH) {
        return false;
    }
    if (strcmp(type, wanted) == 0) {
        return true;
    }
    const int row = DataTable_FindRowByText(types, "Code", type);
    return row != DATA_TABLE_NOT_FOUND &&
           (ItemMagic__IsOfType(types, DataTable_GetString(types, row, "Equiv1"), wanted, depth + 1) ||
            ItemMagic__IsOfType(types, DataTable_GetString(types, row, "Equiv2"), wanted, depth + 1));
}

bool ItemMagic_IsOfType(const DataTable *types, const char *type, const char *wanted) {
    return ItemMagic__IsOfType(types, type, wanted, 0);
}

bool ItemMagic_IsPossible(const ItemKind *kind) { return kind->slots != 0 && !kind->quiver; }

bool ItemMagic_IsJewelry(const ItemKind *kind) {
    return strcmp(kind->type, "ring") == 0 || strcmp(kind->type, "amul") == 0;
}

static bool ItemMagic__MatchesAny(const MagicTables *tables, const DataTable *table, int row, const char *prefix,
                                  int count, const char *type) {
    for (int i = 1; i <= count; i++) {
        char column[16];
        snprintf(column, sizeof(column), "%s%d", prefix, i);
        const char *wanted = DataTable_GetString(table, row, column);
        if (wanted[0] != '\0' && ItemMagic_IsOfType(tables->types, type, wanted)) {
            return true;
        }
    }
    return false;
}

static bool ItemMagic__FitsType(const MagicTables *tables, const DataTable *table, int row, const char *type) {
    return ItemMagic__MatchesAny(tables, table, row, "itype", INCLUDED_TYPES, type) &&
           !ItemMagic__MatchesAny(tables, table, row, "etype", EXCLUDED_TYPES, type);
}

static const char *ItemMagic__GetMod(const DataTable *table, int row, int mod, const char *part) {
    char column[16];
    snprintf(column, sizeof(column), "mod%d%s", mod, part);
    return DataTable_GetString(table, row, column);
}

// Affixes with an effect that does not exist yet are never used
static bool ItemMagic__Works(const DataTable *table, int row) {
    int count = 0;
    for (int i = 1; i <= AFFIX_MODS; i++) {
        const char *code = ItemMagic__GetMod(table, row, i, "code");
        if (code[0] == '\0') {
            continue;
        }
        if (ItemStat_Find(code) == ITEM_STAT_COUNT) {
            return false;
        }
        count++;
    }
    return count > 0;
}

static bool ItemMagic__CanUse(const MagicTables *tables, const DataTable *table, int row, const ItemKind *kind,
                              int level, bool rare) {
    const int first = DataTable_GetInt(table, row, "level");
    const int last  = DataTable_GetInt(table, row, "maxlevel");
    return DataTable_GetString(table, row, "Name")[0] != '\0' && DataTable_GetInt(table, row, "spawnable") != 0 &&
           (!rare || DataTable_GetInt(table, row, "rare") != 0) && first <= level && (last == 0 || level <= last) &&
           DataTable_GetString(table, row, "classspecific")[0] == '\0' &&
           ItemMagic__FitsType(tables, table, row, kind->type) && ItemMagic__Works(table, row);
}

static bool ItemMagic__IsUsed(const int *groups, int count, int group) {
    for (int i = 0; i < count; i++) {
        if (groups[i] == group) {
            return true;
        }
    }
    return false;
}

// Picks an affix whose group is not among the used ones, and adds its properties. Returns its row.
static int ItemMagic__AddAffix(const MagicTables *tables, int side, const ItemKind *kind, int level, bool rare,
                               int *groups, int *group_count, uint32_t *random, HeroItem *item) {
    const DataTable *table  = tables->affixes[side];
    int              result = DATA_TABLE_NOT_FOUND;
    uint32_t         total  = 0;
    for (int row = 0; row < DataTable_GetRowCount(table); row++) {
        const char *frequency = DataTable_GetString(table, row, "frequency");
        const int   chance    = frequency[0] == '\0' ? 1 : DataTable_GetInt(table, row, "frequency");
        if (chance <= 0 || chance > 100 ||
            ItemMagic__IsUsed(groups, *group_count, DataTable_GetInt(table, row, "group")) ||
            !ItemMagic__CanUse(tables, table, row, kind, level, rare)) {
            continue;
        }
        total += (uint32_t)chance;
        if (Combat_Random(random, total) < (uint32_t)chance) {
            result = row;
        }
    }
    if (result == DATA_TABLE_NOT_FOUND) {
        return result;
    }
    groups[(*group_count)++] = DataTable_GetInt(table, result, "group");
    for (int i = 1; i <= AFFIX_MODS && item->property_count < ITEM_PROPERTIES_MAX; i++) {
        const ItemStat stat = ItemStat_Find(ItemMagic__GetMod(table, result, i, "code"));
        char           column[16];
        if (stat == ITEM_STAT_COUNT) {
            continue;
        }
        snprintf(column, sizeof(column), "mod%dmin", i);
        const int min = DataTable_GetInt(table, result, column);
        snprintf(column, sizeof(column), "mod%dmax", i);
        const int max   = DataTable_GetInt(table, result, column);
        const int extra = max > min ? (int)Combat_Random(random, (uint32_t)(max - min) + 1) : 0;
        // Several affixes may change the same thing
        int index = 0;
        while (index < item->property_count && item->properties[index].stat != stat) {
            index++;
        }
        if (index == item->property_count) {
            item->properties[item->property_count++] = (ItemProperty){stat, 0};
        }
        item->properties[index].value += min + extra;
    }
    return result;
}

static const char *ItemMagic__GetName(const MagicTables *tables, const DataTable *table, int row, const char *column) {
    const char *name = DataTable_GetString(table, row, column);
    return tables->translate == NULL ? name : tables->translate(name, name);
}

static const char *ItemMagic__PickWord(const MagicTables *tables, int side, const ItemKind *kind, uint32_t *random) {
    const DataTable *table  = tables->names[side];
    const char      *result = "";
    uint32_t         count  = 0;
    for (int row = 0; row < DataTable_GetRowCount(table); row++) {
        if (DataTable_GetString(table, row, "name")[0] != '\0' && ItemMagic__FitsType(tables, table, row, kind->type) &&
            Combat_Random(random, ++count) == 0) {
            result = ItemMagic__GetName(tables, table, row, "name");
        }
    }
    return result;
}

static void ItemMagic__MakeMagic(const MagicTables *tables, const ItemKind *kind, int level, uint32_t *random,
                                 HeroItem *item) {
    int       groups[2];
    int       group_count = 0;
    const int choice      = (int)Combat_Random(random, 3); // A prefix, a suffix or both
    int       rows[2]     = {DATA_TABLE_NOT_FOUND, DATA_TABLE_NOT_FOUND};
    for (int side = 0; side < 2; side++) {
        if (choice == side || choice == 2) {
            rows[side] = ItemMagic__AddAffix(tables, side, kind, level, false, groups, &group_count, random, item);
        }
    }
    if (group_count == 0 && choice != 2) { // Nothing on this side, but maybe on the other one
        const int other = 1 - choice;
        rows[other]     = ItemMagic__AddAffix(tables, other, kind, level, false, groups, &group_count, random, item);
    }
    if (group_count == 0) {
        return;
    }
    const bool prefix = rows[0] != DATA_TABLE_NOT_FOUND;
    const bool suffix = rows[1] != DATA_TABLE_NOT_FOUND;
    item->quality     = ITEM_QUALITY_MAGIC;
    snprintf(item->title, sizeof(item->title), "%s%s%s%s%s",
             prefix ? ItemMagic__GetName(tables, tables->affixes[0], rows[0], "Name") : "", prefix ? " " : "",
             kind->name, suffix ? " " : "",
             suffix ? ItemMagic__GetName(tables, tables->affixes[1], rows[1], "Name") : "");
}

static void ItemMagic__MakeRare(const MagicTables *tables, const ItemKind *kind, int level, uint32_t *random,
                                HeroItem *item) {
    HeroItem  rare = *item;
    int       groups[RARE_AFFIXES_MAX];
    int       group_count = 0;
    int       counts[2]   = {0, 0};
    const int wanted      = RARE_AFFIXES_MIN + (int)Combat_Random(random, RARE_AFFIXES_MAX - RARE_AFFIXES_MIN + 1);
    for (int tries = 0; tries < RARE_AFFIXES_MAX * 2 && group_count < wanted; tries++) {
        const int side = (int)Combat_Random(random, 2);
        if (counts[side] < RARE_AFFIXES_SIDE &&
            ItemMagic__AddAffix(tables, side, kind, level, true, groups, &group_count, random, &rare) !=
                DATA_TABLE_NOT_FOUND) {
            counts[side]++;
        }
    }
    if (group_count < RARE_AFFIXES_MIN) {
        return;
    }
    char first[NAME_LENGTH / 2];
    snprintf(first, sizeof(first), "%s", ItemMagic__PickWord(tables, 0, kind, random));
    rare.quality = ITEM_QUALITY_RARE;
    snprintf(rare.title, sizeof(rare.title), "%s %s", first, ItemMagic__PickWord(tables, 1, kind, random));
    *item = rare;
}

void ItemMagic_Enchant(const MagicTables *tables, const ItemKind *kind, int level, ItemQuality quality,
                       uint32_t *random, HeroItem *item) {
    item->quality        = ITEM_QUALITY_NORMAL;
    item->unidentified   = false;
    item->property_count = 0;
    item->title[0]       = '\0';
    if (quality == ITEM_QUALITY_RARE) {
        ItemMagic__MakeRare(tables, kind, level, random, item);
    }
    if (quality != ITEM_QUALITY_NORMAL && item->quality == ITEM_QUALITY_NORMAL) {
        ItemMagic__MakeMagic(tables, kind, level, random, item);
    }
    item->unidentified = item->quality != ITEM_QUALITY_NORMAL;
}
