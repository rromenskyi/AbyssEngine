#ifndef ABYSS_HERO_SAVE_H
#define ABYSS_HERO_SAVE_H

#include "HeroStamp.h"
#include "ItemProperties.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Has to change when heroes get something that older versions would lose, like another quest. Devices with different
// formats do not exchange heroes, and newer files are not touched.
#define HERO_SAVE_FORMAT 4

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
    ITEM_PLACE_CUBE,       // In the Horadric Cube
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
    QUEST_RADAMENT,
    QUEST_STAFF, // Has its own stages as well, see StaffQuest
    QUEST_SUN,
    QUEST_ARCANE,
    QUEST_SUMMONER,
    QUEST_TOMBS,
    QUEST_TOME,
    QUEST_KHALIM, // The stages are sums of KhalimQuest
    QUEST_GIDBINN,
    QUEST_BIRD, // Has its own stages, see BirdQuest
    QUEST_COUNCIL,
    QUEST_GUARDIAN,
    QUEST_IZUAL,
    QUEST_DIABLO,
    QUEST_FORGE,
    QUEST_SIEGE,
    QUEST_RESCUE,
    QUEST_ICE,
    QUEST_BETRAYAL,
    QUEST_ANCIENTS,
    QUEST_BAAL,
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

// The Horadric Staff. Its parts can be found in any order, so the stage is the sum of these.
typedef enum StaffQuest {
    STAFF_QUEST_SCROLL = 1,
    STAFF_QUEST_CUBE   = 2,
    STAFF_QUEST_SHAFT  = 4,
    STAFF_QUEST_AMULET = 8,
    STAFF_QUEST_READ   = 16, // Cain knows the scroll
    STAFF_QUEST_PLACED = 32, // In the tomb of Tal Rasha
    STAFF_QUEST_COUNT  = 64
} StaffQuest;

#define STAFF_QUEST_WHOLE (STAFF_QUEST_CUBE | STAFF_QUEST_SHAFT | STAFF_QUEST_AMULET)

// What is left of Khalim. It can be found in any order, like the parts of the staff.
typedef enum KhalimQuest {
    KHALIM_QUEST_EYE     = 1,
    KHALIM_QUEST_HEART   = 2,
    KHALIM_QUEST_BRAIN   = 4,
    KHALIM_QUEST_FLAIL   = 8,
    KHALIM_QUEST_TOLD    = 16, // Cain has explained it
    KHALIM_QUEST_SMASHED = 32, // The orb that closed the way
    KHALIM_QUEST_COUNT   = 64
} KhalimQuest;

#define KHALIM_QUEST_WHOLE (KHALIM_QUEST_EYE | KHALIM_QUEST_HEART | KHALIM_QUEST_BRAIN | KHALIM_QUEST_FLAIL)

// The Golden Bird goes from hand to hand
typedef enum BirdQuest {
    BIRD_QUEST_UNKNOWN,
    BIRD_QUEST_FIGURINE,  // Was found
    BIRD_QUEST_SHOWN,     // Cain knows who wants it
    BIRD_QUEST_BIRD,      // Meshif gave it in exchange
    BIRD_QUEST_EXPLAINED, // Cain knows what is in it
    BIRD_QUEST_GIVEN,     // To Alkor
    BIRD_QUEST_REWARDED,
    BIRD_QUEST_COUNT
} BirdQuest;

// The search for Anya, who is frozen below the mountain
typedef enum IceQuest {
    ICE_QUEST_UNKNOWN,
    ICE_QUEST_GIVEN,
    ICE_QUEST_FOUND,
    ICE_QUEST_POTION, // Malah gave something against the ice
    ICE_QUEST_FREE,
    ICE_QUEST_THANKED,  // By Malah
    ICE_QUEST_REWARDED, // By Anya
    ICE_QUEST_COUNT
} IceQuest;

#define ICE_QUEST_RESISTANCE 10 // That the scroll of Malah adds for ever, in percent

#define BIRD_QUEST_LIFE 20 // That his potion adds for ever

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

// Each one has its own quests and waypoints, and opens after Baal died in the one before
typedef enum Difficulty { DIFFICULTY_NORMAL, DIFFICULTY_NIGHTMARE, DIFFICULTY_HELL, DIFFICULTY_COUNT } Difficulty;

