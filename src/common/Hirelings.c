#include "Hirelings.h"
#include "Combat.h"
#include <string.h>

// The table says how much life, defense and damage they have. The rest is our own choice
#define LEVELS_BEHIND    2
#define MIN_LEVEL        3 // The table begins there
#define LEVEL_PRICE      10
#define REVIVAL_PRICE    15
#define MAX_PRICE        50000
#define DAMAGE_UNIT      8 // The gain of damage in the table is in parts of a point
#define FIRST_ATTACK     20
#define LEVEL_ATTACK     12
#define ATTRIBUTE_UNIT   8 // The same for attributes
#define LEVEL_STAT_UNIT  8 // And for what items give with each level
#define TICKS_PER_SECOND 25
#define SHOT_PAUSE       900 // Milliseconds
#define HEALING_TIME     60  // Seconds until all of the life is back
#define ELEMENT_DAMAGE   2   // Of the special arrow at the first level
#define ELEMENT_SPREAD   3
#define CHILL_TIME       2500

static const char *const kind_names[HIRELING_KIND_COUNT] = {
    [HIRELING_KIND_FIRE] = "Fire - Normal", [HIRELING_KIND_COLD] = "Ice - Normal"};

// Each row is good for the levels up to the next one
static int Hirelings__FindRow(const DataTable *table, const HeroHireling *hireling) {
    int result = DATA_TABLE_NOT_FOUND;
    for (int row = 0; row < DataTable_GetRowCount(table); row++) {
        if (DataTable_GetInt(table, row, "Act") != 1 ||
            strcmp(DataTable_GetString(table, row, "SubType"), kind_names[hireling->kind]) != 0) {
            continue;
        }
        const int level = DataTable_GetInt(table, row, "Level");
        if (result == DATA_TABLE_NOT_FOUND ||
            (level <= hireling->level && level > DataTable_GetInt(table, result, "Level"))) {
            result = row;
        }
    }
    return result;
}

static int64_t Hirelings__GetNeeded(const DataTable *table, const HeroHireling *hireling, int level) {
    const int rate = DataTable_GetInt(table, Hirelings__FindRow(table, hireling), "Exp/Lvl");
    return (int64_t)(rate < 1 ? 1 : rate) * level * level * level;
}

HeroHireling Hirelings_Roll(const DataTable *table, int hero_level, uint32_t *random) {
    HeroHireling result = {.name = 1 + (int)Combat_Random(random, HIRELING_NAME_COUNT),
                           .kind = (HirelingKind)Combat_Random(random, HIRELING_KIND_COUNT)};
    const int    level  = hero_level - (int)Combat_Random(random, LEVELS_BEHIND + 1);
    result.level        = level < MIN_LEVEL ? MIN_LEVEL : (level > HIRELING_MAX_LEVEL ? HIRELING_MAX_LEVEL : level);
    result.experience   = Hirelings__GetNeeded(table, &result, result.level);
    return result;
}

int Hirelings_GetPrice(const DataTable *table, const HeroHireling *hireling) {
    const int result = DataTable_GetInt(table, Hirelings__FindRow(table, hireling), "Gold") +
                       (hireling->level * hireling->level * LEVEL_PRICE);
    return result > MAX_PRICE ? MAX_PRICE : result;
}

int Hirelings_GetRevivalPrice(const HeroHireling *hireling) {
    const int result = hireling->level * hireling->level * REVIVAL_PRICE;
    return result > MAX_PRICE ? MAX_PRICE : result;
}

static int Hirelings__GetAttribute(const DataTable *table, const HeroHireling *hireling, const char *first,
                                   const char *gain) {
    const int row    = Hirelings__FindRow(table, hireling);
    const int levels = hireling->level - DataTable_GetInt(table, row, "Level");
    return DataTable_GetInt(table, row, first) +
           ((levels < 0 ? 0 : levels) * DataTable_GetInt(table, row, gain) / ATTRIBUTE_UNIT);
}

