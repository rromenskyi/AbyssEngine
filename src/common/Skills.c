#include "Skills.h"
#include <stdio.h>
#include <string.h>

#define FULL_WEAPON       8
#define MASTERY_DAMAGE    28 // The table has no numbers for the masteries of the barbarian, these are our own
#define MASTERY_ATTACK    28
#define MASTERY_GAIN      5
#define MILLISECONDS      40 // Per tick
#define PARAMETER(n)      ((n) - 1)
#define PUSH_DISTANCE     2 // Subtiles
#define SKILL_ID_ATTACK   0
#define TICKS_PER_SECOND  25
#define ORB_SPLIT         16 // Bolts of a Frozen Orb that ends
#define STORM_RADIUS      14
#define SHOT_PAUSE        1200 // Milliseconds between two shots of a sentry
#define SENTRY_TIME       60000
#define SENTRIES          5
#define WAKE_PARTS        5
#define HYDRA_HEADS       3
#define HYDRAS            2
#define WARDS             3
#define MAGE_DAMAGE       2
#define GOLEM_AURA        5
#define BONE_WALL_PARTS   5
#define BONE_PRISON_PARTS 8
#define BONE_WALLS        3 // At the same time
#define BONE_LIFE         40
#define CREEPERS          3
#define VINE_TIME         60000 // Milliseconds until a vine withers
#define VINE_RADIUS       10
#define WAVE_PARTS        5
#define TELEKINESIS_STUN  600
#define PHOENIX_DAMAGE    12 // For each level of the skill
#define STORED_MAX        3
#define STORED_TIME       9000
#define FRENZY_TIME       6000
#define SHAPE_TIME        40000 // Without the skill that makes it last longer
#define PULSE_PAUSE       2000  // Milliseconds between two pulses of an aura

// How summoned creatures grow is our own choice where the table has no numbers
#define SUMMON_ATTACK       10 // For each level of the hero
#define SKELETON_LIFE       10 // Percent for each level of the skill
#define SKELETONS_FULL_RATE 3  // Up to this level each one gives another skeleton, later only every third one

