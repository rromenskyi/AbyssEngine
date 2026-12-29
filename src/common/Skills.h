#ifndef ABYSS_SKILLS_H
#define ABYSS_SKILLS_H

#include "../types/DataTable.h"
#include "Combat.h"
#include "HeroLook.h"
#include "Inventory.h"

#define NO_SKILL              (-1) // The normal attack
#define SKILL_PARAMETER_COUNT 6
#define SKILL_BORROWED_MAX    8
#define SKILL_SLOT_COUNT      (HERO_SKILL_COUNT + SKILL_BORROWED_MAX)
#define SKILL_REQUIRED_COUNT  3
#define SKILL_PAGES           3
#define SKILL_ROWS            6
#define SKILL_COLUMNS         3

// Those with an effect of their own
enum SkillId {
    SKILL_MAGIC_ARROW         = 6,
    SKILL_FIRE_ARROW          = 7,
    SKILL_INNER_SIGHT         = 8,
    SKILL_CRITICAL_STRIKE     = 9,
    SKILL_JAB                 = 10,
    SKILL_COLD_ARROW          = 11,
    SKILL_MULTIPLE_SHOT       = 12,
    SKILL_DODGE               = 13,
    SKILL_POWER_STRIKE        = 14,
    SKILL_POISON_JAVELIN      = 15,
    SKILL_EXPLODING_ARROW     = 16,
    SKILL_SLOW_MISSILES       = 17,
    SKILL_AVOID               = 18,
    SKILL_IMPALE              = 19,
    SKILL_LIGHTNING_BOLT      = 20,
    SKILL_ICE_ARROW           = 21,
    SKILL_GUIDED_ARROW        = 22,
    SKILL_PENETRATE           = 23,
    SKILL_CHARGED_STRIKE      = 24,
    SKILL_PLAGUE_JAVELIN      = 25,
    SKILL_STRAFE              = 26,
    SKILL_IMMOLATION_ARROW    = 27,
    SKILL_DECOY               = 28,
    SKILL_EVADE               = 29,
    SKILL_FEND                = 30,
    SKILL_FREEZING_ARROW      = 31,
    SKILL_VALKYRIE            = 32,
    SKILL_PIERCE              = 33,
    SKILL_LIGHTNING_STRIKE    = 34,
    SKILL_LIGHTNING_FURY      = 35,
    SKILL_FIRE_BOLT           = 36,
    SKILL_WARMTH              = 37,
    SKILL_CHARGED_BOLT        = 38,
    SKILL_ICE_BOLT            = 39,
    SKILL_FROZEN_ARMOR        = 40,
    SKILL_INFERNO             = 41,
    SKILL_STATIC_FIELD        = 42,
    SKILL_TELEKINESIS         = 43,
    SKILL_FROST_NOVA          = 44,
    SKILL_ICE_BLAST           = 45,
    SKILL_BLAZE               = 46,
    SKILL_FIRE_BALL           = 47,
    SKILL_NOVA                = 48,
    SKILL_LIGHTNING           = 49,
    SKILL_SHIVER_ARMOR        = 50,
    SKILL_FIRE_WALL           = 51,
    SKILL_ENCHANT             = 52,
    SKILL_CHAIN_LIGHTNING     = 53,
    SKILL_TELEPORT            = 54,
    SKILL_GLACIAL_SPIKE       = 55,
    SKILL_METEOR              = 56,
    SKILL_THUNDER_STORM       = 57,
    SKILL_ENERGY_SHIELD       = 58,
    SKILL_BLIZZARD            = 59,
    SKILL_CHILLING_ARMOR      = 60,
    SKILL_FIRE_MASTERY        = 61,
    SKILL_HYDRA               = 62,
    SKILL_LIGHTNING_MASTERY   = 63,
    SKILL_FROZEN_ORB          = 64,
    SKILL_COLD_MASTERY        = 65,
    SKILL_AMPLIFY_DAMAGE      = 66,
    SKILL_TEETH               = 67,
    SKILL_BONE_ARMOR          = 68,
    SKILL_SKELETON_MASTERY    = 69,
    SKILL_RAISE_SKELETON      = 70,
    SKILL_DIM_VISION          = 71,
    SKILL_WEAKEN              = 72,
    SKILL_POISON_DAGGER       = 73,
    SKILL_CORPSE_EXPLOSION    = 74,
    SKILL_CLAY_GOLEM          = 75,
    SKILL_IRON_MAIDEN         = 76,
    SKILL_TERROR              = 77,
    SKILL_BONE_WALL           = 78,
    SKILL_GOLEM_MASTERY       = 79,
    SKILL_SKELETAL_MAGE       = 80,
    SKILL_CONFUSE             = 81,
    SKILL_LIFE_TAP            = 82,
    SKILL_POISON_EXPLOSION    = 83,
    SKILL_BONE_SPEAR          = 84,
    SKILL_BLOOD_GOLEM         = 85,
    SKILL_ATTRACT             = 86,
    SKILL_DECREPIFY           = 87,
    SKILL_BONE_PRISON         = 88,
    SKILL_SUMMON_RESIST       = 89,
    SKILL_IRON_GOLEM          = 90,
    SKILL_LOWER_RESIST        = 91,
    SKILL_POISON_NOVA         = 92,
    SKILL_BONE_SPIRIT         = 93,
    SKILL_FIRE_GOLEM          = 94,
    SKILL_REVIVE              = 95,
    SKILL_SACRIFICE           = 96,
    SKILL_SMITE               = 97,
    SKILL_MIGHT               = 98,
    SKILL_PRAYER              = 99,
    SKILL_RESIST_FIRE         = 100,
    SKILL_HOLY_BOLT           = 101,
    SKILL_HOLY_FIRE           = 102,
    SKILL_THORNS              = 103,
    SKILL_DEFIANCE            = 104,
    SKILL_RESIST_COLD         = 105,
    SKILL_ZEAL                = 106,
    SKILL_CHARGE              = 107,
    SKILL_BLESSED_AIM         = 108,
    SKILL_CLEANSING           = 109,
    SKILL_RESIST_LIGHTNING    = 110,
    SKILL_VENGEANCE           = 111,
    SKILL_BLESSED_HAMMER      = 112,
    SKILL_CONCENTRATION       = 113,
    SKILL_HOLY_FREEZE         = 114,
    SKILL_VIGOR               = 115,
    SKILL_CONVERSION          = 116,
    SKILL_HOLY_SHIELD         = 117,
    SKILL_HOLY_SHOCK          = 118,
    SKILL_SANCTUARY           = 119,
    SKILL_MEDITATION          = 120,
    SKILL_FIST_OF_THE_HEAVENS = 121,
    SKILL_FANATICISM          = 122,
    SKILL_CONVICTION          = 123,
    SKILL_REDEMPTION          = 124,
    SKILL_SALVATION           = 125,
    SKILL_BASH                = 126,
    SKILL_SWORD_MASTERY       = 127,
    SKILL_AXE_MASTERY         = 128,
    SKILL_MACE_MASTERY        = 129,
    SKILL_HOWL                = 130,
    SKILL_FIND_POTION         = 131,
    SKILL_LEAP                = 132,
    SKILL_DOUBLE_SWING        = 133,
    SKILL_POLE_ARM_MASTERY    = 134,
    SKILL_THROWING_MASTERY    = 135,
    SKILL_SPEAR_MASTERY       = 136,
    SKILL_TAUNT               = 137,
    SKILL_SHOUT               = 138,
    SKILL_STUN                = 139,
    SKILL_DOUBLE_THROW        = 140,
    SKILL_INCREASED_STAMINA   = 141,
    SKILL_FIND_ITEM           = 142,
    SKILL_LEAP_ATTACK         = 143,
    SKILL_CONCENTRATE         = 144,
    SKILL_IRON_SKIN           = 145,
    SKILL_BATTLE_CRY          = 146,
    SKILL_FRENZY              = 147,
    SKILL_INCREASED_SPEED     = 148,
    SKILL_BATTLE_ORDERS       = 149,
    SKILL_GRIM_WARD           = 150,
    SKILL_WHIRLWIND           = 151,
    SKILL_BERSERK             = 152,
    SKILL_NATURAL_RESISTANCE  = 153,
    SKILL_WAR_CRY             = 154,
    SKILL_BATTLE_COMMAND      = 155,
    SKILL_RAVEN               = 221,
    SKILL_POISON_CREEPER      = 222,
    SKILL_WEREWOLF            = 223,
    SKILL_LYCANTHROPY         = 224,
    SKILL_FIRESTORM           = 225,
    SKILL_OAK_SAGE            = 226,
    SKILL_SPIRIT_WOLF         = 227,
    SKILL_WEREBEAR            = 228,
    SKILL_MOLTEN_BOULDER      = 229,
    SKILL_ARCTIC_BLAST        = 230,
    SKILL_CARRION_VINE        = 231,
    SKILL_FERAL_RAGE          = 232,
    SKILL_MAUL                = 233,
    SKILL_FISSURE             = 234,
    SKILL_CYCLONE_ARMOR       = 235,
    SKILL_HEART_OF_WOLVERINE  = 236,
    SKILL_DIRE_WOLF           = 237,
    SKILL_RABIES              = 238,
    SKILL_FIRE_CLAWS          = 239,
    SKILL_TWISTER             = 240,
    SKILL_SOLAR_CREEPER       = 241,
    SKILL_HUNGER              = 242,
    SKILL_SHOCK_WAVE          = 243,
    SKILL_VOLCANO             = 244,
    SKILL_TORNADO             = 245,
    SKILL_SPIRIT_OF_BARBS     = 246,
    SKILL_GRIZZLY             = 247,
    SKILL_FURY                = 248,
    SKILL_ARMAGEDDON          = 249,
    SKILL_HURRICANE           = 250,
    SKILL_FIRE_BLAST          = 251,
    SKILL_CLAW_MASTERY        = 252,
    SKILL_PSYCHIC_HAMMER      = 253,
    SKILL_TIGER_STRIKE        = 254,
    SKILL_DRAGON_TALON        = 255,
    SKILL_SHOCK_WEB           = 256,
    SKILL_BLADE_SENTINEL      = 257,
    SKILL_BURST_OF_SPEED      = 258,
    SKILL_FISTS_OF_FIRE       = 259,
    SKILL_DRAGON_CLAW         = 260,
    SKILL_CHARGED_BOLT_SENTRY = 261,
    SKILL_WAKE_OF_FIRE        = 262,
    SKILL_WEAPON_BLOCK        = 263,
    SKILL_CLOAK_OF_SHADOWS    = 264,
    SKILL_COBRA_STRIKE        = 265,
    SKILL_BLADE_FURY          = 266,
    SKILL_FADE                = 267,
    SKILL_SHADOW_WARRIOR      = 268,
    SKILL_CLAWS_OF_THUNDER    = 269,
    SKILL_DRAGON_TAIL         = 270,
    SKILL_LIGHTNING_SENTRY    = 271,
    SKILL_INFERNO_SENTRY      = 272,
    SKILL_MIND_BLAST          = 273,
    SKILL_BLADES_OF_ICE       = 274,
    SKILL_DRAGON_FLIGHT       = 275,
    SKILL_DEATH_SENTRY        = 276,
    SKILL_BLADE_SHIELD        = 277,
    SKILL_VENOM               = 278,
    SKILL_SHADOW_MASTER       = 279,
    SKILL_PHOENIX_STRIKE      = 280,
};

