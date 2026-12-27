#include "ItemProperties.h"
#include <stdio.h>
#include <string.h>

static const struct {
    const char *code;
    const char *format; // NULL for what the player does not need to know
} stats[ITEM_STAT_COUNT] = {
    [ITEM_STAT_STRENGTH]             = {"str",        "+%d to Strength"                          },
    [ITEM_STAT_DEXTERITY]            = {"dex",        "+%d to Dexterity"                         },
    [ITEM_STAT_VITALITY]             = {"vit",        "+%d to Vitality"                          },
    [ITEM_STAT_ENERGY]               = {"enr",        "+%d to Energy"                            },
    [ITEM_STAT_LIFE]                 = {"hp",         "+%d to Life"                              },
    [ITEM_STAT_MANA]                 = {"mana",       "+%d to Mana"                              },
    [ITEM_STAT_STAMINA]              = {"stam",       "+%d Maximum Stamina"                      },
    [ITEM_STAT_DEFENSE]              = {"ac",         "+%d Defense"                              },
    [ITEM_STAT_DEFENSE_PERCENT]      = {"ac%",        "+%d%% Enhanced Defense"                   },
    [ITEM_STAT_ATTACK]               = {"att",        "+%d to Attack Rating"                     },
    [ITEM_STAT_ATTACK_PERCENT]       = {"att%",       "+%d%% Bonus to Attack Rating"             },
    [ITEM_STAT_DAMAGE_PERCENT]       = {"dmg%",       "+%d%% Enhanced Damage"                    },
    [ITEM_STAT_MIN_DAMAGE]           = {"dmg-min",    "+%d to Minimum Damage"                    },
    [ITEM_STAT_MAX_DAMAGE]           = {"dmg-max",    "+%d to Maximum Damage"                    },
    [ITEM_STAT_MIN_FIRE]             = {"fire-min",   "+%d to Minimum Fire Damage"               },
    [ITEM_STAT_MAX_FIRE]             = {"fire-max",   "+%d to Maximum Fire Damage"               },
    [ITEM_STAT_MIN_COLD]             = {"cold-min",   "+%d to Minimum Cold Damage"               },
    [ITEM_STAT_MAX_COLD]             = {"cold-max",   "+%d to Maximum Cold Damage"               },
    [ITEM_STAT_COLD_TIME]            = {"cold-len",   NULL                                       },
    [ITEM_STAT_MIN_LIGHTNING]        = {"ltng-min",   "+%d to Minimum Lightning Damage"          },
    [ITEM_STAT_MAX_LIGHTNING]        = {"ltng-max",   "+%d to Maximum Lightning Damage"          },
    [ITEM_STAT_FIRE_RESISTANCE]      = {"res-fire",   "Fire Resist +%d%%"                        },
    [ITEM_STAT_COLD_RESISTANCE]      = {"res-cold",   "Cold Resist +%d%%"                        },
    [ITEM_STAT_LIGHTNING_RESISTANCE] = {"res-ltng",   "Lightning Resist +%d%%"                   },
    [ITEM_STAT_POISON_RESISTANCE]    = {"res-pois",   "Poison Resist +%d%%"                      },
    [ITEM_STAT_ALL_RESISTANCES]      = {"res-all",    "All Resistances +%d"                      },
    [ITEM_STAT_LIFE_STEAL]           = {"lifesteal",  "%d%% Life stolen per hit"                 },
    [ITEM_STAT_MANA_STEAL]           = {"manasteal",  "%d%% Mana stolen per hit"                 },
    [ITEM_STAT_MANA_PER_KILL]        = {"mana-kill",  "+%d to Mana after each Kill"              },
    [ITEM_STAT_LIFE_RECOVERY]        = {"regen",      "Replenish Life +%d"                       },
    [ITEM_STAT_MANA_RECOVERY]        = {"regen-mana", "Regenerate Mana %d%%"                     },
    [ITEM_STAT_ATTACK_SPEED]         = {"swing1",     "%d%% Increased Attack Speed"              },
    [ITEM_STAT_WALK_SPEED]           = {"move1",      "%d%% Faster Run/Walk"                     },
    [ITEM_STAT_MAGIC_FIND]           = {"mag%",       "%d%% Better Chance of Getting Magic Items"},
    [ITEM_STAT_GOLD_FIND]            = {"gold%",      "%d%% Extra Gold from Monsters"            },
    [ITEM_STAT_DAMAGE_REDUCTION]     = {"red-dmg",    "Damage Reduced by %d"                     },
    [ITEM_STAT_MAGIC_REDUCTION]      = {"red-mag",    "Magic Damage Reduced by %d"               },
};

const char *ItemStat_GetCode(ItemStat stat) { return stats[stat].code; }

ItemStat ItemStat_Find(const char *code) {
    // Several codes only differ in their amounts
    static const struct {
        const char *code;
        ItemStat    stat;
    } others[] = {
        {"swing2", ITEM_STAT_ATTACK_SPEED},
        {"swing3", ITEM_STAT_ATTACK_SPEED},
        {"move2",  ITEM_STAT_WALK_SPEED  },
        {"move3",  ITEM_STAT_WALK_SPEED  }
    };
    for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); i++) {
        if (strcmp(others[i].code, code) == 0) {
            return others[i].stat;
        }
    }
    for (int i = 0; i < ITEM_STAT_COUNT; i++) {
        if (strcmp(stats[i].code, code) == 0) {
            return (ItemStat)i;
        }
    }
    return ITEM_STAT_COUNT;
}

void ItemProperty_Describe(const ItemProperty *property, char *text, size_t size) {
    text[0] = '\0';
    if (stats[property->stat].format != NULL) {
        snprintf(text, size, stats[property->stat].format, property->value);
    }
}