// The implemented skills. Everything these require has to be implemented, too.
static const struct {
    int       id;
    SkillKind kind;
} skill_kinds[] = {
    {SKILL_MAGIC_ARROW,         SKILL_KIND_SHOT   },
    {SKILL_FIRE_ARROW,          SKILL_KIND_SHOT   },
    {SKILL_CRITICAL_STRIKE,     SKILL_KIND_PASSIVE},
    {SKILL_JAB,                 SKILL_KIND_STRIKE },
    {SKILL_COLD_ARROW,          SKILL_KIND_SHOT   },
    {SKILL_MULTIPLE_SHOT,       SKILL_KIND_SHOT   },
    {SKILL_POWER_STRIKE,        SKILL_KIND_STRIKE },
    {SKILL_EXPLODING_ARROW,     SKILL_KIND_SHOT   },
    {SKILL_ICE_ARROW,           SKILL_KIND_SHOT   },
    {SKILL_PENETRATE,           SKILL_KIND_PASSIVE},
    {SKILL_FIRE_BOLT,           SKILL_KIND_MISSILE},
    {SKILL_WARMTH,              SKILL_KIND_PASSIVE},
    {SKILL_CHARGED_BOLT,        SKILL_KIND_MISSILE},
    {SKILL_ICE_BOLT,            SKILL_KIND_MISSILE},
    {SKILL_FROZEN_ARMOR,        SKILL_KIND_BUFF   },
    {SKILL_STATIC_FIELD,        SKILL_KIND_AREA   },
    {SKILL_FROST_NOVA,          SKILL_KIND_AREA   },
    {SKILL_ICE_BLAST,           SKILL_KIND_MISSILE},
    {SKILL_FIRE_BALL,           SKILL_KIND_MISSILE},
    {SKILL_NOVA,                SKILL_KIND_AREA   },
    {SKILL_GLACIAL_SPIKE,       SKILL_KIND_MISSILE},
    {SKILL_FIRE_MASTERY,        SKILL_KIND_PASSIVE},
    {SKILL_LIGHTNING_MASTERY,   SKILL_KIND_PASSIVE},
    {SKILL_AMPLIFY_DAMAGE,      SKILL_KIND_CURSE  },
    {SKILL_TEETH,               SKILL_KIND_MISSILE},
    {SKILL_BONE_ARMOR,          SKILL_KIND_BUFF   },
    {SKILL_SKELETON_MASTERY,    SKILL_KIND_PASSIVE},
    {SKILL_RAISE_SKELETON,      SKILL_KIND_SUMMON },
    {SKILL_WEAKEN,              SKILL_KIND_CURSE  },
    {SKILL_CORPSE_EXPLOSION,    SKILL_KIND_CORPSE },
    {SKILL_CLAY_GOLEM,          SKILL_KIND_SUMMON },
    {SKILL_GOLEM_MASTERY,       SKILL_KIND_PASSIVE},
    {SKILL_BONE_SPEAR,          SKILL_KIND_MISSILE},
    {SKILL_SACRIFICE,           SKILL_KIND_STRIKE },
    {SKILL_MIGHT,               SKILL_KIND_AURA   },
    {SKILL_PRAYER,              SKILL_KIND_AURA   },
    {SKILL_HOLY_BOLT,           SKILL_KIND_MISSILE},
    {SKILL_DEFIANCE,            SKILL_KIND_AURA   },
    {SKILL_ZEAL,                SKILL_KIND_STRIKE },
    {SKILL_BLESSED_AIM,         SKILL_KIND_AURA   },
    {SKILL_CONCENTRATION,       SKILL_KIND_AURA   },
    {SKILL_BASH,                SKILL_KIND_STRIKE },
    {SKILL_SWORD_MASTERY,       SKILL_KIND_PASSIVE},
    {SKILL_AXE_MASTERY,         SKILL_KIND_PASSIVE},
    {SKILL_MACE_MASTERY,        SKILL_KIND_PASSIVE},
    {SKILL_HOWL,                SKILL_KIND_AREA   },
    {SKILL_POLE_ARM_MASTERY,    SKILL_KIND_PASSIVE},
    {SKILL_SPEAR_MASTERY,       SKILL_KIND_PASSIVE},
    {SKILL_SHOUT,               SKILL_KIND_BUFF   },
    {SKILL_STUN,                SKILL_KIND_STRIKE },
    {SKILL_CONCENTRATE,         SKILL_KIND_STRIKE },
    {SKILL_IRON_SKIN,           SKILL_KIND_PASSIVE},
    {SKILL_BATTLE_ORDERS,       SKILL_KIND_BUFF   },
    {SKILL_BERSERK,             SKILL_KIND_STRIKE },
    {SKILL_RAVEN,               SKILL_KIND_SUMMON },
    {SKILL_FIRESTORM,           SKILL_KIND_MISSILE},
    {SKILL_SPIRIT_WOLF,         SKILL_KIND_SUMMON },
    {SKILL_MOLTEN_BOULDER,      SKILL_KIND_MISSILE},
    {SKILL_ARCTIC_BLAST,        SKILL_KIND_MISSILE},
    {SKILL_CYCLONE_ARMOR,       SKILL_KIND_BUFF   },
    {SKILL_TWISTER,             SKILL_KIND_MISSILE},
    {SKILL_TORNADO,             SKILL_KIND_MISSILE},
    {SKILL_FIRE_BLAST,          SKILL_KIND_MISSILE},
    {SKILL_CLAW_MASTERY,        SKILL_KIND_PASSIVE},
    {SKILL_PSYCHIC_HAMMER,      SKILL_KIND_CURSE  },
    {SKILL_DRAGON_TALON,        SKILL_KIND_STRIKE },
    {SKILL_BURST_OF_SPEED,      SKILL_KIND_BUFF   },
    {SKILL_CLOAK_OF_SHADOWS,    SKILL_KIND_AREA   },
    {SKILL_DODGE,               SKILL_KIND_PASSIVE},
    {SKILL_AVOID,               SKILL_KIND_PASSIVE},
    {SKILL_EVADE,               SKILL_KIND_PASSIVE},
    {SKILL_PIERCE,              SKILL_KIND_PASSIVE},
    {SKILL_COLD_MASTERY,        SKILL_KIND_PASSIVE},
    {SKILL_SUMMON_RESIST,       SKILL_KIND_PASSIVE},
    {SKILL_THROWING_MASTERY,    SKILL_KIND_PASSIVE},
    {SKILL_INCREASED_STAMINA,   SKILL_KIND_PASSIVE},
    {SKILL_INCREASED_SPEED,     SKILL_KIND_PASSIVE},
    {SKILL_NATURAL_RESISTANCE,  SKILL_KIND_PASSIVE},
    {SKILL_WEAPON_BLOCK,        SKILL_KIND_PASSIVE},
    {SKILL_RESIST_FIRE,         SKILL_KIND_AURA   },
    {SKILL_RESIST_COLD,         SKILL_KIND_AURA   },
    {SKILL_RESIST_LIGHTNING,    SKILL_KIND_AURA   },
    {SKILL_SALVATION,           SKILL_KIND_AURA   },
    {SKILL_VIGOR,               SKILL_KIND_AURA   },
    {SKILL_MEDITATION,          SKILL_KIND_AURA   },
    {SKILL_FANATICISM,          SKILL_KIND_AURA   },
    {SKILL_CLEANSING,           SKILL_KIND_AURA   },
    {SKILL_THORNS,              SKILL_KIND_AURA   },
    {SKILL_HOLY_FIRE,           SKILL_KIND_AURA   },
    {SKILL_HOLY_FREEZE,         SKILL_KIND_AURA   },
    {SKILL_HOLY_SHOCK,          SKILL_KIND_AURA   },
    {SKILL_SANCTUARY,           SKILL_KIND_AURA   },
    {SKILL_CONVICTION,          SKILL_KIND_AURA   },
    {SKILL_REDEMPTION,          SKILL_KIND_AURA   },
    {SKILL_DIM_VISION,          SKILL_KIND_CURSE  },
    {SKILL_IRON_MAIDEN,         SKILL_KIND_CURSE  },
    {SKILL_TERROR,              SKILL_KIND_CURSE  },
    {SKILL_CONFUSE,             SKILL_KIND_CURSE  },
    {SKILL_LIFE_TAP,            SKILL_KIND_CURSE  },
    {SKILL_ATTRACT,             SKILL_KIND_CURSE  },
    {SKILL_DECREPIFY,           SKILL_KIND_CURSE  },
    {SKILL_LOWER_RESIST,        SKILL_KIND_CURSE  },
    {SKILL_TAUNT,               SKILL_KIND_CURSE  },
    {SKILL_MIND_BLAST,          SKILL_KIND_CURSE  },
    {SKILL_INNER_SIGHT,         SKILL_KIND_AREA   },
    {SKILL_SLOW_MISSILES,       SKILL_KIND_AREA   },
    {SKILL_BATTLE_CRY,          SKILL_KIND_AREA   },
    {SKILL_SHIVER_ARMOR,        SKILL_KIND_BUFF   },
    {SKILL_CHILLING_ARMOR,      SKILL_KIND_BUFF   },
    {SKILL_ENCHANT,             SKILL_KIND_BUFF   },
    {SKILL_HOLY_SHIELD,         SKILL_KIND_BUFF   },
    {SKILL_BATTLE_COMMAND,      SKILL_KIND_BUFF   },
    {SKILL_FADE,                SKILL_KIND_BUFF   },
    {SKILL_VENOM,               SKILL_KIND_BUFF   },
    {SKILL_GUIDED_ARROW,        SKILL_KIND_SHOT   },
    {SKILL_STRAFE,              SKILL_KIND_SHOT   },
    {SKILL_IMMOLATION_ARROW,    SKILL_KIND_SHOT   },
    {SKILL_FREEZING_ARROW,      SKILL_KIND_SHOT   },
    {SKILL_POISON_JAVELIN,      SKILL_KIND_THROW  },
    {SKILL_LIGHTNING_BOLT,      SKILL_KIND_THROW  },
    {SKILL_PLAGUE_JAVELIN,      SKILL_KIND_THROW  },
    {SKILL_LIGHTNING_FURY,      SKILL_KIND_THROW  },
    {SKILL_DOUBLE_THROW,        SKILL_KIND_THROW  },
    {SKILL_INFERNO,             SKILL_KIND_MISSILE},
    {SKILL_LIGHTNING,           SKILL_KIND_MISSILE},
    {SKILL_CHAIN_LIGHTNING,     SKILL_KIND_MISSILE},
    {SKILL_FROZEN_ORB,          SKILL_KIND_MISSILE},
    {SKILL_POISON_NOVA,         SKILL_KIND_MISSILE},
    {SKILL_BONE_SPIRIT,         SKILL_KIND_MISSILE},
    {SKILL_BLESSED_HAMMER,      SKILL_KIND_MISSILE},
    {SKILL_BLADE_FURY,          SKILL_KIND_MISSILE},
    {SKILL_FIRE_WALL,           SKILL_KIND_PLACE  },
    {SKILL_METEOR,              SKILL_KIND_PLACE  },
    {SKILL_BLIZZARD,            SKILL_KIND_PLACE  },
    {SKILL_FISSURE,             SKILL_KIND_PLACE  },
    {SKILL_VOLCANO,             SKILL_KIND_PLACE  },
    {SKILL_FIST_OF_THE_HEAVENS, SKILL_KIND_PLACE  },
    {SKILL_SHOCK_WEB,           SKILL_KIND_PLACE  },
    {SKILL_BLAZE,               SKILL_KIND_BUFF   },
    {SKILL_THUNDER_STORM,       SKILL_KIND_BUFF   },
    {SKILL_ENERGY_SHIELD,       SKILL_KIND_BUFF   },
    {SKILL_BLADE_SHIELD,        SKILL_KIND_BUFF   },
    {SKILL_HURRICANE,           SKILL_KIND_BUFF   },
    {SKILL_ARMAGEDDON,          SKILL_KIND_BUFF   },
    {SKILL_CHARGED_STRIKE,      SKILL_KIND_STRIKE },
    {SKILL_LIGHTNING_STRIKE,    SKILL_KIND_STRIKE },
    {SKILL_POISON_DAGGER,       SKILL_KIND_STRIKE },
    {SKILL_CONVERSION,          SKILL_KIND_STRIKE },
    {SKILL_POISON_EXPLOSION,    SKILL_KIND_CORPSE },
    {SKILL_WAR_CRY,             SKILL_KIND_AREA   },
    {SKILL_DECOY,               SKILL_KIND_SUMMON },
    {SKILL_VALKYRIE,            SKILL_KIND_SUMMON },
    {SKILL_HYDRA,               SKILL_KIND_SUMMON },
    {SKILL_SKELETAL_MAGE,       SKILL_KIND_SUMMON },
    {SKILL_BLOOD_GOLEM,         SKILL_KIND_SUMMON },
    {SKILL_IRON_GOLEM,          SKILL_KIND_SUMMON },
    {SKILL_FIRE_GOLEM,          SKILL_KIND_SUMMON },
    {SKILL_REVIVE,              SKILL_KIND_SUMMON },
    {SKILL_BONE_WALL,           SKILL_KIND_SUMMON },
    {SKILL_BONE_PRISON,         SKILL_KIND_SUMMON },
    {SKILL_OAK_SAGE,            SKILL_KIND_SUMMON },
    {SKILL_HEART_OF_WOLVERINE,  SKILL_KIND_SUMMON },
    {SKILL_SPIRIT_OF_BARBS,     SKILL_KIND_SUMMON },
    {SKILL_DIRE_WOLF,           SKILL_KIND_SUMMON },
    {SKILL_GRIZZLY,             SKILL_KIND_SUMMON },
    {SKILL_GRIM_WARD,           SKILL_KIND_SUMMON },
    {SKILL_BLADE_SENTINEL,      SKILL_KIND_SUMMON },
    {SKILL_CHARGED_BOLT_SENTRY, SKILL_KIND_SUMMON },
    {SKILL_WAKE_OF_FIRE,        SKILL_KIND_SUMMON },
    {SKILL_LIGHTNING_SENTRY,    SKILL_KIND_SUMMON },
    {SKILL_INFERNO_SENTRY,      SKILL_KIND_SUMMON },
    {SKILL_DEATH_SENTRY,        SKILL_KIND_SUMMON },
    {SKILL_SHADOW_WARRIOR,      SKILL_KIND_SUMMON },
    {SKILL_SHADOW_MASTER,       SKILL_KIND_SUMMON },
    {SKILL_POISON_CREEPER,      SKILL_KIND_PLACE  },
    {SKILL_CARRION_VINE,        SKILL_KIND_BUFF   },
    {SKILL_SOLAR_CREEPER,       SKILL_KIND_BUFF   },
    {SKILL_IMPALE,              SKILL_KIND_STRIKE },
    {SKILL_FEND,                SKILL_KIND_STRIKE },
    {SKILL_SMITE,               SKILL_KIND_STRIKE },
    {SKILL_VENGEANCE,           SKILL_KIND_STRIKE },
    {SKILL_DOUBLE_SWING,        SKILL_KIND_STRIKE },
    {SKILL_FRENZY,              SKILL_KIND_STRIKE },
    {SKILL_DRAGON_CLAW,         SKILL_KIND_STRIKE },
    {SKILL_DRAGON_TAIL,         SKILL_KIND_STRIKE },
    {SKILL_TIGER_STRIKE,        SKILL_KIND_STRIKE },
    {SKILL_COBRA_STRIKE,        SKILL_KIND_STRIKE },
    {SKILL_FISTS_OF_FIRE,       SKILL_KIND_STRIKE },
    {SKILL_CLAWS_OF_THUNDER,    SKILL_KIND_STRIKE },
    {SKILL_BLADES_OF_ICE,       SKILL_KIND_STRIKE },
    {SKILL_PHOENIX_STRIKE,      SKILL_KIND_STRIKE },
    {SKILL_FERAL_RAGE,          SKILL_KIND_STRIKE },
    {SKILL_MAUL,                SKILL_KIND_STRIKE },
    {SKILL_RABIES,              SKILL_KIND_STRIKE },
    {SKILL_FIRE_CLAWS,          SKILL_KIND_STRIKE },
    {SKILL_HUNGER,              SKILL_KIND_STRIKE },
    {SKILL_FURY,                SKILL_KIND_STRIKE },
    {SKILL_TELEPORT,            SKILL_KIND_MOVE   },
    {SKILL_LEAP,                SKILL_KIND_MOVE   },
    {SKILL_LEAP_ATTACK,         SKILL_KIND_MOVE   },
    {SKILL_CHARGE,              SKILL_KIND_MOVE   },
    {SKILL_WHIRLWIND,           SKILL_KIND_MOVE   },
    {SKILL_DRAGON_FLIGHT,       SKILL_KIND_MOVE   },
    {SKILL_TELEKINESIS,         SKILL_KIND_CURSE  },
    {SKILL_FIND_POTION,         SKILL_KIND_CORPSE },
    {SKILL_FIND_ITEM,           SKILL_KIND_CORPSE },
    {SKILL_WEREWOLF,            SKILL_KIND_BUFF   },
    {SKILL_WEREBEAR,            SKILL_KIND_BUFF   },
    {SKILL_LYCANTHROPY,         SKILL_KIND_PASSIVE},
    {SKILL_SHOCK_WAVE,          SKILL_KIND_MISSILE}
};

SkillKind Skills_GetKind(int id) {
    for (size_t i = 0; i < sizeof(skill_kinds) / sizeof(skill_kinds[0]); i++) {
        if (skill_kinds[i].id == id) {
            return skill_kinds[i].kind;
        }
    }
    return SKILL_KIND_MISSING;
}

static Element Skills__GetElement(const char *code) {
    static const char *const codes[ELEMENT_COUNT] = {"", "fire", "cold", "ltng", "mag", "pois"};
    for (int i = 1; i < ELEMENT_COUNT; i++) {
        if (strcmp(code, codes[i]) == 0) {
            return (Element)i;
        }
    }
    return ELEMENT_PHYSICAL;
}

static int Skills__GetLimited(const DataTable *table, int row, const char *column, int min, int max) {
    const int result = DataTable_GetInt(table, row, column);
    return result < min ? min : (result > max ? max : result);
}

static const char *const class_codes[HERO_CLASS_COUNT] = {"ama", "ass", "nec", "bar", "pal", "sor", "dru"};

static int Skills__FindClass(const char *code) {
    int result = 0;
    while (result < HERO_CLASS_COUNT && strcmp(class_codes[result], code) != 0) {
        result++;
    }
    return result;
}

