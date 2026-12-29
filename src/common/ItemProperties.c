#include "ItemProperties.h"
#include <stdio.h>
#include <string.h>

static const struct {
    const char *code;
    const char *format; // NULL for what the player does not need to know
} stats[ITEM_STAT_COUNT] = {
    [ITEM_STAT_STRENGTH]                       = {"str",          "+%d to Strength"                          },
    [ITEM_STAT_DEXTERITY]                      = {"dex",          "+%d to Dexterity"                         },
    [ITEM_STAT_VITALITY]                       = {"vit",          "+%d to Vitality"                          },
    [ITEM_STAT_ENERGY]                         = {"enr",          "+%d to Energy"                            },
    [ITEM_STAT_LIFE]                           = {"hp",           "+%d to Life"                              },
    [ITEM_STAT_MANA]                           = {"mana",         "+%d to Mana"                              },
    [ITEM_STAT_STAMINA]                        = {"stam",         "+%d Maximum Stamina"                      },
    [ITEM_STAT_DEFENSE]                        = {"ac",           "+%d Defense"                              },
    [ITEM_STAT_DEFENSE_PERCENT]                = {"ac%",          "+%d%% Enhanced Defense"                   },
    [ITEM_STAT_ATTACK]                         = {"att",          "+%d to Attack Rating"                     },
    [ITEM_STAT_ATTACK_PERCENT]                 = {"att%",         "+%d%% Bonus to Attack Rating"             },
    [ITEM_STAT_DAMAGE_PERCENT]                 = {"dmg%",         "+%d%% Enhanced Damage"                    },
    [ITEM_STAT_MIN_DAMAGE]                     = {"dmg-min",      "+%d to Minimum Damage"                    },
    [ITEM_STAT_MAX_DAMAGE]                     = {"dmg-max",      "+%d to Maximum Damage"                    },
    [ITEM_STAT_MIN_FIRE]                       = {"fire-min",     "+%d to Minimum Fire Damage"               },
    [ITEM_STAT_MAX_FIRE]                       = {"fire-max",     "+%d to Maximum Fire Damage"               },
    [ITEM_STAT_MIN_COLD]                       = {"cold-min",     "+%d to Minimum Cold Damage"               },
    [ITEM_STAT_MAX_COLD]                       = {"cold-max",     "+%d to Maximum Cold Damage"               },
    [ITEM_STAT_COLD_TIME]                      = {"cold-len",     NULL                                       },
    [ITEM_STAT_MIN_LIGHTNING]                  = {"ltng-min",     "+%d to Minimum Lightning Damage"          },
    [ITEM_STAT_MAX_LIGHTNING]                  = {"ltng-max",     "+%d to Maximum Lightning Damage"          },
    [ITEM_STAT_FIRE_RESISTANCE]                = {"res-fire",     "Fire Resist +%d%%"                        },
    [ITEM_STAT_COLD_RESISTANCE]                = {"res-cold",     "Cold Resist +%d%%"                        },
    [ITEM_STAT_LIGHTNING_RESISTANCE]           = {"res-ltng",     "Lightning Resist +%d%%"                   },
    [ITEM_STAT_POISON_RESISTANCE]              = {"res-pois",     "Poison Resist +%d%%"                      },
    [ITEM_STAT_ALL_RESISTANCES]                = {"res-all",      "All Resistances +%d"                      },
    [ITEM_STAT_LIFE_STEAL]                     = {"lifesteal",    "%d%% Life stolen per hit"                 },
    [ITEM_STAT_MANA_STEAL]                     = {"manasteal",    "%d%% Mana stolen per hit"                 },
    [ITEM_STAT_MANA_PER_KILL]                  = {"mana-kill",    "+%d to Mana after each Kill"              },
    [ITEM_STAT_LIFE_RECOVERY]                  = {"regen",        "Replenish Life +%d"                       },
    [ITEM_STAT_MANA_RECOVERY]                  = {"regen-mana",   "Regenerate Mana %d%%"                     },
    [ITEM_STAT_ATTACK_SPEED]                   = {"swing1",       "%d%% Increased Attack Speed"              },
    [ITEM_STAT_WALK_SPEED]                     = {"move1",        "%d%% Faster Run/Walk"                     },
    [ITEM_STAT_MAGIC_FIND]                     = {"mag%",         "%d%% Better Chance of Getting Magic Items"},
    [ITEM_STAT_GOLD_FIND]                      = {"gold%",        "%d%% Extra Gold from Monsters"            },
    [ITEM_STAT_DAMAGE_REDUCTION]               = {"red-dmg",      "Damage Reduced by %d"                     },
    [ITEM_STAT_MAGIC_REDUCTION]                = {"red-mag",      "Magic Damage Reduced by %d"               },
    [ITEM_STAT_LIFE_PERCENT]                   = {"hp%",          "Increase Maximum Life %d%%"               },
    [ITEM_STAT_MANA_PERCENT]                   = {"mana%",        "Increase Maximum Mana %d%%"               },
    [ITEM_STAT_LIFE_PER_LEVEL]                 = {"hp/lvl",       "to Life"                                  },
    [ITEM_STAT_MANA_PER_LEVEL]                 = {"mana/lvl",     "to Mana"                                  },
    [ITEM_STAT_DEFENSE_PER_LEVEL]              = {"ac/lvl",       "Defense"                                  },
    [ITEM_STAT_ATTACK_PER_LEVEL]               = {"att/lvl",      "to Attack Rating"                         },
    [ITEM_STAT_DAMAGE_PER_LEVEL]               = {"dmg/lvl",      "to Maximum Damage"                        },
    [ITEM_STAT_STRENGTH_PER_LEVEL]             = {"str/lvl",      "to Strength"                              },
    [ITEM_STAT_DEXTERITY_PER_LEVEL]            = {"dex/lvl",      "to Dexterity"                             },
    [ITEM_STAT_CAST_SPEED]                     = {"cast1",        "%d%% Faster Cast Rate"                    },
    [ITEM_STAT_HIT_RECOVERY]                   = {"balance1",     "%d%% Faster Hit Recovery"                 },
    [ITEM_STAT_BLOCK]                          = {"block",        "%d%% Increased Chance of Blocking"        },
    [ITEM_STAT_DOUBLE_DAMAGE]                  = {"deadly",       "%d%% Deadly Strike"                       },
    [ITEM_STAT_THORNS]                         = {"thorns",       "Attacker Takes Damage of %d"              },
    [ITEM_STAT_DAMAGE_REDUCTION_PERCENT]       = {"red-dmg%",     "Damage Reduced by %d%%"                   },
    [ITEM_STAT_DAMAGE_TO_MANA]                 = {"dmg-to-mana",  "%d%% Damage Taken Goes to Mana"           },
    [ITEM_STAT_UNDEAD_DAMAGE]                  = {"dmg-undead",   "+%d%% Damage to Undead"                   },
    [ITEM_STAT_UNDEAD_ATTACK]                  = {"att-undead",   "+%d to Attack Rating against Undead"      },
    [ITEM_STAT_KNOCKBACK]                      = {"knock",        "Knockback"                                },
    [ITEM_STAT_LIGHT]                          = {"light",        "%+d to Light Radius"                      },
    [ITEM_STAT_ALL_SKILLS]                     = {"allskills",    "+%d to All Skills"                        },
    [ITEM_STAT_CLASS_SKILLS]                   = {"class-skills", "+%d to %s Skill Levels"                   },
    [ITEM_STAT_PAGE_SKILLS]                    = {"skilltab",     "+%d to Skills of one Kind (%s only)"      },
    [ITEM_STAT_SKILL]                          = {"skill",        NULL                                       },
    [ITEM_STAT_DURABILITY]                     = {"dur",          "+%d Maximum Durability"                   },
    [ITEM_STAT_DURABILITY_PERCENT]             = {"dur%",         "Increase Maximum Durability %d%%"         },
    [ITEM_STAT_INDESTRUCTIBLE]                 = {"indestruct",   "Indestructible"                           },
    [ITEM_STAT_REQUIREMENTS]                   = {"ease",         "Requirements %d%%"                        },
    [ITEM_STAT_CRUSHING_BLOW]                  = {"crush",        "%d%% Chance of Crushing Blow"             },
    [ITEM_STAT_OPEN_WOUNDS]                    = {"openwounds",   "%d%% Chance of Open Wounds"               },
    [ITEM_STAT_MIN_POISON]                     = {"pois-min",     NULL                                       },
    [ITEM_STAT_MAX_POISON]                     = {"pois-max",     NULL                                       },
    [ITEM_STAT_POISON_TIME]                    = {"pois-len",     NULL                                       },
    [ITEM_STAT_IGNORE_DEFENSE]                 = {"ignore-ac",    "Ignore Target's Defense"                  },
    [ITEM_STAT_DEFENSE_CUT]                    = {"reduce-ac",    "-%d%% Target Defense"                     },
    [ITEM_STAT_BLINDS]                         = {"stupidity",    "Hit Blinds Target"                        },
    [ITEM_STAT_FREEZES]                        = {"freeze",       "Freezes Target"                           },
    [ITEM_STAT_SCARES]                         = {"howl",         "Hit Causes Monster to Flee %d%%"          },
    [ITEM_STAT_SLOWS]                          = {"slow",         "Slows Target"                             },
    [ITEM_STAT_PIERCE]                         = {"pierce",       "%d%% Piercing Attack"                     },
    [ITEM_STAT_DEMON_DAMAGE]                   = {"dmg-demon",    "+%d%% Damage to Demons"                   },
    [ITEM_STAT_DEMON_ATTACK]                   = {"att-demon",    "+%d to Attack Rating against Demons"      },
    [ITEM_STAT_LIGHTNING_THORNS]               = {"light-thorns", "Attacker Takes Lightning Damage of %d"    },
    [ITEM_STAT_MISSILE_DEFENSE]                = {"ac-miss",      "+%d Defense vs. Missile"                  },
    [ITEM_STAT_MELEE_DEFENSE]                  = {"ac-hth",       "+%d Defense vs. Melee"                    },
    [ITEM_STAT_MAX_FIRE_RESISTANCE]            = {"res-fire-max", "+%d%% to Maximum Fire Resist"             },
    [ITEM_STAT_MAX_COLD_RESISTANCE]            = {"res-cold-max", "+%d%% to Maximum Cold Resist"             },
    [ITEM_STAT_MAX_LIGHTNING_RESISTANCE]       = {"res-ltng-max", "+%d%% to Maximum Lightning Resist"        },
    [ITEM_STAT_MAX_POISON_RESISTANCE]          = {"res-pois-max", "+%d%% to Maximum Poison Resist"           },
    [ITEM_STAT_MAX_ALL_RESISTANCES]            = {"res-all-max",  "Maximum Resistances +%d%%"                },
    [ITEM_STAT_ABSORB_FIRE]                    = {"abs-fire",     "+%d Fire Absorb"                          },
    [ITEM_STAT_ABSORB_FIRE_PERCENT]            = {"abs-fire%",    "%d%% Fire Absorb"                         },
    [ITEM_STAT_REPAIRS]                        = {"rep-dur",      "Repairs itself"                           },
    [ITEM_STAT_REPLENISHES]                    = {"rep-quant",    "Replenishes Quantity"                     },
    [ITEM_STAT_CAST_ON_HIT]                    = {"hit-skill",    "%d%% Chance to Cast a Spell on Striking"  },
    [ITEM_STAT_CAST_ON_ATTACK]                 = {"att-skill",    "%d%% Chance to Cast a Spell on Attack"    },
    [ITEM_STAT_CAST_WHEN_HIT]                  = {"gethit-skill", "%d%% Chance to Cast a Spell when Struck"  },
    [ITEM_STAT_VITALITY_PER_LEVEL]             = {"vit/lvl",      "to Vitality"                              },
    [ITEM_STAT_DEFENSE_PERCENT_PER_LEVEL]      = {"ac%/lvl",      "percent Enhanced Defense"                 },
    [ITEM_STAT_DAMAGE_PERCENT_PER_LEVEL]       = {"dmg%/lvl",     "percent Enhanced Damage"                  },
    [ITEM_STAT_ATTACK_PERCENT_PER_LEVEL]       = {"att%/lvl",     "percent Attack Rating"                    },
    [ITEM_STAT_DOUBLE_DAMAGE_PER_LEVEL]        = {"deadly/lvl",   "percent Deadly Strike"                    },
    [ITEM_STAT_GOLD_FIND_PER_LEVEL]            = {"gold%/lvl",    "percent Extra Gold"                       },
    [ITEM_STAT_MAGIC_FIND_PER_LEVEL]           = {"mag%/lvl",     "percent Magic Find"                       },
    [ITEM_STAT_THORNS_PER_LEVEL]               = {"thorns/lvl",   "Damage to Attackers"                      },
    [ITEM_STAT_FIRE_RESISTANCE_PER_LEVEL]      = {"res-fire/lvl", "percent Fire Resist"                      },
    [ITEM_STAT_COLD_RESISTANCE_PER_LEVEL]      = {"res-cold/lvl", "percent Cold Resist"                      },
    [ITEM_STAT_LIGHTNING_RESISTANCE_PER_LEVEL] = {"res-ltng/lvl", "percent Lightning Resist"                 },
    [ITEM_STAT_POISON_RESISTANCE_PER_LEVEL]    = {"res-pois/lvl", "percent Poison Resist"                    },
    [ITEM_STAT_UNDEAD_DAMAGE_PER_LEVEL]        = {"dmg-und/lvl",  "percent Damage to Undead"                 },
    [ITEM_STAT_UNDEAD_ATTACK_PER_LEVEL]        = {"att-und/lvl",  "to Attack Rating against Undead"          },
    [ITEM_STAT_DEMON_DAMAGE_PER_LEVEL]         = {"dmg-dem/lvl",  "percent Damage to Demons"                 },
    [ITEM_STAT_ABSORB_FIRE_PER_LEVEL]          = {"abs-fire/lvl", "Fire Absorb"                              },
    [ITEM_STAT_MISSING]                        = {"missing",      "Properties that do not work yet: %d"      },
};

