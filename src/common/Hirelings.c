#include "Hirelings.h"
#include "Combat.h"
#include "ItemMagic.h"
#include <stdio.h>
#include <string.h>

// The table says how much life, defense and damage they have. The rest is our own choice
#define LEVELS_BEHIND    2
#define AURA_PERCENT     35 // Of the guards, and for each level
#define AURA_GAIN        2
#define AURA_LIFE        0.5 // Points per second
#define AURA_LIFE_GAIN   0.08
#define JAB_PART         160 // Percent of the damage of a blow
#define JAB_CHANCE       45
#define BASH_PART        150
#define BASH_CHANCE      35
#define BASH_STUN        900 // Milliseconds
#define SPELL_PAUSE      1300
#define SPELL_DAMAGE     3 // Of the wolves, and for each level
#define SPELL_GAIN       0.9
#define SPELL_SPREAD     1.6
#define SPECIAL_PART     1.7 // Of their stronger spell
#define SPECIAL_CHANCE   30
#define SPELL_BOLTS      3
#define WOLF_CHILL       3000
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

static const struct {
    int         act;
    const char *name;    // In the table
    const char *monster; // In that of the monsters
    const char *text;    // The key of the names, with the number
    int         first;   // Before the first one
    int         count;
    const char *trade;
} kinds[HIRELING_KIND_COUNT] = {
    [HIRELING_KIND_FIRE]           = {1, "Fire - Normal", "RogueHireling", "merc%02d", 0,   41, "Fire Arrow" },
    [HIRELING_KIND_COLD]           = {1, "Ice - Normal",  "RogueHireling", "merc%02d", 0,   41, "Cold Arrow" },
    [HIRELING_KIND_PRAYER]         = {2, "Comb-Normal",   "Guard",         "merca%d",  200, 21, "Prayer"     },
    [HIRELING_KIND_DEFIANCE]       = {2, "Def-Normal",    "Guard",         "merca%d",  200, 21, "Defiance"   },
    [HIRELING_KIND_AIM]            = {2, "Off-Normal",    "Guard",         "merca%d",  200, 21, "Blessed Aim"},
    [HIRELING_KIND_WOLF_FIRE]      = {3, "Fire-Normal",   "Iron Wolf",     "merca%d",  221, 20, "Fire"       },
    [HIRELING_KIND_WOLF_COLD]      = {3, "Cold-Normal",   "Iron Wolf",     "merca%d",  221, 20, "Cold"       },
    [HIRELING_KIND_WOLF_LIGHTNING] = {3, "Ltng-Normal",   "Iron Wolf",     "merca%d",  221, 20, "Lightning"  },
    [HIRELING_KIND_BARBARIAN]      = {5, "1hs-Normal",    "Act5Hireling",  "MercX%d",  100, 67, "Bash, Stun" },
};

HirelingOrigin Hirelings_GetOrigin(HirelingKind kind) {
    return kinds[kind].act == 1   ? HIRELING_ORIGIN_ROGUES
           : kinds[kind].act == 2 ? HIRELING_ORIGIN_GUARDS
           : kinds[kind].act == 3 ? HIRELING_ORIGIN_WOLVES
                                  : HIRELING_ORIGIN_BARBARIANS;
}

void Hirelings_GetNameKey(const HeroHireling *hireling, char *text, size_t size) {
    const int number = hireling->name > kinds[hireling->kind].count ? 1 : hireling->name;
    snprintf(text, size, kinds[hireling->kind].text, kinds[hireling->kind].first + number);
}

const char *Hirelings_GetTrade(HirelingKind kind) { return kinds[kind].trade; }

