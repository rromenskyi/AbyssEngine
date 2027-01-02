#include "ItemMagic.h"
#include "Combat.h"
#include "Skills.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TYPE_DEPTH    8
#define INCLUDED_TYPES    7
#define EXCLUDED_TYPES    5
#define AFFIX_MODS        3
#define RARE_AFFIXES_MIN  3
#define RARE_AFFIXES_MAX  6
#define IMPROVE_TRIES     50
#define RARE_AFFIXES_SIDE 3 // Of prefixes and of suffixes
#define NAME_LENGTH       47
#define DEFAULT_CHARGES   20
#define MAX_CHARGES       255
#define UNIQUE_MODS       10
#define SET_PARTS         6
#define SET_PLAIN_MODS    2 // The others need more parts of the set
#define SET_BONUS_MODS    5
#define SOCKET_CHANCE     4 // One of so many plain items has some
#define GEM_MODS          3
#define TICKS_PER_SECOND  25
#define LOW_WORDS         (ITEM_GRADE_COUNT - ITEM_GRADE_LOW)

// Our own numbers
#define LOW_CHANCE      24 // Percent, less for stronger monsters
#define LOW_CHANCE_MIN  5
#define SUPERIOR_CHANCE 12
#define ETHEREAL_CHANCE 4
#define LOW_PART        70 // Percent of the damage and the defense of others
#define LOW_DURABILITY  40
#define ETHEREAL_PART   140
#define ETHEREAL_LIFE   60
#define ETHEREAL_EASE   8 // Points of strength and dexterity
#define CAST_CHANCE     5 // If the table has none
#define CAST_CHANCE_MAX 95
#define RUNEWORD_MODS   6
#define RUNEWORD_TYPES  6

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

bool ItemMagic_IsCharm(const ItemKind *kind) {
    return strcmp(kind->type, "scha") == 0 || strcmp(kind->type, "mcha") == 0 || strcmp(kind->type, "lcha") == 0;
}

bool ItemMagic_IsPossible(const ItemKind *kind) {
    return (kind->slots != 0 && !kind->quiver) || strcmp(kind->type, "jewl") == 0 || ItemMagic_IsCharm(kind);
}

int ItemMagic_FindClass(const char *code) {
    static const char *const codes[HERO_CLASS_COUNT] = {"ama", "ass", "nec", "bar", "pal", "sor", "dru"};
    int                      result                  = 0;
    while (result < HERO_CLASS_COUNT && strcmp(codes[result], code) != 0) {
        result++;
    }
    return result;
}

bool ItemMagic_IsJewelry(const ItemKind *kind) {
    return strcmp(kind->type, "ring") == 0 || strcmp(kind->type, "amul") == 0 || strcmp(kind->type, "jewl") == 0 ||
           ItemMagic_IsCharm(kind);
}

static int ItemMagic__Roll(int min, int max, uint32_t *random) {
    return max > min ? min + (int)Combat_Random(random, (uint32_t)(max - min) + 1) : min;
}

// Several affixes may change the same thing
static void ItemMagic__Change(HeroItem *item, ItemStat stat, int param, int value) {
    int index = 0;
    while (index < item->property_count &&
           (item->properties[index].stat != stat || item->properties[index].param != param)) {
        index++;
    }
    if (ItemStat_IsCast(stat)) {
        index = item->property_count; // These cannot be added up
    }
    if (index >= ITEM_PROPERTIES_MAX) {
        return;
    }
    if (index == item->property_count) {
        item->properties[item->property_count++] = (ItemProperty){stat, 0, param};
    }
    item->properties[index].value += value;
}