typedef struct HeroProgress {
    int      quests[QUEST_COUNT]; // Stages
    uint64_t waypoints;           // One bit for each that was found, by their numbers in the table of levels
} HeroProgress;

typedef struct HeroSave {
    char         name[HERO_NAME_MAX_LENGTH + 1];
    HeroClass    hero_class;
    int          level;
    int64_t      experience;
    int          gold;
    int          stash_gold;
    int          quests[QUEST_COUNT]; // Stages in the current difficulty
    HeroHireling hireling;
    uint64_t     waypoints; // Also those of the current difficulty
    Difficulty   difficulty;
    HeroProgress others[DIFFICULTY_COUNT];         // In the other difficulties. Use HeroSave_GetStage to read them
    int          attributes[HERO_ATTRIBUTE_COUNT]; // Points that were added to those of the class
    int          attribute_points;                 // Not spent yet
    bool         second_set;                       // The hero uses the second weapon and shield now
    int          skill_points;                     // Not spent yet
    int          skill_count;
    HeroSkill    skills[HERO_SKILL_COUNT]; // Those that were learned
    int          left_skill;               // Ids of the skills on the mouse buttons, zero is the normal attack
    int          right_skill;
    int          hotkeys[HERO_HOTKEY_COUNT]; // The same for the function keys
    int64_t      modified;                   // Time of the last save
    uint64_t     id;                         // The same on all devices, zero if the hero was never shared
    bool         shared;                     // With the other devices of the player
    HeroStamp    stamp;                      // Only of those with an id
    bool         has_items;                  // False until the hero got the first equipment
    int          item_count;
    HeroItem     items[HERO_ITEMS_MAX];
} HeroSave;

typedef enum HeroSaveResult { HERO_SAVE_OK, HERO_SAVE_INVALID, HERO_SAVE_EXISTS, HERO_SAVE_IO_ERROR } HeroSaveResult;

const char *Difficulty_GetName(Difficulty difficulty);

int  HeroSave_GetStage(const HeroSave *hero, Difficulty difficulty, QuestId quest);
bool HeroSave_IsOpen(const HeroSave *hero, Difficulty difficulty); // Whether the hero may play there
void HeroSave_SetDifficulty(HeroSave *hero, Difficulty difficulty);

const char *HeroClass_GetName(HeroClass hero_class);

// Sets the directory the heroes are stored in; it is created along with the first hero.
void HeroSave_SetDirectory(const char *directory);

// Names consist of latin letters and may contain a single dash or underscore, but not at either end.
bool HeroSave_IsNameCharAllowed(const char *text, char ch); // Whether ch may be appended to text
bool HeroSave_IsNameValid(const char *name);

// Stores a new hero. Never overwrites an existing one; names are compared case insensitively.
HeroSaveResult HeroSave_Create(const char *name, HeroClass hero_class);

// Overwrites the stored hero, and counts that for this device in the stamp of those with an id
HeroSaveResult HeroSave_Save(HeroSave *hero);
HeroSaveResult HeroSave_Delete(const char *name);
void           HeroSave_SetDevice(uint32_t device);

// Returns the stored heroes, most recently saved first. Unreadable files are skipped. Free the result with free().
HeroSave *HeroSave_List(size_t *count);
bool      HeroSave_Load(const char *name, HeroSave *hero);
bool      HeroSave_Exists(const char *name); // Also if the file cannot be read
uint32_t  HeroSave_GetChanges(void);         // Another number after something was stored or deleted

// The content of a file. Free the text with free(). Parsing fails for everything that is not a valid hero.
char *HeroSave_CreateText(const HeroSave *hero, size_t *size);
bool  HeroSave_Parse(const char *text, size_t size, HeroSave *hero);

// The same for copies in folders next to the heroes, or for the heroes themselves if the folder is NULL. The stamp does
// not change. File names have no extension.
void           HeroSave_GetStem(const char *name, char *out, size_t size); // The file name of a hero
HeroSaveResult HeroSave_StoreIn(const char *folder, const char *file_name, const HeroSave *hero);
HeroSaveResult HeroSave_RemoveFrom(const char *folder, const char *file_name);
bool           HeroSave_LoadFrom(const char *folder, const char *file_name, HeroSave *hero);
bool           HeroSave_ExistsIn(const char *folder, const char *file_name); // Also if the file cannot be read
HeroSave      *HeroSave_ListIn(const char *folder, size_t *count);

#endif // ABYSS_HERO_SAVE_H
