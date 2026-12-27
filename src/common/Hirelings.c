#include "Hirelings.h"
#include "Combat.h"
#include <string.h>

// The table says how much life, defense and damage they have. The rest is our own choice
#define LEVELS_BEHIND  2
#define MIN_LEVEL      3 // The table begins there
#define LEVEL_PRICE    10
#define REVIVAL_PRICE  15
#define MAX_PRICE      50000
#define DAMAGE_UNIT    8 // The gain of damage in the table is in parts of a point
#define FIRST_ATTACK   20
#define LEVEL_ATTACK   12
#define SHOT_PAUSE     900 // Milliseconds
#define HEALING_TIME   60  // Seconds until all of the life is back
#define ELEMENT_DAMAGE 2   // Of the special arrow at the first level
#define ELEMENT_SPREAD 3
#define CHILL_TIME     2500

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

Summon Hirelings_GetSummon(const DataTable *table, const HeroHireling *hireling) {
    const int     row               = Hirelings__FindRow(table, hireling);
    const int     gain              = hireling->level - DataTable_GetInt(table, row, "Level");
    const int     levels            = gain < 0 ? 0 : gain;
    const int     more              = levels * DataTable_GetInt(table, row, "Dmg/Lvl") / DAMAGE_UNIT;
    const bool    cold              = hireling->kind == HIRELING_KIND_COLD;
    const Element element           = cold ? ELEMENT_COLD : ELEMENT_FIRE;
    Summon        result            = {.skill = HIRELING_SKILL,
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
    result.hit.weapon               = true;
    result.hit.fighter              = (Fighter){.level         = hireling->level,
                                                .attack_rating = result.attack,
                                                .min_damage    = result.min_damage,
                                                .max_damage    = result.max_damage};
    result.special_hit              = result.hit;
    result.special_hit.min[element] = ELEMENT_DAMAGE + (hireling->level / 2);
    result.special_hit.max[element] = ELEMENT_DAMAGE + ELEMENT_SPREAD + (hireling->level / 2);
    result.special_hit.chill        = cold ? CHILL_TIME : 0;
    result.regeneration             = (double)result.life / HEALING_TIME;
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