// The tables have the number of charges and the level. Less than one stands for a number that depends on other things.
static bool ItemMagic__AddCharges(HeroItem *item, int skill, int charges, int level) {
    const SkillKind kind = Skills_GetKind(skill);
    if (item->charge_skill != 0 || kind <= SKILL_KIND_PASSIVE || kind == SKILL_KIND_AURA || kind == SKILL_KIND_STRIKE) {
        return false;
    }
    item->charge_skill = skill;
    item->charge_level = level < 1 ? 1 : (level > HERO_SKILL_LEVEL_MAX ? HERO_SKILL_LEVEL_MAX : level);
    item->max_charges  = charges < 1 ? DEFAULT_CHARGES : (charges > MAX_CHARGES ? MAX_CHARGES : charges);
    item->charges      = item->max_charges;
    return true;
}

// Skills that work by themselves have to work without the hero doing anything
static bool ItemMagic__AddCast(HeroItem *item, ItemStat stat, int skill, int chance, int level) {
    const SkillKind kind  = Skills_GetKind(skill);
    const int       often = chance < 1 ? CAST_CHANCE : (chance > CAST_CHANCE_MAX ? CAST_CHANCE_MAX : chance);
    const int       high  = level < 1 ? 1 : (level > ITEM_CHARGE_LEVEL_MAX ? ITEM_CHARGE_LEVEL_MAX : level);
    if (kind != SKILL_KIND_MISSILE && kind != SKILL_KIND_PLACE && kind != SKILL_KIND_AREA && kind != SKILL_KIND_CURSE) {
        return false;
    }
    ItemMagic__Change(item, stat, skill, (often * ITEM_CAST_CHANCE) + high);
    return true;
}