static void Skills__LoadInfo(SkillInfo *info, const DataTable *table, int row) {
    char column[16];
    memset(info, 0, sizeof(*info));
    info->id         = DataTable_GetInt(table, row, "Id");
    info->hero_class = Skills__FindClass(DataTable_GetString(table, row, "charclass"));
    info->hero_class = Skills__FindClass(DataTable_GetString(table, row, "charclass"));
    snprintf(info->name, sizeof(info->name), "%s", DataTable_GetString(table, row, "skill"));
    info->kind              = Skills_GetKind(info->id);
    info->page              = Skills__GetLimited(table, row, "SkillPage", 1, SKILL_PAGES) - 1;
    info->row               = Skills__GetLimited(table, row, "SkillRow", 1, SKILL_ROWS) - 1;
    info->column            = Skills__GetLimited(table, row, "SkillColumn", 1, SKILL_COLUMNS) - 1;
    info->icon              = Skills__GetLimited(table, row, "IconCel", 0, 255);
    info->required_level    = DataTable_GetInt(table, row, "reqlevel");
    info->right_only        = DataTable_GetInt(table, row, "leftskl") != 0;
    info->in_town           = DataTable_GetInt(table, row, "InTown") != 0;
    const int mana_unit     = 1 << Skills__GetLimited(table, row, "manashift", 0, 8);
    info->mana              = DataTable_GetInt(table, row, "mana") * mana_unit;
    info->mana_gain         = DataTable_GetInt(table, row, "lvlmana") * mana_unit;
    info->weapon_part       = DataTable_GetInt(table, row, "SrcDam");
    info->attack            = DataTable_GetInt(table, row, "ToHit");
    info->attack_gain       = DataTable_GetInt(table, row, "LevToHit");
    info->damage_shift      = Skills__GetLimited(table, row, "HitShift", 0, 8);
    info->min_damage        = DataTable_GetInt(table, row, "MinDam");
    info->max_damage        = DataTable_GetInt(table, row, "MaxDam");
    info->element           = Skills__GetElement(DataTable_GetString(table, row, "EType"));
    info->min_element       = DataTable_GetInt(table, row, "EMin");
    info->max_element       = DataTable_GetInt(table, row, "EMax");
    info->element_time      = DataTable_GetInt(table, row, "ELen");
    info->element_time_gain = DataTable_GetInt(table, row, "ELevLen1");
    for (int i = 0; i < 3; i++) {
        snprintf(column, sizeof(column), "LevDam%d", i + 1);
        info->damage_gains[i] = DataTable_GetInt(table, row, column);
        snprintf(column, sizeof(column), "ELev%d", i + 1);
        info->element_gains[i] = DataTable_GetInt(table, row, column);
    }
    for (int i = 0; i < SKILL_PARAMETER_COUNT; i++) {
        snprintf(column, sizeof(column), "Param%d", i + 1);
        info->parameters[i] = DataTable_GetInt(table, row, column);
    }
    info->delay = DataTable_GetInt(table, row, "Delay") * MILLISECONDS;
    info->ticks = 1;
    if (info->id == SKILL_ARCTIC_BLAST || info->id == SKILL_INFERNO) { // One breath instead of a stream
        info->ticks      = 12;
        info->mana      *= info->ticks;
        info->mana_gain *= info->ticks;
    } else if (info->id == SKILL_FIRESTORM) {
        info->ticks = 50;
    } else if (info->id == SKILL_FIRE_WALL || info->id == SKILL_BLAZE) {
        info->ticks = TICKS_PER_SECOND; // Fires burn once per second
    } else if (info->id == SKILL_BLADE_FURY) {
        info->mana *= info->parameters[PARAMETER(3)]; // One throw instead of a stream
    } else if (info->id == SKILL_MOLTEN_BOULDER) {
        info->damage_shift = 8; // The table only has the fire it leaves behind
    }
}

static int Skills__FindByName(const Skills *skills, const char *name) {
    for (int i = 0; name[0] != '\0' && i < skills->count; i++) {
        if (strcmp(skills->infos[i].name, name) == 0) {
            return i;
        }
    }
    return NO_SKILL;
}

int Skills_Find(const Skills *skills, int id) {
    for (int i = 0; i < skills->count; i++) {
        if (skills->infos[i].id == id) {
            return i;
        }
    }
    return NO_SKILL;
}

void Skills_Load(Skills *skills, const DataTable *table, const HeroSave *hero) {
    int rows[HERO_SKILL_COUNT];
    memset(skills, 0, sizeof(*skills));
    for (int row = 0; row < DataTable_GetRowCount(table) && skills->count < HERO_SKILL_COUNT; row++) {
        if (strcmp(DataTable_GetString(table, row, "charclass"), class_codes[hero->hero_class]) == 0) {
            rows[skills->count] = row;
            Skills__LoadInfo(&skills->infos[skills->count++], table, row);
        }
    }
    for (int i = 0; i < skills->count; i++) {
        for (int k = 0; k < SKILL_REQUIRED_COUNT; k++) {
            char column[16];
            snprintf(column, sizeof(column), "reqskill%d", k + 1);
            skills->infos[i].required[k] = Skills__FindByName(skills, DataTable_GetString(table, rows[i], column));
        }
    }
    for (int i = 0; i < hero->skill_count; i++) {
        const int index = Skills_Find(skills, hero->skills[i].id);
        if (index != NO_SKILL) {
            skills->levels[index] = hero->skills[i].level;
        }
    }
    skills->left  = Skills_Find(skills, hero->left_skill);
    skills->right = Skills_Find(skills, hero->right_skill);
    skills->left  = Skills_CanSelect(skills, skills->left, false) ? skills->left : NO_SKILL;
    skills->right = Skills_CanSelect(skills, skills->right, true) ? skills->right : NO_SKILL;
    for (int i = 0; i < HERO_HOTKEY_COUNT; i++) {
        skills->hotkeys[i] = Skills_Find(skills, hero->hotkeys[i]);
    }
}

static int Skills__GetId(const Skills *skills, int index) {
    return index == NO_SKILL ? SKILL_ID_ATTACK : skills->infos[index].id;
}

int Skills_GetTotal(const Skills *skills) { return skills->count + skills->borrowed; }

bool Skills_IsBorrowed(const Skills *skills, int index) { return index >= skills->count; }

int Skills_GetLevel(const Skills *skills, int index) {
    if (skills->levels[index] == 0) {
        return 0;
    }
    const int command = Skills_Find(skills, SKILL_BATTLE_COMMAND);
    const int more    = command != NO_SKILL && command != index && skills->times[command] > 0 ? 1 : 0;
    return skills->levels[index] + skills->bonus[index] + more;
}

bool Skills_FindInfo(const DataTable *table, int id, SkillInfo *info) {
    const int row = DataTable_FindRow(table, "Id", id);
    if (row == DATA_TABLE_NOT_FOUND) {
        return false;
    }
    Skills__LoadInfo(info, table, row);
    return true;
}

void Skills_SetBorrowed(Skills *skills, const DataTable *table, const SkillCharges *items, int count) {
    // Keep the chosen ones, although their places may change
    const int left  = skills->left >= skills->count ? skills->infos[skills->left].id : 0;
    const int right = skills->right >= skills->count ? skills->infos[skills->right].id : 0;
    skills->left    = left != 0 ? NO_SKILL : skills->left;
    skills->right   = right != 0 ? NO_SKILL : skills->right;
    for (int i = 0; i < HERO_HOTKEY_COUNT; i++) {
        skills->hotkeys[i] = skills->hotkeys[i] >= skills->count ? NO_SKILL : skills->hotkeys[i];
    }
    skills->borrowed = 0;
    for (int i = 0; i < count && skills->borrowed < SKILL_BORROWED_MAX; i++) {
        const int index = skills->count + skills->borrowed;
        const int row   = DataTable_FindRow(table, "Id", items[i].id);
        if (row == DATA_TABLE_NOT_FOUND) {
            continue;
        }
        Skills__LoadInfo(&skills->infos[index], table, row);
        for (int k = 0; k < SKILL_REQUIRED_COUNT; k++) {
            skills->infos[index].required[k] = NO_SKILL;
        }
        skills->levels[index]  = items[i].level;
        skills->bonus[index]   = 0;
        skills->charges[index] = items[i].charges;
        skills->left           = items[i].id == left ? index : skills->left;
        skills->right          = items[i].id == right ? index : skills->right;
        skills->borrowed++;
    }
}

void Skills_Store(const Skills *skills, HeroSave *hero) {
    hero->skill_count = 0;
    for (int i = 0; i < skills->count; i++) {
        if (skills->levels[i] > 0) {
            hero->skills[hero->skill_count++] = (HeroSkill){skills->infos[i].id, skills->levels[i]};
        }
    }
    hero->left_skill  = Skills__GetId(skills, skills->left);
    hero->right_skill = Skills__GetId(skills, skills->right);
    for (int i = 0; i < HERO_HOTKEY_COUNT; i++) {
        hero->hotkeys[i] = Skills__GetId(skills, skills->hotkeys[i]);
    }
}

const char *Skills_GetObstacle(const Skills *skills, int index, int hero_level, int points) {
    const SkillInfo *info = &skills->infos[index];
    if (info->kind == SKILL_KIND_MISSING) {
        return "Not implemented yet";
    }
    if (skills->levels[index] >= HERO_SKILL_LEVEL_MAX) {
        return "This is the highest level";
    }
    for (int i = 0; i < SKILL_REQUIRED_COUNT; i++) {
        if (info->required[i] != NO_SKILL && skills->levels[info->required[i]] == 0) {
            return "Learn the skills above it first";
        }
    }
    if (hero_level < info->required_level + skills->levels[index]) {
        return "Your level is too low";
    }
    return points <= 0 ? "You have no skill points" : NULL;
}

bool Skills_Learn(Skills *skills, int index, int hero_level, int *points) {
    const char *obstacle = Skills_GetObstacle(skills, index, hero_level, *points);
    if (obstacle != NULL) {
        return false;
    }
    skills->levels[index]++;
    (*points)--;
    return true;
}

bool Skills_CanSelect(const Skills *skills, int index, bool right) {
    if (index == NO_SKILL) {
        return true;
    }
    const SkillInfo *info = &skills->infos[index];
    return skills->levels[index] > 0 && (!Skills_IsBorrowed(skills, index) || skills->charges[index] > 0) &&
           info->kind > SKILL_KIND_PASSIVE && (right || !info->right_only);
}

