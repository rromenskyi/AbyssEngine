#ifndef ABYSS_INVENTORY_H
#define ABYSS_INVENTORY_H

#include "Combat.h"
#include "HeroSave.h"

#define NO_ITEM          (-1)
#define BACKPACK_COLUMNS 10
#define BACKPACK_ROWS    4
#define CUBE_COLUMNS     3
#define CUBE_ROWS        4
#define CUBE_CODE        "box"
#define STASH_COLUMNS    6
#define STASH_ROWS       8
#define BELT_COLUMNS     4

#define ITEM_LOOK_MAX_LENGTH 4
#define ITEM_ARMOR_PARTS     6 // Arms, torso, legs and shoulders

typedef enum EquipmentSlot {
    EQUIPMENT_SLOT_HEAD,
    EQUIPMENT_SLOT_NECK,
    EQUIPMENT_SLOT_TORSO,
    EQUIPMENT_SLOT_RIGHT_ARM,
    EQUIPMENT_SLOT_LEFT_ARM,
    EQUIPMENT_SLOT_RIGHT_HAND,
    EQUIPMENT_SLOT_LEFT_HAND,
    EQUIPMENT_SLOT_BELT,
    EQUIPMENT_SLOT_FEET,
    EQUIPMENT_SLOT_GLOVES,
    EQUIPMENT_SLOT_COUNT
} EquipmentSlot;

typedef enum Trader {
    TRADER_AKARA,
    TRADER_GHEED,
    TRADER_CHARSI,
    TRADER_FARA,
    TRADER_LYSANDER,
    TRADER_DROGNAN,
    TRADER_ELZIX,
    TRADER_HRATLI,
    TRADER_ORMUS,
    TRADER_ALKOR,
    TRADER_ASHEARA,
    TRADER_HALBU,
    TRADER_JAMELLA,
    TRADER_LARZUK,
    TRADER_MALAH,
    TRADER_ANYA,
    TRADER_COUNT,
    NO_TRADER
} Trader;

#define ITEM_VARIANTS_MAX 6

// What all items with the same code have in common
typedef struct ItemKind {
    char     code[HERO_ITEM_CODE_MAX_LENGTH + 1];
    char     name[48];
    char     image[16];
    char     variants[ITEM_VARIANTS_MAX][16]; // Other images that single items may have instead
    int      variant_count;
    char     ground_image[16]; // Of it falling to the ground
    char     type[8];
    int      sound;     // Number of the sound it makes, zero if there is none
    int      level;     // Of the monsters that start to leave it behind
    bool     spawnable; // May be found at random
    int      width;     // In cells
    int      height;
    int      stack_size; // Of new items, zero if they have no quantity
    int      max_stack;
    unsigned slots; // One bit for each equipment slot it fits into
    bool     weapon;
    bool     two_handed;
    bool     quiver;
    char     ammunition[8]; // Type of the quivers it shoots with, empty for other weapons
    bool     beltable;
    bool     prefers_belt;
    int      min_damage;
    int      max_damage;
    int      missile; // What it looks like when it is thrown, a number in the table of missiles, or zero
    bool     grenade; // Breaks where it lands and only does the damage of a throw
    int      min_throw;
    int      max_throw;
    Element  throw_element;
    int      min_throw_element;
    int      max_throw_element;
    int      strength_bonus; // Percent of the strength that is added to the damage, in percent
    int      dexterity_bonus;
    int      defense;
    int      block; // Percent
    int      required_strength;
    int      required_dexterity;
    int      required_level;
    int      durability; // Zero if it never breaks
    int      max_sockets;
    int      socket_effect;                   // What gems do in it: like in weapons, like in helmets or like in shields
    bool     socketable;                      // A gem, a rune or a jewel
    int      hero_class;                      // Only for this one, or HERO_CLASS_COUNT
    bool     armor;                           // Listed in the table of armor
    char     look[ITEM_LOOK_MAX_LENGTH + 1];  // Name of the images that show it on a hero
    int      component;                       // The body part these images are for
    int      armor_weights[ITEM_ARMOR_PARTS]; // Zero is light, 2 is heavy; only for body armor
    char     weapon_class[4];
    int      cost;
    bool     always_in_stock;
    int      stock_min[TRADER_COUNT]; // How many of them the traders have
    int      stock_max[TRADER_COUNT];
} ItemKind;

typedef struct InventoryItem {
    const ItemKind *kind;
    HeroItem        saved; // Its position and quantity
} InventoryItem;

// Everything a hero owns. Start with an empty (zeroed) one.
typedef struct Inventory {
    HirelingKind  hireling; // Who wears the things in that place
    InventoryItem items[HERO_ITEMS_MAX];
    int           count;
} Inventory;

bool Inventory_IsForHireling(HirelingKind hireling, const ItemKind *kind, int slot);

// These return the index of an item or NO_ITEM. For equipment, x is the slot.
int Inventory_FindAt(const Inventory *inventory, ItemPlace place, int x, int y);
int Inventory_FindHeld(const Inventory *inventory);

// Puts an item into the hand, which has to be empty
bool Inventory_PickUp(Inventory *inventory, int index);

// Puts the item in the hand somewhere. If a single item is in the way, it ends up in the hand. Stacks of the same kind
// are joined and scrolls go into their book instead.
bool Inventory_PutDown(Inventory *inventory, ItemPlace place, int x, int y);

// Puts on something from the backpack or the stash. What was worn before takes its place or goes to the backpack.
// Returns false and changes nothing if that is not possible.
bool Inventory_Equip(Inventory *inventory, int index);

void Inventory_SwapSets(Inventory *inventory); // Takes the other weapon and shield into the hands

// The weapon in use if it needs ammunition, or NULL
const ItemKind *Inventory_GetLauncher(const Inventory *inventory);

// Makes sure that there is ammunition for the launcher, if necessary with a quiver from the backpack. Returns false if
// there is none left.
bool Inventory_Reload(Inventory *inventory);

bool Inventory_UseAmmunition(Inventory *inventory); // Takes one shot. Returns false if there is none left.

// Finds the weapon in the hand that can be thrown, or NO_ITEM
int Inventory_FindThrown(const Inventory *inventory);

// Takes one of them from the hand. When the last one is gone, others of the same kind follow from the backpack.
void Inventory_Throw(Inventory *inventory);

void Inventory_Remove(Inventory *inventory, int index); // Later items move up

// Adds an item at the given position, or anywhere if that is not possible. Returns false if there is no room.
bool Inventory_Add(Inventory *inventory, const ItemKind *kind, const HeroItem *item);

// The image of a single item. It only depends on its properties, so it stays the same.
const char *Inventory_GetImage(const ItemKind *kind, const HeroItem *item);

// Puts a scroll that was found into a book in the backpack. Returns false if it is something else, or no book has room.
bool Inventory_AddToBook(Inventory *inventory, const ItemKind *kind);

// Adds an item to the belt or the backpack, whatever its position says. Returns false if there is no room.
bool Inventory_Carry(Inventory *inventory, const ItemKind *kind, const HeroItem *item);

// Finds the stack or the book that the held item would join at a position, or NO_ITEM
int Inventory_FindReceiver(const Inventory *inventory, ItemPlace place, int x, int y);

// Takes an item into the hand. Returns false if there is one already.
bool Inventory_Hold(Inventory *inventory, const ItemKind *kind, const HeroItem *item);

#endif // ABYSS_INVENTORY_H