// The shared building blocks of the skills. To add a skill, give it a kind in the table in Skills.c.
typedef enum SkillKind {
    SKILL_KIND_MISSING, // Not implemented, cannot be learned
    SKILL_KIND_PASSIVE, // Always works
    SKILL_KIND_STRIKE,  // A blow with the weapon in the hand
    SKILL_KIND_SHOT,    // With a bow or a crossbow
    SKILL_KIND_THROW,   // With a weapon that can be thrown
    SKILL_KIND_MISSILE, // Flies without a weapon
    SKILL_KIND_MOVE,    // Brings the hero to another place
    SKILL_KIND_PLACE,   // Happens at a place for some time
    SKILL_KIND_AREA,    // Works around the hero
    SKILL_KIND_CURSE,   // Works on the monsters around a place
    SKILL_KIND_CORPSE,  // Needs a dead monster
    SKILL_KIND_SUMMON,  // Calls somebody who fights for the hero
    SKILL_KIND_AURA,    // Works as long as it is selected
    SKILL_KIND_BUFF     // Works on the hero for some time
} SkillKind;

// A skill as the table of the game describes it. Amounts at level one come with the gain for each further level.
typedef struct SkillInfo {
    int       id;
    int       hero_class; // That can learn it, or HERO_CLASS_COUNT
    char      name[32];   // In the table, the player sees the one from the texts
    SkillKind kind;
    int       page; // Starts at zero
    int       row;
    int       column;
    int       icon;
    int       required_level;
    int       required[SKILL_REQUIRED_COUNT]; // Indices of other skills or NO_SKILL
    bool      right_only;
    bool      in_town;
    int       mana; // In parts of 256
    int       mana_gain;
    int       weapon_part; // Of the damage of the weapon, in eighths
    int       attack;      // Percent added to the attack rating
    int       attack_gain;
    int       damage_shift;
    int       min_damage;
    int       max_damage;
    int       damage_gains[3]; // Up to level 8, up to level 16 and above
    Element   element;
    int       min_element;
    int       max_element;
    int       element_gains[3];
    int       element_time; // In ticks
    int       element_time_gain;
    int       parameters[SKILL_PARAMETER_COUNT];
    int       delay; // Milliseconds until such a skill can be used again
    int       ticks; // Skills that work without a pause in the game do so once for this many ticks here
} SkillInfo;