// Each row is good for the levels up to the next one
static int Hirelings__FindRow(const DataTable *table, const HeroHireling *hireling) {
    int result = DATA_TABLE_NOT_FOUND;
    for (int row = 0; row < DataTable_GetRowCount(table); row++) {
        if (DataTable_GetInt(table, row, "Act") != kinds[hireling->kind].act ||
            strcmp(DataTable_GetString(table, row, "SubType"), kinds[hireling->kind].name) != 0) {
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

int Hirelings_GetFirstLevel(const DataTable *table, HirelingKind kind) {
    const HeroHireling beginner = {.kind = kind};
    const int          row      = Hirelings__FindRow(table, &beginner);
    return row == DATA_TABLE_NOT_FOUND ? HIRELING_MAX_LEVEL : DataTable_GetInt(table, row, "Level");
}

HeroHireling Hirelings_RollKind(const DataTable *table, HirelingKind kind, int hero_level, uint32_t *random) {
    HeroHireling result = {.name = 1 + (int)Combat_Random(random, (uint32_t)kinds[kind].count), .kind = kind};
    const int    level  = hero_level - (int)Combat_Random(random, LEVELS_BEHIND + 1);
    const int    first  = Hirelings_GetFirstLevel(table, kind);
    result.level        = level < first ? first : (level > HIRELING_MAX_LEVEL ? HIRELING_MAX_LEVEL : level);
    result.experience   = Hirelings__GetNeeded(table, &result, result.level);
    return result;
}

HeroHireling Hirelings_Roll(const DataTable *table, int hero_level, uint32_t *random) {
    return Hirelings_RollKind(table, (HirelingKind)Combat_Random(random, HIRELING_KIND_COLD + 1), hero_level, random);
}

void Hirelings_AddAura(const HeroHireling *hireling, SkillBonuses *bonuses) {
    const int percent = AURA_PERCENT + (hireling->level * AURA_GAIN);
    if (hireling->kind == HIRELING_KIND_PRAYER) {
        bonuses->life_recovery += AURA_LIFE + (hireling->level * AURA_LIFE_GAIN);
    } else if (hireling->kind == HIRELING_KIND_DEFIANCE) {
        bonuses->defense += percent;
    } else if (hireling->kind == HIRELING_KIND_AIM) {
        bonuses->attack += percent;
    }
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
        const ItemKind  form = ItemMagic_GetForm(items[i]->kind, &items[i]->saved);
        const ItemKind *kind = &form;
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
    summon->pause          = summon->pause * 100 / (100 + (speed < 0 ? 0 : speed));

    Hit *hit                     = &summon->hit;
    hit->min[ELEMENT_FIRE]      += Hirelings__SumStat(items, count, ITEM_STAT_MIN_FIRE, level);
    hit->max[ELEMENT_FIRE]      += Hirelings__SumStat(items, count, ITEM_STAT_MAX_FIRE, level);
    hit->min[ELEMENT_COLD]      += Hirelings__SumStat(items, count, ITEM_STAT_MIN_COLD, level);
    hit->max[ELEMENT_COLD]      += Hirelings__SumStat(items, count, ITEM_STAT_MAX_COLD, level);
    hit->min[ELEMENT_LIGHTNING] += Hirelings__SumStat(items, count, ITEM_STAT_MIN_LIGHTNING, level);
    hit->max[ELEMENT_LIGHTNING] += Hirelings__SumStat(items, count, ITEM_STAT_MAX_LIGHTNING, level);
    hit->chill        = Hirelings__SumStat(items, count, ITEM_STAT_COLD_TIME, level) * 1000 / TICKS_PER_SECOND;
    hit->critical     = Hirelings__SumStat(items, count, ITEM_STAT_DOUBLE_DAMAGE, level);
    hit->crush        = Hirelings__SumStat(items, count, ITEM_STAT_CRUSHING_BLOW, level);
    hit->wounds       = Hirelings__SumStat(items, count, ITEM_STAT_OPEN_WOUNDS, level);
    hit->demon_damage = Hirelings__SumStat(items, count, ITEM_STAT_DEMON_DAMAGE, level);
    hit->demon_attack = Hirelings__SumStat(items, count, ITEM_STAT_DEMON_ATTACK, level);
    for (int i = 0; i < count; i++) {
        ItemMagic_AddPoison(&items[i]->saved, &hit->min[ELEMENT_POISON], &hit->max[ELEMENT_POISON], &hit->poison_time);
    }
    hit->undead_damage = Hirelings__SumStat(items, count, ITEM_STAT_UNDEAD_DAMAGE, level);
    hit->undead_attack = Hirelings__SumStat(items, count, ITEM_STAT_UNDEAD_ATTACK, level);
    hit->push          = Hirelings__SumStat(items, count, ITEM_STAT_KNOCKBACK, level) > 0 ? 1 : 0;
}

// The arrows of the rogues with fire or cold
static void Hirelings__TeachRogue(Summon *summon, const HeroHireling *hireling) {
    const bool    cold                = hireling->kind == HIRELING_KIND_COLD;
    const Element element             = cold ? ELEMENT_COLD : ELEMENT_FIRE;
    summon->special_hit.min[element] += ELEMENT_DAMAGE + (hireling->level / 2);
    summon->special_hit.max[element] += ELEMENT_DAMAGE + ELEMENT_SPREAD + (hireling->level / 2);
    summon->special_hit.chill        += cold ? CHILL_TIME : 0;
    summon->hit.far = summon->special_hit.far = true;
}

// Guards and barbarians fight with their hands. From time to time a blow is harder.
static void Hirelings__TeachFighter(Summon *summon, const HeroHireling *hireling) {
    const bool guard                        = Hirelings_GetOrigin(hireling->kind) == HIRELING_ORIGIN_GUARDS;
    const int  part                         = guard ? JAB_PART : BASH_PART;
    summon->shot                            = SUMMON_SHOT_NONE;
    summon->archer                          = false;
    summon->special                         = SUMMON_SHOT_NONE;
    summon->special_chance                  = guard ? JAB_CHANCE : BASH_CHANCE;
    summon->special_hit.fighter.min_damage  = summon->min_damage * part / 100;
    summon->special_hit.fighter.max_damage  = summon->max_damage * part / 100;
    summon->special_hit.stun               += guard ? 0 : BASH_STUN;
    summon->special_hit.push               += guard ? 0 : 1;
    SkillBonuses aura                       = {0};
    Hirelings_AddAura(hireling, &aura); // They stand in it, too
    summon->defense                           += summon->defense * aura.defense / 100;
    summon->attack                            += summon->attack * aura.attack / 100;
    summon->hit.fighter.attack_rating          = summon->attack;
    summon->special_hit.fighter.attack_rating  = summon->attack;
}

// Wolves only cast spells, which their swords make stronger
static void Hirelings__TeachWolf(Summon *summon, const HeroHireling *hireling) {
    static const struct {
        Element    element;
        SummonShot shot;
        SummonShot special;
    } spells[] = {
        {ELEMENT_FIRE,      SUMMON_SHOT_FIRE,  SUMMON_SHOT_FIREBALL},
        {ELEMENT_COLD,      SUMMON_SHOT_COLD,  SUMMON_SHOT_COLD    },
        {ELEMENT_LIGHTNING, SUMMON_SHOT_BOLTS, SUMMON_SHOT_BEAM    }
    };
    const int     index               = (int)hireling->kind - HIRELING_KIND_WOLF_FIRE;
    const Element element             = spells[index].element;
    const double  damage              = SPELL_DAMAGE + (hireling->level * SPELL_GAIN) + (summon->min_damage / 4.0);
    summon->hit.weapon                = false;
    summon->hit.min[element]         += damage;
    summon->hit.max[element]         += damage * SPELL_SPREAD;
    summon->hit.chill                += element == ELEMENT_COLD ? WOLF_CHILL : 0;
    summon->special_hit               = summon->hit;
    summon->special_hit.min[element] *= SPECIAL_PART;
    summon->special_hit.max[element] *= SPECIAL_PART;
    summon->special_hit.stun         += element == ELEMENT_COLD ? BASH_STUN : 0;
    summon->shot                      = spells[index].shot;
    summon->special                   = spells[index].special;
    summon->special_chance            = SPECIAL_CHANCE;
    summon->shot_count                = element == ELEMENT_LIGHTNING ? SPELL_BOLTS : 1;
}

Summon Hirelings_GetSummon(const DataTable *table, const HeroHireling *hireling, const InventoryItem *const *items,
                           int count) {
    const int            row    = Hirelings__FindRow(table, hireling);
    const int            gain   = hireling->level - DataTable_GetInt(table, row, "Level");
    const int            levels = gain < 0 ? 0 : gain;
    const int            more   = levels * DataTable_GetInt(table, row, "Dmg/Lvl") / DAMAGE_UNIT;
    const int            life   = DataTable_GetInt(table, row, "HP/Lvl");
    const int            armor  = DataTable_GetInt(table, row, "Def/Lvl");
    const bool           cold   = hireling->kind == HIRELING_KIND_COLD;
    const HirelingOrigin origin = Hirelings_GetOrigin(hireling->kind);
    Summon               result = {.skill          = HIRELING_SKILL,
                                   .name           = kinds[hireling->kind].monster,
                                   .limit          = 1,
                                   .pack           = 1,
                                   .group          = HIRELING_SKILL,
                                   .level          = hireling->level,
                                   .life           = DataTable_GetInt(table, row, "HP") + (levels * life),
                                   .defense        = DataTable_GetInt(table, row, "Defense") + (levels * armor),
                                   .attack         = FIRST_ATTACK + (hireling->level * LEVEL_ATTACK),
                                   .min_damage     = DataTable_GetInt(table, row, "Dmg-Min") + more,
                                   .max_damage     = DataTable_GetInt(table, row, "Dmg-Max") + more,
                                   .shot           = SUMMON_SHOT_ARROW,
                                   .shot_count     = 1,
                                   .pause          = origin == HIRELING_ORIGIN_WOLVES ? SPELL_PAUSE : SHOT_PAUSE,
                                   .archer         = true,
                                   .special        = cold ? SUMMON_SHOT_COLD_ARROW : SUMMON_SHOT_FIRE_ARROW,
                                   .special_chance = DataTable_GetInt(table, row, "Chance2") +
                                                     (levels * DataTable_GetInt(table, row, "ChancePerLevel2"))};
    Hirelings__UseItems(&result, table, hireling, items, count);
    result.hit.weapon  = true;
    result.hit.fighter = (Fighter){.level         = hireling->level,
                                   .attack_rating = result.attack,
                                   .min_damage    = result.min_damage,
                                   .max_damage    = result.max_damage};
    result.special_hit = result.hit;
    if (origin == HIRELING_ORIGIN_ROGUES) {
        Hirelings__TeachRogue(&result, hireling);
    } else if (origin == HIRELING_ORIGIN_WOLVES) {
        Hirelings__TeachWolf(&result, hireling);
    } else {
        Hirelings__TeachFighter(&result, hireling);
    }
    result.dressed      = true;
    result.look         = HeroLook_CreateHireling(hireling->kind, items, count);
    result.regeneration = (double)result.life / HEALING_TIME;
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
