#ifndef ABYSS_HERO_SAVE_H
#define ABYSS_HERO_SAVE_H

#include "ItemProperties.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HERO_NAME_MIN_LENGTH  2
#define HERO_NAME_MAX_LENGTH  15
#define HERO_LEVEL_MAX        99
#define HERO_ITEMS_MAX        128
#define ITEM_TITLE_MAX_LENGTH 79
#define ITEM_SOCKETS_MAX      6
#define ITEM_PROPERTIES_MAX   32
#define ITEM_VALUE_MAX        10000 // Of a property
#define HERO_SKILL_POINT_MAX  255
#define HERO_ATTRIBUTE_MAX    1000
#define HERO_LEVEL_POINTS     5  // For the attributes
#define HERO_SKILL_COUNT      30 // Of each class
#define HERO_SKILL_LEVEL_MAX  20
#define ITEM_CHARGE_LEVEL_MAX (HERO_SKILL_LEVEL_MAX * 2)
#define HERO_HOTKEY_COUNT     8
#define HERO_GOLD_PER_LEVEL   10000 // What a hero can carry
#define HERO_STASH_GOLD       50000 // What the stash holds, and more with each level
#define HERO_STASH_GOLD_GAIN  25000

#define HERO_ITEM_CODE_MAX_LENGTH 4

typedef enum HeroClass {
    HERO_CLASS_AMAZON,
    HERO_CLASS_ASSASSIN,
    HERO_CLASS_NECROMANCER,
    HERO_CLASS_BARBARIAN,
    HERO_CLASS_PALADIN,
    HERO_CLASS_SORCERESS,
    HERO_CLASS_DRUID,
    HERO_CLASS_COUNT
} HeroClass;

typedef enum ItemPlace {
    ITEM_PLACE_HAND,
    ITEM_PLACE_BACKPACK,
    ITEM_PLACE_STASH,
    ITEM_PLACE_BELT,
    ITEM_PLACE_EQUIPMENT,
    ITEM_PLACE_SECOND_SET, // The other weapon and shield, in the slots of the arms
    ITEM_PLACE_HIRELING,   // Worn by the one who follows the hero, in the same slots
    ITEM_PLACE_COUNT
} ItemPlace;

typedef enum ItemQuality {
    ITEM_QUALITY_NORMAL,
    ITEM_QUALITY_MAGIC,
    ITEM_QUALITY_RARE,
    ITEM_QUALITY_SET,
    ITEM_QUALITY_UNIQUE,
    ITEM_QUALITY_COUNT
} ItemQuality;

// How well plain items are made. There are several words for bad ones.
typedef enum ItemGrade {
    ITEM_GRADE_NORMAL,
    ITEM_GRADE_SUPERIOR,
    ITEM_GRADE_LOW, // And the following ones
    ITEM_GRADE_COUNT = ITEM_GRADE_LOW + 4
} ItemGrade;

typedef struct HeroItem {
    char         code[HERO_ITEM_CODE_MAX_LENGTH + 1]; // Its name in the item tables of the game
    ItemPlace    place;
    int          x;
    int          y;
    int          quantity;
    ItemQuality  quality;
    ItemGrade    grade;
    bool         ethereal;                         // Better than others, but cannot be repaired
    char         maker[HERO_NAME_MAX_LENGTH + 1];  // The hero whose name is on it, or empty
    bool         unidentified;                     // Its properties do not work yet
    char         title[ITEM_TITLE_MAX_LENGTH + 1]; // Only magic items have one
    int          origin;         // Row in the table of unique items, or of sets times ten plus the number of the part
    int          required_level; // Because of its magic
    int          wear;           // Durability that is gone
    int          socket_count;
    int          gem_count;
    char         gems[ITEM_SOCKETS_MAX][HERO_ITEM_CODE_MAX_LENGTH + 1]; // What is in the sockets
    int          charge_skill; // Id of a skill that can be used without mana, or zero
    int          charge_level;
    int          charges;
    int          max_charges;
    int          property_count;
    ItemProperty properties[ITEM_PROPERTIES_MAX];
} HeroItem;

typedef enum HeroAttribute {
    HERO_ATTRIBUTE_STRENGTH,
    HERO_ATTRIBUTE_DEXTERITY,
    HERO_ATTRIBUTE_VITALITY,
    HERO_ATTRIBUTE_ENERGY,
    HERO_ATTRIBUTE_COUNT
} HeroAttribute;