bool Skills_IsActive(const Skills *skills, int index) {
    const SkillKind kind = skills->infos[index].kind;
    if (skills->levels[index] == 0) {
        return false;
    }
    return (kind == SKILL_KIND_AURA && index == skills->right) ||
           (kind == SKILL_KIND_SUMMON && skills->allies[index] > 0) ||
           (kind == SKILL_KIND_BUFF && (skills->times[index] > 0 || skills->absorb[index] > 0));
}

int Skills_GetValue(const SkillInfo *info, int first, int level) {
    return info->parameters[PARAMETER(first)] + (info->parameters[PARAMETER(first + 1)] * (level - 1));
}

int Skills_GetPart(const SkillInfo *info, int first, int level) {
    const int min = info->parameters[PARAMETER(first)];
    const int max = info->parameters[PARAMETER(first + 1)];
    return min + ((max - min) * (110 * level / (level + 6)) / 100);
}

double Skills_GetMana(const SkillInfo *info, int level) {
    const int result = info->mana + (info->mana_gain * (level - 1));
    return result > 0 ? result / 256.0 : 0;
}

int Skills_GetStrikeCount(const SkillInfo *info, int level) {
    if (info->id == SKILL_JAB) {
        return 3;
    }
    if (info->id == SKILL_DOUBLE_SWING || info->id == SKILL_FRENZY || info->id == SKILL_DRAGON_CLAW) {
        return 2;
    }
    if (info->id == SKILL_ZEAL) {
        const int count = info->parameters[PARAMETER(5)] + level - 1;
        return count > info->parameters[PARAMETER(6)] ? info->parameters[PARAMETER(6)] : count;
    }
    return 1;
}

int Skills_GetMissileCount(const SkillInfo *info, int level) {
    int result = 1;
    switch (info->id) {
    case SKILL_MULTIPLE_SHOT:
    case SKILL_CHARGED_BOLT:
    case SKILL_TEETH:
        result = Skills_GetValue(info, 1, level);
        break;
    case SKILL_FIRESTORM:
    case SKILL_TWISTER:
        result = info->parameters[PARAMETER(1)];
        break;
    case SKILL_ARCTIC_BLAST:
    case SKILL_INFERNO:
        result = 3;
        break;
    case SKILL_POISON_NOVA:
        result = 24;
        break;
    case SKILL_SHOCK_WAVE:
        result = WAVE_PARTS;
        break;
    case SKILL_DOUBLE_THROW:
        result = 2;
        break;
    case SKILL_STRAFE:
        result = info->parameters[PARAMETER(3)] + level;
        result = result > info->parameters[PARAMETER(4)] ? info->parameters[PARAMETER(4)] : result;
        break;
    case SKILL_POISON_CREEPER:
        result = CREEPERS;
        break;
    case SKILL_SHOCK_WEB:
        result = info->parameters[PARAMETER(1)] + (level / (info->parameters[PARAMETER(2)] + 1));
        break;
    default:
        break;
    }
    return result < 1 ? 1 : (result > 24 ? 24 : result);
}

static int Skills__GetGain(const int *gains, int level) {
    const int low    = level > 8 ? 7 : level - 1;
    const int middle = level > 16 ? 8 : (level > 8 ? level - 8 : 0);
    const int high   = level > 16 ? level - 16 : 0;
    return (gains[0] * low) + (gains[1] * middle) + (gains[2] * high);
}

static void Skills__AddDamage(Hit *hit, Element element, double min, double max) {
    hit->min[element] += min;
    hit->max[element] += max;
}

static int Skills__GetLevelOf(const Skills *skills, int id) {
    const int index = Skills_Find(skills, id);
    return index == NO_SKILL ? 0 : Skills_GetLevel(skills, index);
}

static int Skills__GetSkeletonLimit(int level) {
    return level <= SKELETONS_FULL_RATE
               ? level
               : SKELETONS_FULL_RATE + ((level - SKELETONS_FULL_RATE + 2) / SKELETONS_FULL_RATE);
}

// All golems have a part of what the mastery adds
static void Skills__MakeGolem(const Skills *skills, Summon *golem, const char *monster, const char *sound) {
    const int mastery = Skills__GetLevelOf(skills, SKILL_GOLEM_MASTERY);
    const int row     = Skills_Find(skills, SKILL_GOLEM_MASTERY);
    golem->monster    = monster;
    golem->sound      = sound;
    golem->group      = SKILL_CLAY_GOLEM;
    if (mastery > 0) {
        golem->life_percent += skills->infos[row].parameters[PARAMETER(1)] * mastery;
    }
}

static void Skills__MakeSentry(Summon *sentry, const char *monster, SummonShot shot, int blows, int count) {
    sentry->monster      = monster;
    sentry->sound        = "ESOUND_ASSASSIN_SUMMON";
    sentry->group        = SKILL_CHARGED_BOLT_SENTRY;
    sentry->limit        = SENTRIES;
    sentry->rooted       = true;
    sentry->ignored      = true;
    sentry->shot         = shot;
    sentry->shot_count   = count;
    sentry->blows        = blows;
    sentry->milliseconds = SENTRY_TIME;
}