int Hirelings_GetStrength(const DataTable *table, const HeroHireling *hireling) {
    return Hirelings__GetAttribute(table, hireling, "Str", "Str/Lvl");
}

int Hirelings_GetDexterity(const DataTable *table, const HeroHireling *hireling) {
    return Hirelings__GetAttribute(table, hireling, "Dex", "Dex/Lvl");
}

static int Hirelings__SumStat(const InventoryItem *const *items, int count, ItemStat stat, int level) {
    int result = 0;
    for (int i = 0; i < count; i++) {
        for (int k = 0; k < items[i]->saved.property_count; k++) {
            const ItemProperty *property = &items[i]->saved.properties[k];
            if (property->stat == stat) {
                result += property->value;
            } else if (ItemStat_GetPerLevel(property->stat) == stat) {
                result += property->value * level / LEVEL_STAT_UNIT;
            }
        }
    }
    return result;
}

// What the bow and the armor add
static void Hirelings__UseItems(Summon *summon, const DataTable *table, const HeroHireling *hireling,
                                const InventoryItem *const *items, int count) {
    const int level = hireling->level;
    const int strength =
        Hirelings_GetStrength(table, hireling) + Hirelings__SumStat(items, count, ITEM_STAT_STRENGTH, level);
    const int dexterity =
        Hirelings_GetDexterity(table, hireling) + Hirelings__SumStat(items, count, ITEM_STAT_DEXTERITY, level);
    for (int i = 0; i < count; i++) {
        const ItemKind *kind = items[i]->kind;
        summon->defense +=
            kind->defense * (100 + Hirelings__SumStat(&items[i], 1, ITEM_STAT_DEFENSE_PERCENT, level)) / 100;
        if (kind->weapon) {
            const AttributeDamage added =
                Combat_GetAttributeDamage(strength, kind->strength_bonus, dexterity, kind->dexterity_bonus);
            const int percent = 100 + added.percent + Hirelings__SumStat(&items[i], 1, ITEM_STAT_DAMAGE_PERCENT, level);
            summon->min_damage += (kind->min_damage * percent / 100) + added.min;
            summon->max_damage += (kind->max_damage * percent / 100) + added.max;
        }
    }
    summon->defense       += Hirelings__SumStat(items, count, ITEM_STAT_DEFENSE, level);
    summon->life          += Hirelings__SumStat(items, count, ITEM_STAT_LIFE, level);
    summon->life          += summon->life * Hirelings__SumStat(items, count, ITEM_STAT_LIFE_PERCENT, level) / 100;
    summon->attack        += Hirelings__SumStat(items, count, ITEM_STAT_ATTACK, level);
    summon->attack        += summon->attack * Hirelings__SumStat(items, count, ITEM_STAT_ATTACK_PERCENT, level) / 100;
    summon->min_damage    += Hirelings__SumStat(items, count, ITEM_STAT_MIN_DAMAGE, level);
    summon->max_damage    += Hirelings__SumStat(items, count, ITEM_STAT_MAX_DAMAGE, level);
    summon->thorns_points  = Hirelings__SumStat(items, count, ITEM_STAT_THORNS, level);
    const int speed        = Hirelings__SumStat(items, count, ITEM_STAT_ATTACK_SPEED, level);
    summon->pause          = SHOT_PAUSE * 100 / (100 + (speed < 0 ? 0 : speed));

    Hit *hit                     = &summon->hit;
    hit->min[ELEMENT_FIRE]      += Hirelings__SumStat(items, count, ITEM_STAT_MIN_FIRE, level);
    hit->max[ELEMENT_FIRE]      += Hirelings__SumStat(items, count, ITEM_STAT_MAX_FIRE, level);
    hit->min[ELEMENT_COLD]      += Hirelings__SumStat(items, count, ITEM_STAT_MIN_COLD, level);
    hit->max[ELEMENT_COLD]      += Hirelings__SumStat(items, count, ITEM_STAT_MAX_COLD, level);
    hit->min[ELEMENT_LIGHTNING] += Hirelings__SumStat(items, count, ITEM_STAT_MIN_LIGHTNING, level);
    hit->max[ELEMENT_LIGHTNING] += Hirelings__SumStat(items, count, ITEM_STAT_MAX_LIGHTNING, level);
    hit->chill         = Hirelings__SumStat(items, count, ITEM_STAT_COLD_TIME, level) * 1000 / TICKS_PER_SECOND;
    hit->critical      = Hirelings__SumStat(items, count, ITEM_STAT_DOUBLE_DAMAGE, level);
    hit->undead_damage = Hirelings__SumStat(items, count, ITEM_STAT_UNDEAD_DAMAGE, level);
    hit->undead_attack = Hirelings__SumStat(items, count, ITEM_STAT_UNDEAD_ATTACK, level);
    hit->push          = Hirelings__SumStat(items, count, ITEM_STAT_KNOCKBACK, level) > 0 ? 1 : 0;
}