bool ItemMagic_AddProperty(HeroItem *item, const char *code, const char *param, int min, int max, uint32_t *random) {
    // Those that set the lower and the upper end of a damage
    static const struct {
        const char *code;
        ItemStat    min;
        ItemStat    max;
    } ranges[] = {
        {"dmg-norm", ITEM_STAT_MIN_DAMAGE,    ITEM_STAT_MAX_DAMAGE   },
        {"dmg-fire", ITEM_STAT_MIN_FIRE,      ITEM_STAT_MAX_FIRE     },
        {"dmg-cold", ITEM_STAT_MIN_COLD,      ITEM_STAT_MAX_COLD     },
        {"dmg-ltng", ITEM_STAT_MIN_LIGHTNING, ITEM_STAT_MAX_LIGHTNING}
    };
    const int number = (int)strtol(param, NULL, 10);
    for (size_t i = 0; i < sizeof(ranges) / sizeof(ranges[0]); i++) {
        if (strcmp(ranges[i].code, code) == 0) {
            ItemMagic__Change(item, ranges[i].min, 0, min);
            ItemMagic__Change(item, ranges[i].max, 0, max);
            if (ranges[i].min == ITEM_STAT_MIN_COLD) {
                ItemMagic__Change(item, ITEM_STAT_COLD_TIME, 0, number);
            }
            return true;
        }
    }
    if (strcmp(code, "dmg-pois") == 0) {
        ItemMagic__Change(item, ITEM_STAT_MIN_POISON, 0, min);
        ItemMagic__Change(item, ITEM_STAT_MAX_POISON, 0, max);
        ItemMagic__Change(item, ITEM_STAT_POISON_TIME, 0, number);
        return true;
    }
    if (ItemStat_IsCast(ItemStat_Find(code))) {
        return ItemMagic__AddCast(item, ItemStat_Find(code), number, min, max);
    }
    if (strcmp(code, "charged") == 0) {
        return ItemMagic__AddCharges(item, number, min, max);
    }
    if (strcmp(code, "sock") == 0) {
        const int count    = ItemMagic__Roll(min > 0 ? min : number, max, random);
        item->socket_count = count > ITEM_SOCKETS_MAX ? ITEM_SOCKETS_MAX : (count < 0 ? 0 : count);
        return true;
    }
    if (ItemMagic_FindClass(code) != HERO_CLASS_COUNT) {
        ItemMagic__Change(item, ITEM_STAT_CLASS_SKILLS, ItemMagic_FindClass(code), ItemMagic__Roll(min, max, random));
        return true;
    }
    const ItemStat stat = ItemStat_Find(code);
    if (stat == ITEM_STAT_COUNT || stat == ITEM_STAT_MISSING || stat == ITEM_STAT_CLASS_SKILLS) {
        return false;
    }
    if (stat == ITEM_STAT_PAGE_SKILLS) {
        // The table counts the classes in another order
        static const int classes[] = {HERO_CLASS_AMAZON,  HERO_CLASS_SORCERESS, HERO_CLASS_NECROMANCER,
                                      HERO_CLASS_PALADIN, HERO_CLASS_BARBARIAN, HERO_CLASS_DRUID,
                                      HERO_CLASS_ASSASSIN};
        if (number < 0 || number >= (int)(sizeof(classes) / sizeof(classes[0])) * SKILL_PAGES) {
            return false;
        }
        ItemMagic__Change(item, stat, (classes[number / SKILL_PAGES] * SKILL_PAGES) + (number % SKILL_PAGES),
                          ItemMagic__Roll(min, max, random));
    } else if (stat == ITEM_STAT_SKILL) {
        if (Skills_GetKind(number) == SKILL_KIND_MISSING) {
            return false;
        }
        ItemMagic__Change(item, stat, number, ItemMagic__Roll(min, max, random));
    } else if (ItemStat_GetPerLevel(stat) != ITEM_STAT_COUNT) {
        ItemMagic__Change(item, stat, 0, number != 0 ? number : ItemMagic__Roll(min, max, random));
    } else {
        ItemMagic__Change(item, stat, 0, ItemMagic__Roll(min, max, random));
    }
    return true;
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
        // Try it with something that is thrown away
        HeroItem  item   = {0};
        uint32_t  random = 1;
        const int min    = (int)strtol(ItemMagic__GetMod(table, row, i, "min"), NULL, 10);
        const int max    = (int)strtol(ItemMagic__GetMod(table, row, i, "max"), NULL, 10);
        if (!ItemMagic_AddProperty(&item, code, ItemMagic__GetMod(table, row, i, "param"), min, max, &random)) {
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
    for (int i = 1; i <= AFFIX_MODS; i++) {
        const char *code = ItemMagic__GetMod(table, result, i, "code");
        if (code[0] != '\0') {
            ItemMagic_AddProperty(item, code, ItemMagic__GetMod(table, result, i, "param"),
                                  (int)strtol(ItemMagic__GetMod(table, result, i, "min"), NULL, 10),
                                  (int)strtol(ItemMagic__GetMod(table, result, i, "max"), NULL, 10), random);
        }
    }
    const int required   = DataTable_GetInt(table, result, "levelreq");
    item->required_level = required > item->required_level ? required : item->required_level;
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

// Adds a property with columns like "ItemMod1Code" and "ItemMod1Param", or like "I1CodeA" and "I1ParamA"
static bool ItemMagic__AddColumns(const DataTable *table, int row, const char *before, const char *after,
                                  uint32_t *random, HeroItem *item) {
    static const char *const parts[] = {"Code", "Param", "Min", "Max"};
    const char              *values[4];
    for (int i = 0; i < 4; i++) {
        char column[32];
        snprintf(column, sizeof(column), "%s%s%s", before, parts[i], after);
        values[i] = DataTable_GetString(table, row, column);
    }
    if (values[0][0] == '\0') {
        return true;
    }
    return ItemMagic_AddProperty(item, values[0], values[1], (int)strtol(values[2], NULL, 10),
                                 (int)strtol(values[3], NULL, 10), random);
}

static bool ItemMagic__MakeUnique(const MagicTables *tables, const ItemKind *kind, int level, uint32_t *random,
                                  HeroItem *item) {
    const DataTable *table  = tables->uniques;
    int              result = DATA_TABLE_NOT_FOUND;
    uint32_t         count  = 0;
    for (int row = 0; table != NULL && row < DataTable_GetRowCount(table); row++) {
        if (strcmp(DataTable_GetString(table, row, "code"), kind->code) == 0 &&
            DataTable_GetInt(table, row, "completed") != 0 && DataTable_GetInt(table, row, "Level") <= level &&
            Combat_Random(random, ++count) == 0) {
            result = row;
        }
    }
    if (result == DATA_TABLE_NOT_FOUND) {
        return false;
    }
    int missing = 0;
    for (int i = 1; i <= UNIQUE_MODS; i++) {
        char before[16];
        snprintf(before, sizeof(before), "ItemMod%d", i);
        missing += !ItemMagic__AddColumns(table, result, before, "", random, item);
    }
    if (missing > 0) {
        ItemMagic__Change(item, ITEM_STAT_MISSING, 0, missing);
    }
    item->quality        = ITEM_QUALITY_UNIQUE;
    item->origin         = result;
    item->required_level = DataTable_GetInt(table, result, "LevelReq");
    snprintf(item->title, sizeof(item->title), "%s", ItemMagic__GetName(tables, table, result, "name"));
    return true;
}

static const char *ItemMagic__GetPart(const DataTable *sets, int row, int part, const char *name) {
    char column[32];
    snprintf(column, sizeof(column), "Item%d%s", part, name);
    return DataTable_GetString(sets, row, column);
}

static bool ItemMagic__MakeSet(const MagicTables *tables, const ItemKind *kind, int level, uint32_t *random,
                               HeroItem *item) {
    const DataTable *sets   = tables->sets;
    int              origin = 0;
    uint32_t         count  = 0;
    for (int row = 0; sets != NULL && row < DataTable_GetRowCount(sets); row++) {
        for (int part = 1; part <= SET_PARTS && DataTable_GetInt(sets, row, "level") <= level; part++) {
            if (strcmp(ItemMagic__GetPart(sets, row, part, ""), kind->code) == 0 &&
                Combat_Random(random, ++count) == 0) {
                origin = (row * 10) + part;
            }
        }
    }
    if (count == 0) {
        return false;
    }
    char before[8];
    int  missing = 0;
    snprintf(before, sizeof(before), "I%d", origin % 10);
    for (int i = 1; i <= SET_PLAIN_MODS; i++) {
        char after[4];
        snprintf(after, sizeof(after), "%d", i);
        missing += !ItemMagic__AddColumns(sets, origin / 10, before, after, random, item);
    }
    if (missing > 0) {
        ItemMagic__Change(item, ITEM_STAT_MISSING, 0, missing);
    }
    // The table does not spell this column the same way for all parts
    const char *required = ItemMagic__GetPart(sets, origin / 10, origin % 10, " Lvlreq");
    if (required[0] == '\0') {
        required = ItemMagic__GetPart(sets, origin / 10, origin % 10, " LvlReq");
    }
    const char *name     = ItemMagic__GetPart(sets, origin / 10, origin % 10, " Suffix");
    item->quality        = ITEM_QUALITY_SET;
    item->origin         = origin;
    item->required_level = (int)strtol(required, NULL, 10);
    snprintf(item->title, sizeof(item->title), "%s", tables->translate == NULL ? name : tables->translate(name, name));
    return true;
}

const char *ItemMagic_GetSetName(const MagicTables *tables, const HeroItem *item) {
    return item->quality == ITEM_QUALITY_SET && tables->sets != NULL
               ? ItemMagic__GetName(tables, tables->sets, item->origin / 10, "Name")
               : "";
}

static int ItemMagic__CountParts(const HeroItem *const *worn, int count, int set) {
    unsigned parts  = 0;
    int      result = 0;
    for (int i = 0; i < count; i++) {
        const unsigned part = 1U << (worn[i]->origin % 10);
        if (worn[i]->quality == ITEM_QUALITY_SET && worn[i]->origin / 10 == set && (parts & part) == 0) {
            parts |= part;
            result++;
        }
    }
    return result;
}

void ItemMagic_GetSetBonus(const MagicTables *tables, const HeroItem *const *worn, int count, HeroItem *bonus) {
    uint32_t         random = 1; // The values of these have no range, or start in the middle of it
    const DataTable *sets   = tables->sets;
    memset(bonus, 0, sizeof(*bonus));
    for (int i = 0; sets != NULL && i < count; i++) {
        const int set    = worn[i]->origin / 10;
        const int parts  = ItemMagic__CountParts(worn, count, set);
        bool      repeat = false; // The bonuses of the set count once
        if (worn[i]->quality != ITEM_QUALITY_SET) {
            continue;
        }
        for (int k = 0; k < i; k++) {
            repeat |= worn[k]->quality == ITEM_QUALITY_SET && worn[k]->origin / 10 == set;
        }
        char before[8];
        char after[4];
        snprintf(before, sizeof(before), "I%d", worn[i]->origin % 10);
        for (int k = 0; k < parts - 1 && k < SET_BONUS_MODS; k++) {
            snprintf(after, sizeof(after), "%c", 'A' + k);
            ItemMagic__AddColumns(sets, set, before, after, &random, bonus);
        }
        for (int k = 2; !repeat && k <= parts; k++) {
            snprintf(after, sizeof(after), "%d", k);
            ItemMagic__AddColumns(sets, set, "P", after, &random, bonus);
        }
        const bool complete = parts > 1 && parts >= DataTable_GetInt(sets, set, "NumItems");
        for (int k = 1; !repeat && complete && k <= SET_PARTS; k++) {
            snprintf(after, sizeof(after), "%d", k);
            ItemMagic__AddColumns(sets, set, "F", after, &random, bonus);
        }
    }
}

int ItemMagic_GetMaxDurability(const ItemKind *kind, const HeroItem *item) {
    int percent = 100;
    int more    = 0;
    for (int i = 0; i < item->property_count; i++) {
        const ItemProperty *property = &item->properties[i];
        if (property->stat == ITEM_STAT_INDESTRUCTIBLE) {
            return 0;
        }
        percent += property->stat == ITEM_STAT_DURABILITY_PERCENT ? property->value : 0;
        more    += property->stat == ITEM_STAT_DURABILITY ? property->value : 0;
    }
    const int durability = ItemMagic_GetForm(kind, item).durability;
    return durability <= 0 ? 0 : (durability * percent / 100) + more;
}

static int ItemMagic__Scale(int value, int percent) {
    const int result = value * percent / 100;
    return value > 0 && result < 1 ? 1 : result;
}

ItemKind ItemMagic_GetForm(const ItemKind *kind, const HeroItem *item) {
    ItemKind  result  = *kind;
    const int part    = item->ethereal ? ETHEREAL_PART : (item->grade >= ITEM_GRADE_LOW ? LOW_PART : 100);
    const int life    = item->ethereal ? ETHEREAL_LIFE : (item->grade >= ITEM_GRADE_LOW ? LOW_DURABILITY : 100);
    const int ease    = item->ethereal ? ETHEREAL_EASE : 0;
    int      *parts[] = {&result.min_damage, &result.max_damage, &result.min_throw, &result.max_throw, &result.defense};
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        *parts[i] = ItemMagic__Scale(*parts[i], part);
    }
    result.durability         = ItemMagic__Scale(result.durability, life);
    result.required_strength  = result.required_strength > ease ? result.required_strength - ease : 0;
    result.required_dexterity = result.required_dexterity > ease ? result.required_dexterity - ease : 0;
    return result;
}

// The columns of the table of superior items, the most special ones first
static const char *ItemMagic__GetSuperiorColumn(const MagicTables *tables, const ItemKind *kind) {
    static const char *const columns[][2] = {
        {"shld", "shield" },
        {"scep", "scepter"},
        {"wand", "wand"   },
        {"staf", "staff"  },
        {"miss", "bow"    },
        {"thro", "thrown" },
        {"boot", "boots"  },
        {"glov", "gloves" },
        {"belt", "belt"   },
        {"armo", "armor"  },
        {"weap", "weapon" }
    };
    for (size_t i = 0; i < sizeof(columns) / sizeof(columns[0]); i++) {
        if (ItemMagic_IsOfType(tables->types, kind->type, columns[i][0])) {
            return columns[i][1];
        }
    }
    return NULL;
}

static void ItemMagic__MakeSuperior(const MagicTables *tables, const ItemKind *kind, uint32_t *random, HeroItem *item) {
    const DataTable *table  = tables->superior;
    const char      *column = table == NULL ? NULL : ItemMagic__GetSuperiorColumn(tables, kind);
    int              result = DATA_TABLE_NOT_FOUND;
    uint32_t         count  = 0;
    for (int row = 0; column != NULL && row < DataTable_GetRowCount(table); row++) {
        if (DataTable_GetInt(table, row, column) != 0 && ItemMagic__Works(table, row) &&
            Combat_Random(random, ++count) == 0) {
            result = row;
        }
    }
    if (result == DATA_TABLE_NOT_FOUND) {
        return;
    }
    item->grade = ITEM_GRADE_SUPERIOR;
    for (int i = 1; i <= 2; i++) {
        const char *code = ItemMagic__GetMod(table, result, i, "code");
        if (code[0] != '\0') {
            ItemMagic_AddProperty(item, code, ItemMagic__GetMod(table, result, i, "param"),
                                  (int)strtol(ItemMagic__GetMod(table, result, i, "min"), NULL, 10),
                                  (int)strtol(ItemMagic__GetMod(table, result, i, "max"), NULL, 10), random);
        }
    }
}

void ItemMagic_SetForm(const MagicTables *tables, const ItemKind *kind, int level, uint32_t *random, HeroItem *item) {
    if (!ItemMagic_IsPossible(kind) || ItemMagic_IsJewelry(kind) || (!kind->weapon && kind->defense <= 0)) {
        return;
    }
    if (item->quality == ITEM_QUALITY_NORMAL && item->title[0] == '\0') {
        const int bad  = LOW_CHANCE - (level / 2) > LOW_CHANCE_MIN ? LOW_CHANCE - (level / 2) : LOW_CHANCE_MIN;
        const int roll = (int)Combat_Random(random, 100);
        if (roll < bad) {
            item->grade        = (ItemGrade)(ITEM_GRADE_LOW + (int)Combat_Random(random, LOW_WORDS));
            item->socket_count = 0;
        } else if (roll < bad + SUPERIOR_CHANCE) {
            ItemMagic__MakeSuperior(tables, kind, random, item);
        }
    }
    // Sets have to last, and what never breaks would only be better
    item->ethereal = item->grade < ITEM_GRADE_LOW && item->quality != ITEM_QUALITY_SET &&
                     ItemMagic_GetMaxDurability(kind, item) > 0 && Combat_Random(random, 100) < ETHEREAL_CHANCE;
}

void ItemMagic_DescribeName(const MagicTables *tables, const ItemKind *kind, const HeroItem *item, char *text,
                            size_t size) {
    static const char *const words[LOW_WORDS] = {"Crude", "Cracked", "Damaged", "Low Quality"};
    const bool               known            = !item->unidentified && item->title[0] != '\0';
    const char              *word             = "";
    if (item->grade == ITEM_GRADE_SUPERIOR) {
        word = tables->translate == NULL ? "Superior" : tables->translate("Hiquality", "Superior");
    } else if (item->grade >= ITEM_GRADE_LOW) {
        const int row = item->grade - ITEM_GRADE_LOW;
        word          = tables->low != NULL && row < DataTable_GetRowCount(tables->low)
                            ? ItemMagic__GetName(tables, tables->low, row, "Name")
                            : words[row];
    }
    snprintf(text, size, "%s%s%s%s%s", item->maker, item->maker[0] == '\0' ? "" : "'s ", known ? "" : word,
             known || word[0] == '\0' ? "" : " ", known ? item->title : kind->name);
}

void ItemMagic_AddPoison(const HeroItem *item, double *min, double *max, int *milliseconds) {
    int parts[3] = {0, 0, 0};
    for (int i = 0; i < item->property_count; i++) {
        const int part = (int)item->properties[i].stat - ITEM_STAT_MIN_POISON;
        if (part >= 0 && part < 3) {
            parts[part] += item->properties[i].value;
        }
    }
    const double ticks  = parts[2] > 0 ? parts[2] : TICKS_PER_SECOND;
    const int    time   = (int)(ticks * 1000 / TICKS_PER_SECOND);
    *min               += parts[0] * ticks / 256;
    *max               += (parts[1] > parts[0] ? parts[1] : parts[0]) * ticks / 256;
    *milliseconds       = parts[0] + parts[1] > 0 && time > *milliseconds ? time : *milliseconds;
}

void ItemMagic_AddSockets(const ItemKind *kind, uint32_t *random, HeroItem *item) {
    const int max = kind->max_sockets > ITEM_SOCKETS_MAX ? ITEM_SOCKETS_MAX : kind->max_sockets;
    if (item->quality == ITEM_QUALITY_NORMAL && !ItemMagic_IsJewelry(kind) && max > 0 &&
        Combat_Random(random, SOCKET_CHANCE) == 0) {
        item->socket_count = 1 + (int)Combat_Random(random, (uint32_t)max);
    }
}

bool ItemMagic_DrillSockets(const ItemKind *kind, uint32_t *random, HeroItem *item) {
    const int max = kind->max_sockets > ITEM_SOCKETS_MAX ? ITEM_SOCKETS_MAX : kind->max_sockets;
    if (max <= 0 || item->socket_count > 0 || item->unidentified || item->grade >= ITEM_GRADE_LOW ||
        ItemMagic_IsJewelry(kind)) {
        return false;
    }
    const bool plain = item->quality == ITEM_QUALITY_NORMAL || item->quality == ITEM_QUALITY_MAGIC;
    item->socket_count =
        plain ? 1 + (int)Combat_Random(random,
                                       (uint32_t)(item->quality == ITEM_QUALITY_MAGIC ? (max < 2 ? max : 2) : max))
              : 1;
    return true;
}

// Runes only make a word in plain items that have no other sockets
static void ItemMagic__FindRuneword(const MagicTables *tables, const ItemKind *kind, HeroItem *item) {
    const DataTable *table = tables->runewords;
    if (table == NULL || item->quality != ITEM_QUALITY_NORMAL || item->gem_count < item->socket_count) {
        return;
    }
    for (int row = 0; row < DataTable_GetRowCount(table); row++) {
        bool matches = DataTable_GetInt(table, row, "complete") != 0 &&
                       ItemMagic__MatchesAny(tables, table, row, "itype", RUNEWORD_TYPES, kind->type) &&
                       !ItemMagic__MatchesAny(tables, table, row, "etype", 3, kind->type);
        for (int i = 0; matches && i < ITEM_SOCKETS_MAX; i++) {
            char column[8];
            snprintf(column, sizeof(column), "Rune%d", i + 1);
            matches = strcmp(DataTable_GetString(table, row, column), i < item->gem_count ? item->gems[i] : "") == 0;
        }
        if (!matches) {
            continue;
        }
        uint32_t random  = (uint32_t)row + 1;
        int      missing = 0;
        for (int i = 1; i <= RUNEWORD_MODS; i++) {
            char after[4];
            snprintf(after, sizeof(after), "%d", i);
            missing += !ItemMagic__AddColumns(table, row, "T1", after, &random, item);
        }
        if (missing > 0) {
            ItemMagic__Change(item, ITEM_STAT_MISSING, 0, missing);
        }
        snprintf(item->title, sizeof(item->title), "%s", DataTable_GetString(table, row, "Rune Name"));
        return;
    }
}

bool ItemMagic_Insert(const MagicTables *tables, const ItemKind *kind, HeroItem *item, const ItemKind *gem_kind,
                      const HeroItem *gem) {
    static const char *const effects[] = {"weapon", "helm", "shield"};
    if (!gem_kind->socketable || gem->unidentified || item->unidentified || item->gem_count >= item->socket_count ||
        item->gem_count >= ITEM_SOCKETS_MAX) {
        return false;
    }
    const int row =
        tables->gems == NULL ? DATA_TABLE_NOT_FOUND : DataTable_FindRowByText(tables->gems, "code", gem_kind->code);
    uint32_t random = 1;
    if (row != DATA_TABLE_NOT_FOUND) {
        const int effect = kind->socket_effect < 0 || kind->socket_effect > 2 ? 0 : kind->socket_effect;
        for (int i = 1; i <= GEM_MODS; i++) {
            char before[16];
            snprintf(before, sizeof(before), "%sMod%d", effects[effect], i);
            ItemMagic__AddColumns(tables->gems, row, before, "", &random, item);
        }
    }
    for (int i = 0; i < gem->property_count; i++) { // Of a jewel
        ItemMagic__Change(item, gem->properties[i].stat, gem->properties[i].param, gem->properties[i].value);
    }
    const int required =
        gem_kind->required_level > gem->required_level ? gem_kind->required_level : gem->required_level;
    item->required_level = required > item->required_level ? required : item->required_level;
    snprintf(item->gems[item->gem_count++], sizeof(item->gems[0]), "%s", gem_kind->code);
    ItemMagic__FindRuneword(tables, kind, item);
    return true;
}

HeroItem ItemMagic_PreviewGem(const MagicTables *tables, const ItemKind *gem_kind, SocketUse use) {
    const ItemKind kind   = {.socket_effect = (int)use};
    const HeroItem gem    = {0};
    MagicTables    simple = *tables;
    HeroItem       result = {.socket_count = 1};
    simple.runewords      = NULL; // One rune alone says nothing
    ItemMagic_Insert(&simple, &kind, &result, gem_kind, &gem);
    return result;
}

void ItemMagic_Enchant(const MagicTables *tables, const ItemKind *kind, int level, ItemQuality quality,
                       uint32_t *random, HeroItem *item) {
    const int quantity = item->quantity;
    memset(item, 0, sizeof(*item));
    item->quantity = quantity;
    snprintf(item->code, sizeof(item->code), "%s", kind->code);
    if (quality == ITEM_QUALITY_NORMAL ||
        (quality == ITEM_QUALITY_UNIQUE && ItemMagic__MakeUnique(tables, kind, level, random, item)) ||
        (quality == ITEM_QUALITY_SET && ItemMagic__MakeSet(tables, kind, level, random, item))) {
        item->unidentified = quality != ITEM_QUALITY_NORMAL;
        return;
    }
    if (quality >= ITEM_QUALITY_RARE) {
        ItemMagic__MakeRare(tables, kind, level, random, item);
    }
    if (item->quality == ITEM_QUALITY_NORMAL) {
        ItemMagic__MakeMagic(tables, kind, level, random, item);
    }
    item->unidentified = item->quality != ITEM_QUALITY_NORMAL;
}

bool ItemMagic_Improve(const MagicTables *tables, const ItemKind *kind, int level, ItemQuality quality,
                       uint32_t *random, HeroItem *item) {
    HeroItem result = {.quantity = item->quantity};
    for (int tries = 0; tries < IMPROVE_TRIES && result.quality != quality; tries++) {
        ItemMagic_Enchant(tables, kind, level, quality, random, &result);
    }
    if (result.quality != quality) {
        return false;
    }
    result.place    = item->place;
    result.x        = item->x;
    result.y        = item->y;
    result.ethereal = item->ethereal;
    result.wear     = item->wear;
    snprintf(result.maker, sizeof(result.maker), "%s", item->maker);
    *item = result;
    return true;
}