Summon Skills_GetSummon(const Skills *skills, int index, int hero_level) {
    const SkillInfo   *info   = &skills->infos[index];
    const int          level  = Skills_GetLevel(skills, index);
    const int          gain   = Skills__GetGain(info->damage_gains, level);
    const SkillBonuses none   = {0};
    const Fighter      nobody = {0};
    const int          second = Skills_GetValue(info, 1, level); // What many of them grow with
    Summon             result = {.skill      = info->id,
                                 .group      = info->id,
                                 .limit      = 1,
                                 .pack       = 1,
                                 .level      = hero_level,
                                 .min_damage = info->min_damage + gain,
                                 .max_damage = info->max_damage + gain,
                                 .attack     = hero_level * SUMMON_ATTACK,
                                 .pause      = SHOT_PAUSE,
                                 .shot_count = 1,
                                 .hit        = Skills_GetHit(info, level, &nobody, &none)};
    const int          resist = Skills_Find(skills, SKILL_SUMMON_RESIST);
    if (resist != NO_SKILL && skills->levels[resist] > 0) {
        result.resistance = Skills_GetPart(&skills->infos[resist], 1, Skills_GetLevel(skills, resist));
    }
    result.hit.min[ELEMENT_PHYSICAL] = result.hit.max[ELEMENT_PHYSICAL] = 0; // It is in the blows already
    switch (info->id) {
    case SKILL_RAISE_SKELETON:
    case SKILL_SKELETAL_MAGE: {
        const int  mastery  = Skills__GetLevelOf(skills, SKILL_SKELETON_MASTERY);
        const int  row      = Skills_Find(skills, SKILL_SKELETON_MASTERY);
        const bool mage     = info->id == SKILL_SKELETAL_MAGE;
        result.monster      = mage ? "NecroMage" : "NecroSkeleton";
        result.sound        = "ESOUND_SKELETON_RAISE";
        result.needs_corpse = true;
        result.limit        = Skills__GetSkeletonLimit(level);
        result.life_percent = (level - 1) * SKELETON_LIFE;
        if (mastery > 0) {
            result.life        = skills->infos[row].parameters[PARAMETER(1)] * mastery;
            result.min_damage += skills->infos[row].parameters[PARAMETER(2)] * mastery;
            result.max_damage += skills->infos[row].parameters[PARAMETER(2)] * mastery;
        }
        if (mage) { // The table has no numbers for their magic
            result.shot                   = SUMMON_SHOT_MAGE;
            result.hit.min[ELEMENT_MAGIC] = result.min_damage + (level * MAGE_DAMAGE);
            result.hit.max[ELEMENT_MAGIC] = result.max_damage + (level * MAGE_DAMAGE * 2);
        }
        break;
    }
    case SKILL_CLAY_GOLEM:
        result.life_percent   = info->parameters[PARAMETER(1)] * (level - 1);
        result.damage_percent = info->parameters[PARAMETER(2)] * (level - 1);
        Skills__MakeGolem(skills, &result, "ClayGolem", "ESOUND_GOLEMCLAY_SPAWN");
        break;
    case SKILL_BLOOD_GOLEM:
        result.damage_percent = info->parameters[PARAMETER(4)] * (level - 1);
        result.life_part      = Skills_GetPart(info, 1, level) * info->parameters[PARAMETER(3)] / 100;
        Skills__MakeGolem(skills, &result, "BloodGolem", "ESOUND_GOLEMBLOOD_SPAWN");
        break;
    case SKILL_IRON_GOLEM:
        // TODO: It should be made of an item that lies on the ground, and get its properties
        result.thorns = second;
        Skills__MakeGolem(skills, &result, "IronGolem", "ESOUND_GOLEMIRON_SPAWN");
        break;
    case SKILL_FIRE_GOLEM:
        result.damage_percent        = Skills_GetValue(info, 3, level);
        result.aura                  = GOLEM_AURA;
        result.hit.min[ELEMENT_FIRE] = Skills_GetValue(info, 5, level);
        result.hit.max[ELEMENT_FIRE] = Skills_GetValue(info, 5, level) * 2;
        Skills__MakeGolem(skills, &result, "FireGolem", "ESOUND_GOLEMFIRE_SPAWN");
        break;
    case SKILL_REVIVE:
        result.monster      = NULL;
        result.sound        = "ESOUND_NECROMANCER_REVIVE_CAST";
        result.needs_corpse = true;
        result.limit        = level;
        result.life_percent = info->parameters[PARAMETER(1)];
        result.milliseconds = info->parameters[PARAMETER(3)] * MILLISECONDS;
        break;
    case SKILL_BONE_WALL:
    case SKILL_BONE_PRISON:
        result.code         = "BW";
        result.sound        = "ESOUND_NECROMANCER_BONE_CAST";
        result.pack         = info->id == SKILL_BONE_WALL ? BONE_WALL_PARTS : BONE_PRISON_PARTS;
        result.limit        = result.pack * BONE_WALLS;
        result.ring         = info->id == SKILL_BONE_PRISON;
        result.rooted       = true;
        result.idle         = true;
        result.life         = BONE_LIFE + (BONE_LIFE * info->parameters[PARAMETER(1)] * (level - 1) / 100);
        result.milliseconds = info->parameters[PARAMETER(2)] * MILLISECONDS;
        break;
    case SKILL_RAVEN:
        result.monster = "Druid Hawk";
        result.sound   = "ESOUND_DRUID_SUMMON";
        result.limit   = info->parameters[PARAMETER(2)];
        result.blows   = Skills_GetValue(info, 5, level);
        break;
    case SKILL_SPIRIT_WOLF:
        result.monster  = "Druid Spirit Wolf";
        result.sound    = "ESOUND_DRUID_SUMMON";
        result.limit    = info->parameters[PARAMETER(3)];
        result.attack  += result.attack * second / 100;
        break;
    case SKILL_DIRE_WOLF:
        result.monster      = "Druid Fenris";
        result.sound        = "ESOUND_DRUID_SUMMON";
        result.limit        = info->parameters[PARAMETER(3)];
        result.life_percent = second;
        break;
    case SKILL_GRIZZLY:
        result.monster        = "Druid Bear";
        result.sound          = "ESOUND_DRUID_SUMMON";
        result.damage_percent = second;
        break;
    case SKILL_OAK_SAGE:
    case SKILL_HEART_OF_WOLVERINE:
    case SKILL_SPIRIT_OF_BARBS:
        result.monster      = info->id == SKILL_OAK_SAGE             ? "Oak Sage"
                              : info->id == SKILL_HEART_OF_WOLVERINE ? "Heart of Wolverine"
                                                                     : "Spirit of Barbs";
        result.sound        = "ESOUND_DRUID_SUMMON";
        result.group        = SKILL_OAK_SAGE;
        result.idle         = true;
        result.life_percent = info->id == SKILL_OAK_SAGE ? 0 : info->parameters[PARAMETER(1)] * (level - 1);
        break;
    case SKILL_DECOY:
        result.monster      = "Dopplezon";
        result.sound        = "ESOUND_AMAZON_VALKYRIE_CAST";
        result.rooted       = true;
        result.idle         = true;
        result.life_percent = -info->parameters[PARAMETER(3)];
        result.milliseconds = second * MILLISECONDS;
        break;
    case SKILL_VALKYRIE:
        result.monster         = "Valkyrie";
        result.sound           = "ESOUND_AMAZON_VALKYRIE_CAST";
        result.life_percent    = info->parameters[PARAMETER(1)] * (level - 1);
        result.damage_percent  = info->parameters[PARAMETER(2)] * (level - 1);
        result.attack         += result.attack * info->parameters[PARAMETER(4)] * (level - 1) / 100;
        break;
    case SKILL_HYDRA:
        result.monster      = "Hydra";
        result.sound        = "ESOUND_SORCERESS_CAST_FIRE";
        result.pack         = HYDRA_HEADS;
        result.limit        = HYDRA_HEADS * HYDRAS;
        result.rooted       = true;
        result.ignored      = true;
        result.ring         = true;
        result.shot         = SUMMON_SHOT_FIRE;
        result.milliseconds = second * MILLISECONDS;
        break;
    case SKILL_GRIM_WARD:
        result.code         = "67";
        result.sound        = "ESOUND_BARBARIAN_GRIMWARD_1";
        result.needs_corpse = true;
        result.rooted       = true;
        result.idle         = true;
        result.ignored      = true;
        result.scares       = true;
        result.limit        = WARDS;
        result.aura         = second;
        result.milliseconds = Skills_GetValue(info, 3, level) * MILLISECONDS;
        break;
    case SKILL_BLADE_SENTINEL:
        result.monster      = "Blade Creeper";
        result.sound        = "ESOUND_ASSASSIN_BLADEFURY_THROW_1";
        result.limit        = info->parameters[PARAMETER(3)];
        result.ignored      = true;
        result.milliseconds = second * MILLISECONDS;
        break;
    case SKILL_CHARGED_BOLT_SENTRY:
        Skills__MakeSentry(&result, "Charged Bolt Sentry", SUMMON_SHOT_BOLTS, info->parameters[PARAMETER(1)],
                           Skills_GetValue(info, 3, level));
        break;
    case SKILL_WAKE_OF_FIRE:
        Skills__MakeSentry(&result, "Wake of Destruction", SUMMON_SHOT_FLAME, second, WAKE_PARTS);
        break;
    case SKILL_LIGHTNING_SENTRY:
        Skills__MakeSentry(&result, "Lightning Sentry", SUMMON_SHOT_BEAM, second, 1);
        break;
    case SKILL_INFERNO_SENTRY:
        Skills__MakeSentry(&result, "Inferno Sentry", SUMMON_SHOT_FLAME, second, 1);
        break;
    case SKILL_DEATH_SENTRY:
        Skills__MakeSentry(&result, "Death Sentry", SUMMON_SHOT_BEAM, second, 1);
        result.explodes_corpses = true;
        break;
    default: // Shadows of the assassin
        result.monster       = "Shadow Warrior";
        result.sound         = "ESOUND_ASSASSIN_SUMMON";
        result.group         = SKILL_SHADOW_WARRIOR;
        result.shadow        = true;
        result.life_percent  = info->parameters[PARAMETER(1)] * (level - 1);
        result.attack       += result.attack * info->parameters[PARAMETER(2)] * (level - 1) / 100;
        result.min_damage    = hero_level + level;
        result.max_damage    = (hero_level + level) * (info->id == SKILL_SHADOW_MASTER ? 3 : 2);
        if (info->id == SKILL_SHADOW_MASTER) {
            result.resistance = Skills_GetPart(info, 3, level);
        }
        break;
    }
    const bool one_each = info->id == SKILL_RAVEN || info->id == SKILL_SPIRIT_WOLF || info->id == SKILL_DIRE_WOLF;
    if (one_each && result.limit > level) {
        result.limit = level;
    }
    return result;
}

Hit Skills_GetHit(const SkillInfo *info, int level, const Fighter *fighter, const SkillBonuses *bonuses) {
    Hit          result = {.fighter = *fighter, .critical = bonuses->critical};
    const double unit   = info->ticks * (double)(1 << info->damage_shift) / 256.0;
    const int    gain   = Skills__GetGain(info->damage_gains, level);
    const bool   weapon = info->kind == SKILL_KIND_STRIKE || info->kind == SKILL_KIND_SHOT ||
                        info->kind == SKILL_KIND_THROW ||
                        (info->kind == SKILL_KIND_MOVE && info->id != SKILL_TELEPORT && info->id != SKILL_LEAP);
    int    percent = 100;
    double bonus   = 0;
    switch (info->id) {
    case SKILL_BASH:
        bonus       = Skills_GetValue(info, 3, level);
        percent     = 100 + Skills_GetValue(info, 1, level);
        result.push = PUSH_DISTANCE;
        break;
    case SKILL_MOLTEN_BOULDER:
        result.push = PUSH_DISTANCE;
        break;
    case SKILL_SACRIFICE:
    case SKILL_CONCENTRATE:
        percent = 100 + Skills_GetValue(info, 1, level);
        break;
    case SKILL_BERSERK:
        percent               = 100 + Skills_GetValue(info, 1, level);
        result.weapon_element = ELEMENT_MAGIC;
        break;
    case SKILL_DRAGON_TALON:
        percent     = 100 + Skills_GetValue(info, 1, level);
        result.push = PUSH_DISTANCE;
        break;
    case SKILL_JAB:
        percent = 100 + Skills_GetValue(info, 3, level);
        break;
    case SKILL_STUN:
    case SKILL_ICE_BLAST:
        result.stun = Skills_GetValue(info, 1, level) * MILLISECONDS;
        break;
    case SKILL_GLACIAL_SPIKE:
        result.stun = Skills_GetValue(info, 3, level) * MILLISECONDS;
        break;
    case SKILL_ICE_ARROW:
        result.stun = (info->element_time + (info->element_time_gain * (level - 1))) * MILLISECONDS;
        break;
    case SKILL_TWISTER:
        result.stun = info->parameters[PARAMETER(2)] * MILLISECONDS;
        break;
    case SKILL_PSYCHIC_HAMMER:
        result.stun = 1000;
        result.push = PUSH_DISTANCE;
        break;
    case SKILL_HOLY_BOLT:
        result.undead_only = true;
        break;
    case SKILL_FREEZING_ARROW:
        result.stun = (info->element_time + (info->element_time_gain * (level - 1))) * MILLISECONDS;
        break;
    case SKILL_GUIDED_ARROW:
        percent = 100 + Skills_GetValue(info, 3, level);
        break;
    case SKILL_STRAFE:
        percent = 100 + Skills_GetValue(info, 1, level);
        break;
    case SKILL_CHARGED_STRIKE:
        result.split = info->parameters[PARAMETER(1)];
        break;
    case SKILL_LIGHTNING_STRIKE:
        result.jumps = Skills_GetValue(info, 3, level);
        break;
    case SKILL_LIGHTNING_FURY:
    case SKILL_FIST_OF_THE_HEAVENS:
        result.split = Skills_GetValue(info, 1, level);
        break;
    case SKILL_FROZEN_ORB:
        result.split = ORB_SPLIT;
        break;
    case SKILL_CHAIN_LIGHTNING:
        result.jumps = Skills_GetValue(info, 3, level) / 5; // The table has fifths
        break;
    case SKILL_CONVERSION:
        result.convert      = Skills_GetPart(info, 3, level);
        result.convert_time = Skills_GetValue(info, 1, level) * MILLISECONDS;
        break;
    case SKILL_MIND_BLAST:
        result.stun         = Skills_GetValue(info, 1, level) * MILLISECONDS;
        result.convert      = Skills_GetPart(info, 5, level);
        result.convert_time = info->parameters[PARAMETER(3)] * MILLISECONDS;
        break;
    case SKILL_IMPALE:
        percent = Skills_GetValue(info, 1, level);
        break;
    case SKILL_FEND:
    case SKILL_CHARGE:
    case SKILL_LEAP_ATTACK:
    case SKILL_FURY:
        percent = 100 + Skills_GetValue(info, 3, level);
        break;
    case SKILL_WHIRLWIND:
    case SKILL_FRENZY:
    case SKILL_DRAGON_CLAW:
        percent = 100 + Skills_GetValue(info, 1, level);
        break;
    case SKILL_DRAGON_FLIGHT:
        percent     = 100 + Skills_GetValue(info, 1, level);
        result.push = PUSH_DISTANCE;
        break;
    case SKILL_DRAGON_TAIL:
        result.push = PUSH_DISTANCE;
        break;
    case SKILL_SMITE:
        percent     = 100 + Skills_GetValue(info, 3, level);
        result.stun = Skills_GetValue(info, 1, level) * MILLISECONDS;
        result.push = 1;
        break;
    case SKILL_VENGEANCE: {
        const int part = Skills_GetValue(info, 1, level);
        for (int i = ELEMENT_FIRE; i <= ELEMENT_LIGHTNING; i++) {
            Skills__AddDamage(&result, (Element)i, fighter->min_damage * part / 100.0,
                              fighter->max_damage * part / 100.0);
        }
        result.chill = info->element_time * MILLISECONDS;
        break;
    }
    case SKILL_TELEKINESIS:
        result.stun = TELEKINESIS_STUN;
        result.push = 1;
        break;
    case SKILL_BLADES_OF_ICE:
        result.stun = info->element_time * MILLISECONDS / 2;
        break;
    case SKILL_PHOENIX_STRIKE: // The table has no numbers for it
        Skills__AddDamage(&result, ELEMENT_FIRE, PHOENIX_DAMAGE * level, PHOENIX_DAMAGE * level * 2);
        break;
    case SKILL_FERAL_RAGE:
        percent = 100 + Skills_GetValue(info, 5, level);
        break;
    case SKILL_MAUL:
        result.stun = Skills_GetPart(info, 5, level) * MILLISECONDS;
        break;
    case SKILL_HUNGER:
        percent           = 100 + info->parameters[PARAMETER(5)];
        result.life_steal = Skills_GetPart(info, 1, level);
        result.mana_steal = Skills_GetPart(info, 3, level);
        break;
    case SKILL_SHOCK_WAVE:
        result.stun = Skills_GetValue(info, 1, level) * MILLISECONDS;
        break;
    case SKILL_WAR_CRY:
        result.stun = Skills_GetValue(info, 1, level) * MILLISECONDS;
        break;
    default:
        break;
    }
    if (weapon) {
        const int part                = info->kind == SKILL_KIND_SHOT ? info->weapon_part : FULL_WEAPON;
        const int attack              = info->attack + (info->attack_gain * (level - 1));
        result.weapon                 = true;
        result.fighter.attack_rating += fighter->attack_rating * attack / 100;
        result.fighter.min_damage     = (fighter->min_damage * percent * part / (100 * FULL_WEAPON)) + (int)bonus;
        result.fighter.max_damage     = (fighter->max_damage * percent * part / (100 * FULL_WEAPON)) + (int)bonus;
    }
    Skills__AddDamage(&result, ELEMENT_PHYSICAL, (info->min_damage + gain) * unit, (info->max_damage + gain) * unit);
    if (info->max_element > 0) {
        const int    element_gain = Skills__GetGain(info->element_gains, level);
        const double mastery      = (100 + bonuses->elements[info->element]) / 100.0;
        // Poison is given for each tick
        const int    ticks  = info->element_time + (info->element_time_gain * (level - 1));
        const double amount = unit * mastery * (info->element == ELEMENT_POISON ? ticks : 1);
        Skills__AddDamage(&result, info->element, (info->min_element + element_gain) * amount,
                          (info->max_element + element_gain) * amount);
        result.poison_time = info->element == ELEMENT_POISON ? ticks * MILLISECONDS : 0;
        if (info->element == ELEMENT_COLD) {
            result.chill = (info->element_time + (info->element_time_gain * (level - 1))) * MILLISECONDS;
        }
    }
    return result;
}