// Everything passive skills, auras and buffs change
typedef struct SkillBonuses {
    int    damage; // All in percent, unless noted
    int    attack;
    int    defense;
    int    critical;
    int    life;
    int    mana;
    int    mana_recovery;
    int    cast_speed;
    int    hit_recovery;
    int    walk_speed;
    int    attack_speed;
    int    elements[ELEMENT_COUNT];
    double life_recovery; // Points per second
    int    dodge;         // Chance to avoid a blow
    int    avoid;         // The same for missiles
    int    pierce;        // Chance that a missile goes on after a hit
    int    block;
    int    stamina;
    int    life_steal;
    int    mana_steal;
    int    thorns;      // Of the damage of a blow, costs the attacker
    int    retaliation; // The same in points
    int    mana_shield; // Of the damage, taken from the mana
    int    mana_price;  // How much mana a point of damage costs then
    int    resistances[ELEMENT_COUNT];
    int    min_extra[ELEMENT_COUNT]; // Added to blows and shots, in points
    int    max_extra[ELEMENT_COUNT];
} SkillBonuses;

// The skills of a hero. They are referred to by index, or by NO_SKILL.
typedef struct Skills {
    SkillInfo infos[SKILL_SLOT_COUNT]; // After those of the class come those of items with charges
    int       count;
    int       borrowed;                 // Number of the skills with charges
    int       levels[SKILL_SLOT_COUNT]; // That were learned
    int       bonus[SKILL_SLOT_COUNT];  // Levels from items
    int       charges[SKILL_SLOT_COUNT];
    int       times[SKILL_SLOT_COUNT];  // Milliseconds that buffs still last
    double    absorb[SKILL_SLOT_COUNT]; // Damage that buffs still take
    int       powers[SKILL_SLOT_COUNT]; // How often a blow that builds up was repeated
    int       left;
    int       right;
    int       allies[SKILL_SLOT_COUNT]; // Who fights for the hero, by the skill that called them
    int       delay;                    // Milliseconds until skills with a delay can be used
    int       hotkeys[HERO_HOTKEY_COUNT];
} Skills;

