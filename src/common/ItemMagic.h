#ifndef ABYSS_ITEM_MAGIC_H
#define ABYSS_ITEM_MAGIC_H

#include "../types/DataTable.h"
#include "Inventory.h"

// The tables that magic items are made of
typedef struct MagicTables {
    const DataTable *types;
    const DataTable *affixes[2]; // Prefixes and suffixes
    const DataTable *names[2];   // The two words of the names of rare items
    const DataTable *uniques;    // This and the following ones may be NULL
    const DataTable *sets;
    const DataTable *gems;
    const DataTable *runewords;
    const DataTable *superior;                                        // What makes plain items better
    const DataTable *low;                                             // Words for bad ones
    const char *(*translate)(const char *name, const char *fallback); // Names in the tables are keys of texts
} MagicTables;

// Whether an item type is the wanted one or belongs to it
bool ItemMagic_IsOfType(const DataTable *types, const char *type, const char *wanted);

bool ItemMagic_IsCharm(const ItemKind *kind);    // Works in the backpack, and is always magic
bool ItemMagic_IsPossible(const ItemKind *kind); // It can be worn, or is a jewel or a charm
int  ItemMagic_FindClass(const char *code);      // Of a hero, by its three letters. Returns HERO_CLASS_COUNT if unknown
bool ItemMagic_IsJewelry(const ItemKind *kind);  // Never plain

// Adds a property of the tables to an item, with a random value in the given range. Returns false if there is nothing
// that works like this yet.
bool ItemMagic_AddProperty(HeroItem *item, const char *code, const char *param, int min, int max, uint32_t *random);

// Turns a plain item into one of the given quality. The level is that of the monster. It gets a lower quality if there
// are not enough affixes for it.
void ItemMagic_Enchant(const MagicTables *tables, const ItemKind *kind, int level, ItemQuality quality,
                       uint32_t *random, HeroItem *item);

// The same for an item that somebody has already. It stays where it is, and how it was made and used does not change.
// Returns false and leaves it alone if there are not enough affixes for the quality.
bool ItemMagic_Improve(const MagicTables *tables, const ItemKind *kind, int level, ItemQuality quality,
                       uint32_t *random, HeroItem *item);

void ItemMagic_AddSockets(const ItemKind *kind, uint32_t *random, HeroItem *item); // Only to some plain items
// To one that has none. Plain items get up to as many as they can have, magic ones up to two, others one. Returns false
// if that is not possible.
bool ItemMagic_DrillSockets(const ItemKind *kind, uint32_t *random, HeroItem *item);

// Puts a gem, a rune or a jewel into a free socket. Runes in the right order make a runeword. Returns false if it does
// not fit.
bool ItemMagic_Insert(const MagicTables *tables, const ItemKind *kind, HeroItem *item, const ItemKind *gem_kind,
                      const HeroItem *gem);

// Kinds of items that a gem or a rune does something else in
typedef enum SocketUse { SOCKET_USE_WEAPON, SOCKET_USE_ARMOR, SOCKET_USE_SHIELD, SOCKET_USE_COUNT } SocketUse;

// What a gem or a rune would add. The result is an item that only has these properties.
HeroItem ItemMagic_PreviewGem(const MagicTables *tables, const ItemKind *gem_kind, SocketUse use);

// What the parts of a set add when several are worn. The bonus is an item that only has properties, for each part and
// for the whole set.
void        ItemMagic_GetSetBonus(const MagicTables *tables, const HeroItem *const *worn, int count, HeroItem *bonus);
const char *ItemMagic_GetSetName(const MagicTables *tables, const HeroItem *item);
// How well an item is made: plain ones are bad or superior at times, and many kinds can be ethereal. Call it last.
void ItemMagic_SetForm(const MagicTables *tables, const ItemKind *kind, int level, uint32_t *random, HeroItem *item);

// The kind as this very item has it, without its properties
ItemKind ItemMagic_GetForm(const ItemKind *kind, const HeroItem *item);

// "Ann's Superior Sword"
void ItemMagic_DescribeName(const MagicTables *tables, const ItemKind *kind, const HeroItem *item, char *text,
                            size_t size);

// Adds the poison of an item: all of its damage, and the milliseconds it takes if that is longer
void ItemMagic_AddPoison(const HeroItem *item, double *min, double *max, int *milliseconds);

int ItemMagic_GetMaxDurability(const ItemKind *kind, const HeroItem *item); // Zero if it never breaks

#endif // ABYSS_ITEM_MAGIC_H