static bool Skills__IsWeaponOneOf(const ItemKind *weapon, const char *const *types, int count) {
    for (int i = 0; weapon != NULL && i < count; i++) {
        if (strcmp(weapon->type, types[i]) == 0) {
            return true;
        }
    }
    return false;
}

#define IS_ONE_OF(weapon, ...)                                                                                         \
    Skills__IsWeaponOneOf(weapon, (const char *const[]){__VA_ARGS__},                                                  \
                          (int)(sizeof((const char *const[]){__VA_ARGS__}) / sizeof(char *)))

static bool Skills__IsSpear(const ItemKind *weapon) { return IS_ONE_OF(weapon, "spea", "aspe", "jave", "ajav"); }

// Some passive skills only work with certain weapons
static bool Skills__IsMastered(int id, const ItemKind *weapon) {
    switch (id) {
    case SKILL_SWORD_MASTERY:
        return IS_ONE_OF(weapon, "swor", "knif", "tkni");
    case SKILL_AXE_MASTERY:
        return IS_ONE_OF(weapon, "axe", "taxe");
    case SKILL_MACE_MASTERY:
        return IS_ONE_OF(weapon, "mace", "club", "hamm", "scep", "wand");
    case SKILL_POLE_ARM_MASTERY:
        return IS_ONE_OF(weapon, "pole");
    case SKILL_SPEAR_MASTERY:
        return Skills__IsSpear(weapon);
    case SKILL_CLAW_MASTERY:
    case SKILL_WEAPON_BLOCK:
        return IS_ONE_OF(weapon, "h2h", "h2h2");
    case SKILL_THROWING_MASTERY:
        return weapon != NULL && weapon->missile > 0;
    case SKILL_PENETRATE:
        return weapon != NULL && weapon->ammunition[0] != '\0';
    default:
        return true;
    }
}

const char *Skills_GetWeaponObstacle(const SkillInfo *info, const ItemKind *weapon) {
    const bool launcher = weapon != NULL && weapon->ammunition[0] != '\0';
    if (info->kind == SKILL_KIND_SHOT) {
        return launcher ? NULL : "This skill needs a bow or a crossbow";
    }
    if (info->kind == SKILL_KIND_THROW) {
        const bool any = info->id == SKILL_DOUBLE_THROW || IS_ONE_OF(weapon, "jave", "ajav");
        return weapon != NULL && weapon->missile > 0 && any ? NULL : "This skill needs a weapon to throw";
    }
    const bool claws = info->id == SKILL_FISTS_OF_FIRE || info->id == SKILL_CLAWS_OF_THUNDER ||
                       info->id == SKILL_BLADES_OF_ICE || info->id == SKILL_DRAGON_CLAW;
    if (claws && !IS_ONE_OF(weapon, "h2h", "h2h2")) {
        return "This skill needs a claw";
    }
    if (info->id == SKILL_POISON_DAGGER && !IS_ONE_OF(weapon, "knif", "tkni")) {
        return "This skill needs a dagger";
    }
    const bool kick =
        info->id == SKILL_DRAGON_TALON || info->id == SKILL_DRAGON_TAIL || info->id == SKILL_DRAGON_FLIGHT;
    const bool move = info->kind == SKILL_KIND_MOVE && info->id != SKILL_TELEPORT && info->id != SKILL_LEAP;
    if ((info->kind != SKILL_KIND_STRIKE && !move) || kick) {
        return NULL;
    }
    if ((info->id == SKILL_JAB || info->id == SKILL_POWER_STRIKE || info->id == SKILL_CHARGED_STRIKE ||
         info->id == SKILL_LIGHTNING_STRIKE || info->id == SKILL_IMPALE || info->id == SKILL_FEND) &&
        !Skills__IsSpear(weapon)) {
        return "This skill needs a spear or a javelin";
    }
    return launcher ? "This skill does not work with a bow" : NULL;
}

// What gets through the first skill may still be avoided by the next one
static void Skills__AddChance(int *chance, int percent) { *chance = 100 - ((100 - *chance) * (100 - percent) / 100); }

static void Skills__AddResistances(SkillBonuses *result, int percent) {
    for (int i = ELEMENT_FIRE; i < ELEMENT_COUNT; i++) {
        result->resistances[i] += i == ELEMENT_MAGIC ? 0 : percent;
    }
}

// The element of the skill burns with every blow
static void Skills__AddExtra(SkillBonuses *result, const SkillInfo *info, int level) {
    // Poison is given for each tick
    const int    time                 = info->element == ELEMENT_POISON ? info->element_time : 1;
    const double unit                 = (double)(1 << info->damage_shift) * time / 256.0;
    const int    gain                 = Skills__GetGain(info->element_gains, level);
    const int    max                  = (int)((info->max_element + gain) * unit);
    result->min_extra[info->element] += (int)((info->min_element + gain) * unit);
    result->max_extra[info->element] += max > 1 ? max : 1;
}