SkillKind Skills_GetKind(int id);
bool      Skills_FindInfo(const DataTable *table, int id,
                          SkillInfo *info); // For a skill of anybody // SKILL_KIND_MISSING if it does not work yet
void      Skills_Load(Skills *skills, const DataTable *table, const HeroSave *hero);
void      Skills_Store(const Skills *skills, HeroSave *hero);
int       Skills_Find(const Skills *skills, int id);

// A skill that an item can be used for
typedef struct SkillCharges {
    int id;
    int level;
    int charges;
} SkillCharges;

int  Skills_GetLevel(const Skills *skills, int index); // With everything that items add
int  Skills_GetTotal(const Skills *skills);            // The number of skills, with those of items
bool Skills_IsBorrowed(const Skills *skills, int index);
void Skills_SetBorrowed(Skills *skills, const DataTable *table, const SkillCharges *items, int count);

// Returns why a point cannot be spent on a skill, or NULL if it can
const char *Skills_GetObstacle(const Skills *skills, int index, int hero_level, int points);

// Spends one point on the skill. Returns true if the point was spent.
bool Skills_Learn(Skills *skills, int index, int hero_level, int *points);
bool Skills_CanSelect(const Skills *skills, int index, bool right);
bool Skills_IsActive(const Skills *skills, int index); // The aura or the buff is working

int    Skills_GetValue(const SkillInfo *info, int first, int level); // A parameter and the gain in the next one
int    Skills_GetPart(const SkillInfo *info, int first, int level); // Between a parameter and the limit in the next one
double Skills_GetMana(const SkillInfo *info, int level);
int    Skills_GetStrikeCount(const SkillInfo *info, int level);
int    Skills_GetMissileCount(const SkillInfo *info, int level);

// What the skill does when it hits. The fighter is the hero with everything but the skill itself.
Hit Skills_GetHit(const SkillInfo *info, int level, const Fighter *fighter, const SkillBonuses *bonuses);

// What those who fight for the hero shoot with
typedef enum SummonShot {
    SUMMON_SHOT_NONE,
    SUMMON_SHOT_FIRE,
    SUMMON_SHOT_COLD,
    SUMMON_SHOT_LIGHTNING,
    SUMMON_SHOT_POISON,
    SUMMON_SHOT_MAGE, // One of those before, each mage has its own
    SUMMON_SHOT_BOLTS,
    SUMMON_SHOT_BEAM,
    SUMMON_SHOT_FLAME,
    SUMMON_SHOT_FIREBALL,
    SUMMON_SHOT_EXPLOSION, // Of a corpse
    SUMMON_SHOT_ARROW,
    SUMMON_SHOT_FIRE_ARROW,
    SUMMON_SHOT_COLD_ARROW
} SummonShot;