bool ItemStat_IsCast(ItemStat stat) {
    return stat == ITEM_STAT_CAST_ON_HIT || stat == ITEM_STAT_CAST_ON_ATTACK || stat == ITEM_STAT_CAST_WHEN_HIT;
}

const char *ItemStat_GetCode(ItemStat stat) { return stats[stat].code; }

ItemStat ItemStat_Find(const char *code) {
    // Several codes only differ in their amounts
    static const struct {
        const char *code;
        ItemStat    stat;
    } others[] = {
        {"swing2",   ITEM_STAT_ATTACK_SPEED},
        {"swing3",   ITEM_STAT_ATTACK_SPEED},
        {"move2",    ITEM_STAT_WALK_SPEED  },
        {"move3",    ITEM_STAT_WALK_SPEED  },
        {"cast2",    ITEM_STAT_CAST_SPEED  },
        {"cast3",    ITEM_STAT_CAST_SPEED  },
        {"balance2", ITEM_STAT_HIT_RECOVERY},
        {"balance3", ITEM_STAT_HIT_RECOVERY},
        {"block2",   ITEM_STAT_BLOCK       },
        {"block3",   ITEM_STAT_BLOCK       }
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

ItemStat ItemStat_GetPerLevel(ItemStat stat) {
    switch (stat) {
    case ITEM_STAT_LIFE_PER_LEVEL:
        return ITEM_STAT_LIFE;
    case ITEM_STAT_MANA_PER_LEVEL:
        return ITEM_STAT_MANA;
    case ITEM_STAT_DEFENSE_PER_LEVEL:
        return ITEM_STAT_DEFENSE;
    case ITEM_STAT_ATTACK_PER_LEVEL:
        return ITEM_STAT_ATTACK;
    case ITEM_STAT_DAMAGE_PER_LEVEL:
        return ITEM_STAT_MAX_DAMAGE;
    case ITEM_STAT_STRENGTH_PER_LEVEL:
        return ITEM_STAT_STRENGTH;
    case ITEM_STAT_DEXTERITY_PER_LEVEL:
        return ITEM_STAT_DEXTERITY;
    case ITEM_STAT_VITALITY_PER_LEVEL:
        return ITEM_STAT_VITALITY;
    case ITEM_STAT_DEFENSE_PERCENT_PER_LEVEL:
        return ITEM_STAT_DEFENSE_PERCENT;
    case ITEM_STAT_DAMAGE_PERCENT_PER_LEVEL:
        return ITEM_STAT_DAMAGE_PERCENT;
    case ITEM_STAT_ATTACK_PERCENT_PER_LEVEL:
        return ITEM_STAT_ATTACK_PERCENT;
    case ITEM_STAT_DOUBLE_DAMAGE_PER_LEVEL:
        return ITEM_STAT_DOUBLE_DAMAGE;
    case ITEM_STAT_GOLD_FIND_PER_LEVEL:
        return ITEM_STAT_GOLD_FIND;
    case ITEM_STAT_MAGIC_FIND_PER_LEVEL:
        return ITEM_STAT_MAGIC_FIND;
    case ITEM_STAT_THORNS_PER_LEVEL:
        return ITEM_STAT_THORNS;
    case ITEM_STAT_FIRE_RESISTANCE_PER_LEVEL:
        return ITEM_STAT_FIRE_RESISTANCE;
    case ITEM_STAT_COLD_RESISTANCE_PER_LEVEL:
        return ITEM_STAT_COLD_RESISTANCE;
    case ITEM_STAT_LIGHTNING_RESISTANCE_PER_LEVEL:
        return ITEM_STAT_LIGHTNING_RESISTANCE;
    case ITEM_STAT_POISON_RESISTANCE_PER_LEVEL:
        return ITEM_STAT_POISON_RESISTANCE;
    case ITEM_STAT_UNDEAD_DAMAGE_PER_LEVEL:
        return ITEM_STAT_UNDEAD_DAMAGE;
    case ITEM_STAT_UNDEAD_ATTACK_PER_LEVEL:
        return ITEM_STAT_UNDEAD_ATTACK;
    case ITEM_STAT_DEMON_DAMAGE_PER_LEVEL:
        return ITEM_STAT_DEMON_DAMAGE;
    case ITEM_STAT_ABSORB_FIRE_PER_LEVEL:
        return ITEM_STAT_ABSORB_FIRE;
    default:
        return ITEM_STAT_COUNT;
    }
}

void ItemProperty_Describe(const ItemProperty *property, char *text, size_t size) {
    // In the order of the classes
    static const char *const classes[] = {"Amazon",  "Assassin",  "Necromancer", "Barbarian",
                                          "Paladin", "Sorceress", "Druid"};
    const char              *format    = stats[property->stat].format;
    const int                value     = property->value;
    text[0]                            = '\0';
    if (format == NULL) {
        return;
    }
    if (ItemStat_GetPerLevel(property->stat) != ITEM_STAT_COUNT) {
        snprintf(text, size, "+%.3g %s for each Level", value / 8.0, format);
    } else if (ItemStat_IsCast(property->stat)) {
        snprintf(text, size, format, value / ITEM_CAST_CHANCE);
    } else if (property->stat == ITEM_STAT_SCARES) {
        snprintf(text, size, format, value * 100 / 128);
    } else if (property->stat == ITEM_STAT_CLASS_SKILLS) {
        snprintf(text, size, format, value, classes[property->param % 7]);
    } else if (property->stat == ITEM_STAT_PAGE_SKILLS) {
        snprintf(text, size, format, value, classes[property->param / 3 % 7]);
    } else {
        snprintf(text, size, format, value);
    }
}