static void Skills__AddBonuses(SkillBonuses *result, const SkillInfo *info, int level) {
    switch (info->id) {
    case SKILL_CRITICAL_STRIKE:
        result->critical += Skills_GetPart(info, 1, level);
        break;
    case SKILL_PENETRATE:
        result->attack += Skills_GetValue(info, 1, level);
        break;
    case SKILL_WARMTH:
        result->mana_recovery += Skills_GetValue(info, 1, level);
        break;
    case SKILL_FIRE_MASTERY:
        result->elements[ELEMENT_FIRE] += Skills_GetValue(info, 1, level);
        break;
    case SKILL_LIGHTNING_MASTERY:
        result->elements[ELEMENT_LIGHTNING] += Skills_GetValue(info, 1, level);
        break;
    case SKILL_SWORD_MASTERY:
    case SKILL_AXE_MASTERY:
    case SKILL_MACE_MASTERY:
    case SKILL_POLE_ARM_MASTERY:
    case SKILL_SPEAR_MASTERY:
    case SKILL_THROWING_MASTERY:
        result->damage += MASTERY_DAMAGE + (MASTERY_GAIN * (level - 1));
        result->attack += MASTERY_ATTACK + (MASTERY_GAIN * (level - 1));
        break;
    case SKILL_CLAW_MASTERY:
        result->attack += Skills_GetValue(info, 1, level);
        result->damage += Skills_GetValue(info, 3, level);
        break;
    case SKILL_DODGE:
        Skills__AddChance(&result->dodge, Skills_GetPart(info, 1, level));
        break;
    case SKILL_AVOID:
        Skills__AddChance(&result->avoid, Skills_GetPart(info, 1, level));
        break;
    case SKILL_EVADE:
    case SKILL_WEAPON_BLOCK:
        Skills__AddChance(&result->dodge, Skills_GetPart(info, 1, level));
        Skills__AddChance(&result->avoid, Skills_GetPart(info, 1, level));
        break;
    case SKILL_PIERCE:
        result->pierce += Skills_GetPart(info, 1, level);
        break;
    case SKILL_COLD_MASTERY:
        // TODO: This should lower the resistance of the monsters instead
        result->elements[ELEMENT_COLD] += Skills_GetPart(info, 1, level);
        break;
    case SKILL_INCREASED_STAMINA:
        result->stamina += Skills_GetValue(info, 1, level);
        break;
    case SKILL_INCREASED_SPEED:
        result->walk_speed += Skills_GetPart(info, 1, level);
        break;
    case SKILL_NATURAL_RESISTANCE:
    case SKILL_FADE:
        Skills__AddResistances(result, Skills_GetPart(info, 1, level));
        break;
    case SKILL_SALVATION:
        Skills__AddResistances(result, Skills_GetPart(info, 3, level));
        result->resistances[ELEMENT_POISON] -= Skills_GetPart(info, 3, level); // Not that one
        break;
    case SKILL_RESIST_FIRE:
        result->resistances[ELEMENT_FIRE] += Skills_GetPart(info, 3, level);
        break;
    case SKILL_RESIST_COLD:
        result->resistances[ELEMENT_COLD] += Skills_GetPart(info, 3, level);
        break;
    case SKILL_RESIST_LIGHTNING:
        result->resistances[ELEMENT_LIGHTNING] += Skills_GetPart(info, 3, level);
        break;
    case SKILL_VIGOR:
        result->walk_speed += Skills_GetPart(info, 5, level);
        break;
    case SKILL_MEDITATION:
        result->mana_recovery += Skills_GetValue(info, 3, level);
        break;
    case SKILL_FANATICISM:
        result->attack_speed += Skills_GetPart(info, 3, level);
        result->damage       += Skills_GetValue(info, 5, level);
        result->attack       += info->attack + (info->attack_gain * (level - 1));
        break;
    case SKILL_THORNS:
        result->thorns += Skills_GetValue(info, 3, level);
        break;
    case SKILL_HOLY_FIRE:
    case SKILL_HOLY_SHOCK:
    case SKILL_ENCHANT:
    case SKILL_VENOM:
        Skills__AddExtra(result, info, level);
        break;
    case SKILL_SHIVER_ARMOR:
    case SKILL_CHILLING_ARMOR:
        result->defense += Skills_GetValue(info, 1, level);
        result->retaliation +=
            (info->min_element + info->max_element) / 2 + Skills__GetGain(info->element_gains, level);
        break;
    case SKILL_ENERGY_SHIELD:
        result->mana_shield = Skills_GetPart(info, 3, level);
        result->mana_price  = info->parameters[PARAMETER(5)] * 100 / 4; // The table has fourths
        break;
    case SKILL_HOLY_SHIELD:
        result->defense += Skills_GetValue(info, 3, level);
        result->block   += Skills_GetPart(info, 5, level);
        break;
    case SKILL_WEREWOLF:
        result->stamina      += info->parameters[PARAMETER(1)];
        result->life         += info->parameters[PARAMETER(2)];
        result->attack       += info->attack + (info->attack_gain * (level - 1));
        result->attack_speed += Skills_GetPart(info, 3, level);
        break;
    case SKILL_WEREBEAR:
        result->damage  += Skills_GetValue(info, 1, level);
        result->defense += Skills_GetValue(info, 3, level);
        result->life    += Skills_GetValue(info, 5, level);
        break;
    case SKILL_LYCANTHROPY:
        result->life += Skills_GetValue(info, 3, level);
        break;
    case SKILL_OAK_SAGE:
        result->life += Skills_GetValue(info, 1, level);
        break;
    case SKILL_HEART_OF_WOLVERINE:
        result->attack += Skills_GetValue(info, 3, level);
        result->damage += Skills_GetValue(info, 5, level);
        break;
    case SKILL_SPIRIT_OF_BARBS:
        result->thorns += Skills_GetValue(info, 3, level);
        break;
    case SKILL_MIGHT:
    case SKILL_CONCENTRATION:
        result->damage += Skills_GetValue(info, 3, level);
        break;
    case SKILL_BLESSED_AIM:
        result->attack += Skills_GetValue(info, 3, level);
        break;
    case SKILL_DEFIANCE:
        result->defense += Skills_GetValue(info, 3, level);
        break;
    case SKILL_PRAYER:
        result->life_recovery += Skills_GetValue(info, 3, level) / 2.0; // Every two seconds
        break;
    case SKILL_IRON_SKIN:
    case SKILL_FROZEN_ARMOR:
    case SKILL_SHOUT:
        result->defense += Skills_GetValue(info, 1, level);
        break;
    case SKILL_BATTLE_ORDERS:
        result->life += Skills_GetValue(info, 3, level);
        result->mana += Skills_GetValue(info, 3, level);
        break;
    case SKILL_BURST_OF_SPEED:
        result->walk_speed   += Skills_GetPart(info, 1, level);
        result->attack_speed += Skills_GetPart(info, 3, level);
        break;
    default:
        break;
    }
}

SkillBonuses Skills_GetEffect(const SkillInfo *info, int level) {
    SkillBonuses result = {0};
    Skills__AddBonuses(&result, info, level);
    return result;
}

int Skills_GetGuard(const SkillInfo *info, int level) {
    if (info->id == SKILL_CONCENTRATE) {
        return Skills_GetValue(info, 3, level);
    }
    return info->id == SKILL_BERSERK ? -100 : 0;
}

// How often a blow can build up, zero for all others
static int Skills__GetPowerLimit(const SkillInfo *info, int level) {
    switch (info->id) {
    case SKILL_FRENZY:
        return 1;
    case SKILL_FERAL_RAGE:
        return STORED_MAX + (level / 2);
    case SKILL_MAUL:
        return info->parameters[PARAMETER(2)] + (level / (info->parameters[PARAMETER(1)] + 1));
    default:
        return Skills_IsMartialArt(info->id) ? STORED_MAX : 0;
    }
}

// What a blow that builds up adds as long as it lasts
static void Skills__AddPower(SkillBonuses *result, const SkillInfo *info, int level, int power) {
    if (info->id == SKILL_FRENZY) {
        result->walk_speed   += Skills_GetPart(info, 3, level);
        result->attack_speed += Skills_GetPart(info, 5, level);
    } else if (info->id == SKILL_FERAL_RAGE) {
        result->walk_speed += Skills_GetPart(info, 3, level) * power / Skills__GetPowerLimit(info, level);
        result->life_steal += info->parameters[PARAMETER(2)] * power;
    } else if (info->id == SKILL_MAUL) {
        result->damage += info->parameters[PARAMETER(3)] * power;
    }
}

SkillBonuses Skills_GetBonuses(const Skills *skills, const ItemKind *weapon) {
    SkillBonuses    result = {0};
    const HeroShape shape  = Skills_GetShape(skills);
    for (int i = 0; i < Skills_GetTotal(skills); i++) {
        const SkillInfo *info  = &skills->infos[i];
        const int        level = Skills_GetLevel(skills, i);
        if (skills->levels[i] == 0 || (info->id == SKILL_LYCANTHROPY && shape == HERO_SHAPE_HUMAN)) {
            continue;
        }
        if (skills->powers[i] > 0) {
            Skills__AddPower(&result, info, level, skills->powers[i]);
        }
        if ((info->kind == SKILL_KIND_PASSIVE || Skills_IsActive(skills, i)) && Skills__IsMastered(info->id, weapon)) {
            Skills__AddBonuses(&result, info, level);
        }
    }
    return result;
}

static bool Skills__IsWorking(const Skills *skills, int id) {
    const int index = Skills_Find(skills, id);
    return index != NO_SKILL && skills->times[index] > 0;
}

HeroShape Skills_GetShape(const Skills *skills) {
    return Skills__IsWorking(skills, SKILL_WEREWOLF)   ? HERO_SHAPE_WOLF
           : Skills__IsWorking(skills, SKILL_WEREBEAR) ? HERO_SHAPE_BEAR
                                                       : HERO_SHAPE_HUMAN;
}

void Skills_EndShape(Skills *skills) {
    const int ids[] = {SKILL_WEREWOLF, SKILL_WEREBEAR};
    for (int i = 0; i < 2; i++) {
        const int index = Skills_Find(skills, ids[i]);
        if (index != NO_SKILL) {
            skills->times[index] = 0;
        }
    }
}

const char *Skills_GetShapeObstacle(const Skills *skills, int index) {
    const HeroShape shape = Skills_GetShape(skills);
    switch (skills->infos[index].id) {
    case SKILL_WEREWOLF:
    case SKILL_WEREBEAR:
        return NULL;
    case SKILL_FERAL_RAGE:
    case SKILL_RABIES:
    case SKILL_FURY:
        return shape == HERO_SHAPE_WOLF ? NULL : "Only a werewolf can do that";
    case SKILL_MAUL:
    case SKILL_SHOCK_WAVE:
        return shape == HERO_SHAPE_BEAR ? NULL : "Only a werebear can do that";
    case SKILL_FIRE_CLAWS:
    case SKILL_HUNGER:
        return shape != HERO_SHAPE_HUMAN ? NULL : "Only a werewolf or a werebear can do that";
    default:
        return shape == HERO_SHAPE_HUMAN ? NULL : "You cannot do that in this shape";
    }
}

bool Skills_IsMartialArt(int id) {
    return id == SKILL_TIGER_STRIKE || id == SKILL_COBRA_STRIKE || id == SKILL_FISTS_OF_FIRE ||
           id == SKILL_CLAWS_OF_THUNDER || id == SKILL_BLADES_OF_ICE || id == SKILL_PHOENIX_STRIKE;
}

void Skills_BuildUp(Skills *skills, int index) {
    const SkillInfo *info  = &skills->infos[index];
    const int        limit = Skills__GetPowerLimit(info, Skills_GetLevel(skills, index));
    if (limit == 0) {
        return;
    }
    skills->powers[index] += skills->powers[index] < limit ? 1 : 0;
    skills->times[index]   = info->id == SKILL_FERAL_RAGE ? info->parameters[PARAMETER(1)] * MILLISECONDS
                             : info->id == SKILL_MAUL     ? info->parameters[PARAMETER(4)] * MILLISECONDS
                             : info->id == SKILL_FRENZY   ? FRENZY_TIME
                                                          : STORED_TIME;
}

