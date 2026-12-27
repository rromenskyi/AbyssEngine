#ifndef ABYSS_SKILLS_H
#define ABYSS_SKILLS_H

#include "../types/DataTable.h"
#include "Combat.h"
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
    SKILL_MAGIC_ARROW       = 6,
    SKILL_FIRE_ARROW        = 7,
    SKILL_CRITICAL_STRIKE   = 9,
    SKILL_JAB               = 10,
    SKILL_COLD_ARROW        = 11,
    SKILL_MULTIPLE_SHOT     = 12,
    SKILL_POWER_STRIKE      = 14,
    SKILL_EXPLODING_ARROW   = 16,
    SKILL_ICE_ARROW         = 21,
    SKILL_PENETRATE         = 23,
    SKILL_FIRE_BOLT         = 36,
    SKILL_WARMTH            = 37,
    SKILL_CHARGED_BOLT      = 38,
    SKILL_ICE_BOLT          = 39,
    SKILL_FROZEN_ARMOR      = 40,
    SKILL_STATIC_FIELD      = 42,
    SKILL_FROST_NOVA        = 44,
    SKILL_ICE_BLAST         = 45,
    SKILL_FIRE_BALL         = 47,
    SKILL_NOVA              = 48,
    SKILL_GLACIAL_SPIKE     = 55,
    SKILL_FIRE_MASTERY      = 61,
    SKILL_LIGHTNING_MASTERY = 63,
    SKILL_AMPLIFY_DAMAGE    = 66,
    SKILL_TEETH             = 67,
    SKILL_BONE_ARMOR        = 68,
    SKILL_SKELETON_MASTERY  = 69,
    SKILL_RAISE_SKELETON    = 70,
    SKILL_WEAKEN            = 72,
    SKILL_CORPSE_EXPLOSION  = 74,
    SKILL_CLAY_GOLEM        = 75,
    SKILL_GOLEM_MASTERY     = 79,
    SKILL_BONE_SPEAR        = 84,
    SKILL_SACRIFICE         = 96,
    SKILL_MIGHT             = 98,
    SKILL_PRAYER            = 99,
    SKILL_HOLY_BOLT         = 101,
    SKILL_DEFIANCE          = 104,
    SKILL_ZEAL              = 106,
    SKILL_BLESSED_AIM       = 108,
    SKILL_CONCENTRATION     = 113,
    SKILL_BASH              = 126,
    SKILL_SWORD_MASTERY     = 127,
    SKILL_AXE_MASTERY       = 128,
    SKILL_MACE_MASTERY      = 129,
    SKILL_HOWL              = 130,
    SKILL_POLE_ARM_MASTERY  = 134,
    SKILL_SPEAR_MASTERY     = 136,
    SKILL_SHOUT             = 138,
    SKILL_STUN              = 139,
    SKILL_CONCENTRATE       = 144,
    SKILL_IRON_SKIN         = 145,
    SKILL_BATTLE_ORDERS     = 149,
    SKILL_BERSERK           = 152,
    SKILL_RAVEN             = 221,
    SKILL_FIRESTORM         = 225,
    SKILL_SPIRIT_WOLF       = 227,
    SKILL_MOLTEN_BOULDER    = 229,
    SKILL_ARCTIC_BLAST      = 230,
    SKILL_CYCLONE_ARMOR     = 235,
    SKILL_TWISTER           = 240,
    SKILL_TORNADO           = 245,
    SKILL_FIRE_BLAST        = 251,
    SKILL_CLAW_MASTERY      = 252,
    SKILL_PSYCHIC_HAMMER    = 253,
    SKILL_DRAGON_TALON      = 255,
    SKILL_BURST_OF_SPEED    = 258,
    SKILL_CLOAK_OF_SHADOWS  = 264
};

// The shared building blocks of the skills. To add a skill, give it a kind in the table in Skills.c.
typedef enum SkillKind {
    SKILL_KIND_MISSING, // Not implemented, cannot be learned
    SKILL_KIND_PASSIVE, // Always works
    SKILL_KIND_STRIKE,  // A blow with the weapon in the hand
    SKILL_KIND_SHOT,    // With a bow or a crossbow
    SKILL_KIND_MISSILE, // Flies without a weapon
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
    int       left;
    int       right;
    int       delay; // Milliseconds until skills with a delay can be used
    int       hotkeys[HERO_HOTKEY_COUNT];
} Skills;

SkillKind Skills_GetKind(int id); // SKILL_KIND_MISSING if it does not work yet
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

// Somebody who fights for the hero. Everything but the name is added to what the table of monsters says.
typedef struct Summon {
    int         skill;   // The id
    const char *monster; // Its class in the table of monsters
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
    int         blows; // It leaves after that many, or never if this is zero
} Summon;

Summon Skills_GetSummon(const Skills *skills, int index, int hero_level); // For skills of that kind

// Returns what the weapon in the hand lacks for the skill, or NULL
const char *Skills_GetWeaponObstacle(const SkillInfo *info, const ItemKind *weapon);

SkillBonuses Skills_GetEffect(const SkillInfo *info, int level); // What a passive skill, an aura or a buff adds
int          Skills_GetGuard(const SkillInfo *info, int level);  // Percent of defense gained during the attack
SkillBonuses Skills_GetBonuses(const Skills *skills, const ItemKind *weapon); // The weapon may be NULL
void         Skills_StartBuff(Skills *skills, int index);
void         Skills_Update(Skills *skills, int milliseconds);
double       Skills_Absorb(Skills *skills, double damage); // Returns what is left of it

#endif // ABYSS_SKILLS_H