// Somebody who fights for the hero. Everything but the name is added to what the table of monsters says.
typedef struct Summon {
    int         skill;   // The id
    const char *monster; // Its class in the table of monsters, NULL if it is what the corpse was
    const char *name;    // The key of its name in the table, used instead of the class
    const char *code;    // Of the images, if the class has no name of its own
    const char *sound;   // It makes when it appears
    bool        needs_corpse;
    int         limit; // How many there can be at the same time
    int         level; // Of the hero
    int         life;  // In points
    int         life_percent;
    int         min_damage;
    int         max_damage;
    int         damage_percent;
    int         attack;
    int         defense;
    int         resistance; // Against missiles, in percent
    int         blows;      // It leaves after that many, or never if this is zero
    int         group;      // The limit is for all that have the same number here
    int         pack;       // How many come at once
    bool        ring;       // They stand around the place instead of side by side
    bool        rooted;
    bool        idle;    // Does not fight
    bool        ignored; // Monsters do not attack it
    bool        shadow;  // Looks like the hero
    bool        explodes_corpses;
    bool        scares;
    int         milliseconds; // Until it leaves, or zero
    SummonShot  shot;
    int         shot_count;
    int         pause;     // Milliseconds between two shots
    Hit         hit;       // Of the shots and of the aura
    double      aura;      // Radius, or zero
    int         life_part; // Of its damage that heals it and the hero, in percent
    int         thorns;
    int         thorns_points;  // Damage to those who hit it
    bool        archer;         // Comes no closer than necessary
    SummonShot  special;        // Another shot from time to time
    int         special_chance; // In percent
    Hit         special_hit;
    double      regeneration; // Of its life, in points per second
    bool        dressed;      // Wears what the look says instead of anything
    HeroLook    look;
} Summon;

Summon Skills_GetSummon(const Skills *skills, int index, int hero_level); // For skills of that kind

// How far and how long curses, auras and buffs work
typedef struct SkillReach {
    int         radius;
    int         milliseconds;
    int         absorb; // Damage a buff takes
    const char *effect; // Names the percentage
    int         percent;
} SkillReach;

typedef enum HeroShape { HERO_SHAPE_HUMAN, HERO_SHAPE_WOLF, HERO_SHAPE_BEAR } HeroShape;

HeroShape   Skills_GetShape(const Skills *skills);
void        Skills_EndShape(Skills *skills);
const char *Skills_GetShapeObstacle(const Skills *skills, int index); // Why it does not work in this shape, or NULL

// Some blows make the hero stronger for a while, others store something for the next blow of another kind
bool Skills_IsMartialArt(int id);
void Skills_BuildUp(Skills *skills, int index); // After a hit
void Skills_AddStored(const Skills *skills, Hit *hit);
void Skills_ClearStored(Skills *skills);
int  Skills_GetTargetCount(const SkillInfo *info, int level); // Of one blow

SkillReach Skills_GetReach(const SkillInfo *info, int level);

// Returns what the weapon in the hand lacks for the skill, or NULL
const char *Skills_GetWeaponObstacle(const SkillInfo *info, const ItemKind *weapon);

SkillBonuses Skills_GetEffect(const SkillInfo *info, int level); // What a passive skill, an aura or a buff adds

// What an aura or a buff does to others around the hero from time to time
typedef struct SkillPulse {
    double radius; // In subtiles, zero if it does nothing
    int    pause;  // Milliseconds until the next time
    bool   single; // Only the closest monster
    int    life;   // For each corpse that is used up, in points
    int    mana;
    int    life_part; // The same in percent of all
    int    mana_part;
    Hit    hit;
} SkillPulse;

SkillPulse   Skills_GetPulse(const Skills *skills, int index, const Fighter *fighter, const SkillBonuses *bonuses);
int          Skills_GetGuard(const SkillInfo *info, int level); // Percent of defense gained during the attack
SkillBonuses Skills_GetBonuses(const Skills *skills, const ItemKind *weapon); // The weapon may be NULL
void         Skills_StartBuff(Skills *skills, int index);
void         Skills_Update(Skills *skills, int milliseconds);
double       Skills_Absorb(Skills *skills, double damage); // Returns what is left of it

#endif // ABYSS_SKILLS_H