// The order is that of the messages, new ones belong to the end
typedef enum QuestId {
    QUEST_DEN,
    QUEST_RAVEN,
    QUEST_CAIN, // Has its own stages, see CainQuest
    QUEST_TOWER,
    QUEST_TOOLS,
    QUEST_ANDARIEL,
    QUEST_COUNT
} QuestId;

// How far a hero got. All quests but the search for Cain go this way.
typedef enum QuestStage {
    QUEST_STAGE_UNKNOWN,
    QUEST_STAGE_GIVEN,
    QUEST_STAGE_ENTERED, // Was at the right place after that
    QUEST_STAGE_DONE,
    QUEST_STAGE_REWARDED,
    QUEST_STAGE_COUNT
} QuestStage;

// The search for Cain
typedef enum CainQuest {
    CAIN_QUEST_UNKNOWN,
    CAIN_QUEST_GIVEN,
    CAIN_QUEST_SCROLL, // Was found at the tree of Inifuss
    CAIN_QUEST_KEY,    // Akara could read it
    CAIN_QUEST_OPENED, // The portal to Tristram
    CAIN_QUEST_RESCUED,
    CAIN_QUEST_REWARDED,
    CAIN_QUEST_COUNT
} CainQuest;

typedef enum HirelingKind {
    HIRELING_KIND_FIRE, // Rogues of the first act
    HIRELING_KIND_COLD,
    HIRELING_KIND_PRAYER, // Guards of the second act with their auras
    HIRELING_KIND_DEFIANCE,
    HIRELING_KIND_AIM,
    HIRELING_KIND_WOLF_FIRE, // Iron Wolves of the third act
    HIRELING_KIND_WOLF_COLD,
    HIRELING_KIND_WOLF_LIGHTNING,
    HIRELING_KIND_BARBARIAN, // Of the fifth act
    HIRELING_KIND_COUNT
} HirelingKind;

#define HIRELING_NAME_COUNT 67 // Most kinds have less
#define HIRELING_MAX_LEVEL  99

// Somebody who follows the hero for gold
typedef struct HeroHireling {
    int          name; // Number of the name in the texts of the game, zero if there is nobody
    HirelingKind kind;
    int          level;
    int64_t      experience;
    bool         dead; // Can come back for gold
} HeroHireling;

typedef struct HeroSkill {
    int id; // In the skill table of the game
    int level;
} HeroSkill;

typedef struct HeroSave {
    char         name[HERO_NAME_MAX_LENGTH + 1];
    HeroClass    hero_class;
    int          level;
    int64_t      experience;
    int          gold;
    int          stash_gold;
    int          quests[QUEST_COUNT]; // Stages
    HeroHireling hireling;
    unsigned     waypoints; // One bit for each that was found, by their numbers in the table of levels
    int          attributes[HERO_ATTRIBUTE_COUNT]; // Points that were added to those of the class
    int          attribute_points;                 // Not spent yet
    bool         second_set;                       // The hero uses the second weapon and shield now
    int          skill_points;                     // Not spent yet
    int          skill_count;
    HeroSkill    skills[HERO_SKILL_COUNT]; // Those that were learned
    int          left_skill;               // Ids of the skills on the mouse buttons, zero is the normal attack
    int          right_skill;
    int          hotkeys[HERO_HOTKEY_COUNT]; // The same for the function keys
    int64_t      modified;                   // Time of the last save, filled in by HeroSave_List
    bool         has_items;                  // False until the hero got the first equipment
    int          item_count;
    HeroItem     items[HERO_ITEMS_MAX];
} HeroSave;

typedef enum HeroSaveResult { HERO_SAVE_OK, HERO_SAVE_INVALID, HERO_SAVE_EXISTS, HERO_SAVE_IO_ERROR } HeroSaveResult;

const char *HeroClass_GetName(HeroClass hero_class);

// Sets the directory the heroes are stored in; it is created along with the first hero.
void HeroSave_SetDirectory(const char *directory);

// Names consist of latin letters and may contain a single dash or underscore, but not at either end.
bool HeroSave_IsNameCharAllowed(const char *text, char ch); // Whether ch may be appended to text
bool HeroSave_IsNameValid(const char *name);

// Stores a new hero. Never overwrites an existing one; names are compared case insensitively.
HeroSaveResult HeroSave_Create(const char *name, HeroClass hero_class);
HeroSaveResult HeroSave_Save(const HeroSave *hero); // Overwrites the stored hero
HeroSaveResult HeroSave_Delete(const char *name);

// Returns the stored heroes, most recently saved first. Unreadable files are skipped. Free the result with free().
HeroSave *HeroSave_List(size_t *count);

#endif // ABYSS_HERO_SAVE_H