void Skills_AddStored(const Skills *skills, Hit *hit) {
    for (int i = 0; i < skills->count; i++) {
        const SkillInfo *info  = &skills->infos[i];
        const int        level = Skills_GetLevel(skills, i);
        if (skills->powers[i] > 0 && info->id == SKILL_TIGER_STRIKE) {
            const int percent       = 100 + (Skills_GetValue(info, 1, level) * skills->powers[i]);
            hit->fighter.min_damage = hit->fighter.min_damage * percent / 100;
            hit->fighter.max_damage = hit->fighter.max_damage * percent / 100;
        } else if (skills->powers[i] > 0 && info->id == SKILL_COBRA_STRIKE) {
            hit->life_steal += Skills_GetValue(info, 1, level) * skills->powers[i];
            hit->mana_steal += skills->powers[i] > 1 ? Skills_GetValue(info, 1, level) : 0;
        }
    }
}

void Skills_ClearStored(Skills *skills) {
    for (int i = 0; i < skills->count; i++) {
        if (Skills_IsMartialArt(skills->infos[i].id)) {
            skills->powers[i] = 0;
            skills->times[i]  = 0;
        }
    }
}

int Skills_GetTargetCount(const SkillInfo *info, int level) {
    if (info->id == SKILL_FEND) {
        return 1 + (info->parameters[PARAMETER(1)] * level);
    }
    if (info->id == SKILL_FURY) {
        const int count = info->parameters[PARAMETER(5)] + level - 1;
        return count > info->parameters[PARAMETER(6)] ? info->parameters[PARAMETER(6)] : count;
    }
    return 1;
}

SkillReach Skills_GetReach(const SkillInfo *info, int level) {
    SkillReach result = {.effect = "Effect"};
    switch (info->id) {
    case SKILL_BONE_ARMOR:
    case SKILL_CYCLONE_ARMOR:
        // TODO: Cyclone Armor should only take damage of the elements, once monsters do such damage
        result.absorb = Skills_GetValue(info, 1, level);
        break;
    case SKILL_BATTLE_ORDERS:
    case SKILL_ENCHANT:
    case SKILL_HOLY_SHIELD:
    case SKILL_BATTLE_COMMAND:
    case SKILL_VENOM:
    case SKILL_THUNDER_STORM:
    case SKILL_ENERGY_SHIELD:
    case SKILL_BLADE_SHIELD:
    case SKILL_HURRICANE:
    case SKILL_ARMAGEDDON:
        result.milliseconds = Skills_GetValue(info, 1, level) * MILLISECONDS;
        break;
    case SKILL_WEREWOLF:
    case SKILL_WEREBEAR:
        result.milliseconds = SHAPE_TIME;
        break;
    case SKILL_CARRION_VINE:
    case SKILL_SOLAR_CREEPER:
        result.radius       = VINE_RADIUS;
        result.milliseconds = VINE_TIME;
        result.effect       = info->id == SKILL_CARRION_VINE ? "Life from a corpse" : "Mana from a corpse";
        result.percent      = Skills_GetPart(info, 5, level);
        break;
    case SKILL_BLAZE:
        result.milliseconds = Skills_GetPart(info, 1, level) * MILLISECONDS;
        break;
    case SKILL_BURST_OF_SPEED:
    case SKILL_FADE:
        result.milliseconds = Skills_GetValue(info, 5, level) * MILLISECONDS;
        break;
    case SKILL_HOLY_FIRE:
    case SKILL_HOLY_SHOCK:
    case SKILL_SANCTUARY:
    case SKILL_REDEMPTION:
        result.radius = Skills_GetValue(info, 1, level);
        break;
    case SKILL_HOLY_FREEZE:
        result.radius  = Skills_GetValue(info, 1, level);
        result.effect  = "Slows down by";
        result.percent = Skills_GetPart(info, 3, level);
        break;
    case SKILL_CONVICTION:
        result.radius  = Skills_GetValue(info, 1, level);
        result.effect  = "Resistances";
        result.percent = -Skills_GetValue(info, 3, level);
        break;
    case SKILL_AMPLIFY_DAMAGE:
    case SKILL_WEAKEN:
    case SKILL_DIM_VISION:
    case SKILL_IRON_MAIDEN:
    case SKILL_TERROR:
    case SKILL_CONFUSE:
    case SKILL_LIFE_TAP:
    case SKILL_ATTRACT:
    case SKILL_DECREPIFY:
    case SKILL_LOWER_RESIST:
        result.radius       = Skills_GetValue(info, 1, level);
        result.milliseconds = Skills_GetValue(info, 3, level) * MILLISECONDS;
        if (info->id == SKILL_AMPLIFY_DAMAGE || info->id == SKILL_WEAKEN) {
            result.effect  = info->id == SKILL_WEAKEN ? "Damage of monsters" : "Damage taken";
            result.percent = info->parameters[PARAMETER(5)] * (info->id == SKILL_WEAKEN ? -1 : 1);
        } else if (info->id == SKILL_IRON_MAIDEN || info->id == SKILL_LIFE_TAP) {
            result.effect  = info->id == SKILL_LIFE_TAP ? "Damage healed" : "Damage returned";
            result.percent = Skills_GetValue(info, 5, level);
        } else if (info->id == SKILL_LOWER_RESIST) {
            result.effect  = "Resistances";
            result.percent = -Skills_GetPart(info, 5, level);
        }
        break;
    case SKILL_INNER_SIGHT:
        result.effect  = "Defense of monsters";
        result.percent = -Skills_GetPart(info, 1, level);
        // Falls through
    case SKILL_SLOW_MISSILES:
        result.radius       = info->parameters[PARAMETER(5)];
        result.milliseconds = Skills_GetValue(info, 3, level) * MILLISECONDS;
        break;
    case SKILL_BATTLE_CRY:
        result.effect       = "Damage of monsters";
        result.percent      = Skills_GetValue(info, 5, level);
        result.milliseconds = Skills_GetValue(info, 1, level) * MILLISECONDS;
        break;
    case SKILL_HOWL:
        result.milliseconds = Skills_GetValue(info, 5, level) * MILLISECONDS;
        break;
    default:
        if (info->kind == SKILL_KIND_BUFF) {
            result.milliseconds = Skills_GetValue(info, 3, level) * MILLISECONDS;
        }
        break;
    }
    return result;
}

void Skills_StartBuff(Skills *skills, int index) {
    const int        id    = skills->infos[index].id;
    const SkillReach reach = Skills_GetReach(&skills->infos[index], Skills_GetLevel(skills, index));
    if (id == SKILL_WEREWOLF || id == SKILL_WEREBEAR) { // Using it again turns the hero back
        const bool same  = skills->times[index] > 0;
        const int  row   = Skills_Find(skills, SKILL_LYCANTHROPY);
        const int  level = row == NO_SKILL ? 0 : Skills_GetLevel(skills, row);
        Skills_EndShape(skills);
        skills->times[index] = same        ? 0
                               : level > 0 ? Skills_GetValue(&skills->infos[row], 1, level) * MILLISECONDS
                                           : SHAPE_TIME;
        return;
    }
    skills->absorb[index] = reach.absorb;
    skills->times[index]  = reach.milliseconds;
}

void Skills_Update(Skills *skills, int milliseconds) {
    skills->delay = skills->delay > milliseconds ? skills->delay - milliseconds : 0;
    for (int i = 0; i < Skills_GetTotal(skills); i++) {
        skills->times[i]  = skills->times[i] > milliseconds ? skills->times[i] - milliseconds : 0;
        skills->powers[i] = skills->times[i] > 0 ? skills->powers[i] : 0;
    }
}

double Skills_Absorb(Skills *skills, double damage) {
    for (int i = 0; i < Skills_GetTotal(skills); i++) {
        const double taken  = damage < skills->absorb[i] ? damage : skills->absorb[i];
        skills->absorb[i]  -= taken;
        damage             -= taken;
    }
    return damage;
}

SkillPulse Skills_GetPulse(const Skills *skills, int index, const Fighter *fighter, const SkillBonuses *bonuses) {
    const SkillInfo *info   = &skills->infos[index];
    const int        level  = Skills_GetLevel(skills, index);
    SkillPulse       result = {.radius = 0, .pause = PULSE_PAUSE};
    if (!Skills_IsActive(skills, index)) {
        return result;
    }
    switch (info->id) {
    case SKILL_HOLY_FIRE:
    case SKILL_HOLY_SHOCK:
    case SKILL_SANCTUARY:
        result.radius          = Skills_GetValue(info, 1, level);
        result.hit             = Skills_GetHit(info, level, fighter, bonuses);
        result.hit.undead_only = info->id == SKILL_SANCTUARY;
        result.hit.push        = info->id == SKILL_SANCTUARY ? PUSH_DISTANCE : 0;
        break;
    case SKILL_REDEMPTION:
        result.life = result.mana = Skills_GetValue(info, 5, level);
        result.radius             = Skills_GetValue(info, 1, level);
        break;
    case SKILL_CARRION_VINE:
        result.life_part = Skills_GetPart(info, 5, level);
        result.radius    = VINE_RADIUS;
        break;
    case SKILL_SOLAR_CREEPER:
        result.mana_part = Skills_GetPart(info, 5, level);
        result.radius    = VINE_RADIUS;
        break;
    case SKILL_HOLY_FREEZE:
    case SKILL_CONVICTION:
        result.radius = Skills_GetValue(info, 1, level);
        break;
    case SKILL_BLAZE:
        result.radius = 1;
        result.pause  = 5 * MILLISECONDS;
        result.hit    = Skills_GetHit(info, level, fighter, bonuses);
        break;
    case SKILL_THUNDER_STORM:
        result.radius = STORM_RADIUS;
        result.single = true;
        result.pause  = (info->parameters[PARAMETER(3)] +
                        (info->parameters[PARAMETER(4)] * (100 - Skills_GetPart(info, 5, level)) / 100)) *
                       MILLISECONDS;
        result.hit = Skills_GetHit(info, level, fighter, bonuses);
        break;
    case SKILL_BLADE_SHIELD:
        result.radius = info->parameters[PARAMETER(4)];
        result.pause  = info->parameters[PARAMETER(3)] * MILLISECONDS;
        result.single = true;
        result.hit    = Skills_GetHit(info, level, fighter, bonuses);
        break;
    case SKILL_HURRICANE:
    case SKILL_ARMAGEDDON:
        result.radius = info->parameters[PARAMETER(3)];
        result.pause  = info->parameters[PARAMETER(4)] * MILLISECONDS;
        result.hit    = Skills_GetHit(info, level, fighter, bonuses);
        break;
    default:
        break;
    }
    result.pause = result.pause > 0 ? result.pause : PULSE_PAUSE;
    return result;
}