Summon Hirelings_GetSummon(const DataTable *table, const HeroHireling *hireling, const InventoryItem *const *items,
                           int count) {
    const int     row     = Hirelings__FindRow(table, hireling);
    const int     gain    = hireling->level - DataTable_GetInt(table, row, "Level");
    const int     levels  = gain < 0 ? 0 : gain;
    const int     more    = levels * DataTable_GetInt(table, row, "Dmg/Lvl") / DAMAGE_UNIT;
    const bool    cold    = hireling->kind == HIRELING_KIND_COLD;
    const Element element = cold ? ELEMENT_COLD : ELEMENT_FIRE;
    Summon        result  = {.skill = HIRELING_SKILL,
                             .name  = "RogueHireling",
                             .limit = 1,
                             .pack  = 1,
                             .group = HIRELING_SKILL,
                             .level = hireling->level,
                             .life = DataTable_GetInt(table, row, "HP") + (levels * DataTable_GetInt(table, row, "HP/Lvl")),
                             .defense =
                                 DataTable_GetInt(table, row, "Defense") + (levels * DataTable_GetInt(table, row, "Def/Lvl")),
                             .attack         = FIRST_ATTACK + (hireling->level * LEVEL_ATTACK),
                             .min_damage     = DataTable_GetInt(table, row, "Dmg-Min") + more,
                             .max_damage     = DataTable_GetInt(table, row, "Dmg-Max") + more,
                             .shot           = SUMMON_SHOT_ARROW,
                             .shot_count     = 1,
                             .pause          = SHOT_PAUSE,
                             .archer         = true,
                             .special        = cold ? SUMMON_SHOT_COLD_ARROW : SUMMON_SHOT_FIRE_ARROW,
                             .special_chance = DataTable_GetInt(table, row, "Chance2") +
                                               (levels * DataTable_GetInt(table, row, "ChancePerLevel2"))};
    Hirelings__UseItems(&result, table, hireling, items, count);
    result.hit.weapon                = true;
    result.hit.fighter               = (Fighter){.level         = hireling->level,
                                                 .attack_rating = result.attack,
                                                 .min_damage    = result.min_damage,
                                                 .max_damage    = result.max_damage};
    result.special_hit               = result.hit;
    result.special_hit.min[element] += ELEMENT_DAMAGE + (hireling->level / 2);
    result.special_hit.max[element] += ELEMENT_DAMAGE + ELEMENT_SPREAD + (hireling->level / 2);
    result.special_hit.chill        += cold ? CHILL_TIME : 0;
    result.dressed                   = true;
    result.look                      = HeroLook_CreateHireling(items, count);
    result.regeneration              = (double)result.life / HEALING_TIME;
    return result;
}

bool Hirelings_AddExperience(const DataTable *table, HeroHireling *hireling, int experience, int hero_level) {
    const int old         = hireling->level;
    hireling->experience += experience;
    while (hireling->level < hero_level && hireling->level < HIRELING_MAX_LEVEL &&
           hireling->experience >= Hirelings__GetNeeded(table, hireling, hireling->level + 1)) {
        hireling->level++;
    }
    return hireling->level > old;
}
