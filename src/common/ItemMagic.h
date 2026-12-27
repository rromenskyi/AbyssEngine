#ifndef ABYSS_ITEM_MAGIC_H
#define ABYSS_ITEM_MAGIC_H

#include "../types/DataTable.h"
#include "Inventory.h"

// The tables that magic items are made of
typedef struct MagicTables {
    const DataTable *types;
    const DataTable *affixes[2];                                      // Prefixes and suffixes
    const DataTable *names[2];                                        // The two words of the names of rare items
    const char *(*translate)(const char *name, const char *fallback); // Names in the tables are keys of texts
} MagicTables;

// Whether an item type is the wanted one or belongs to it
bool ItemMagic_IsOfType(const DataTable *types, const char *type, const char *wanted);

bool ItemMagic_IsPossible(const ItemKind *kind); // It can be worn, and is no ammunition
bool ItemMagic_IsJewelry(const ItemKind *kind);  // Never plain

// Turns a plain item into one of the given quality. The level is that of the monster. It gets a lower quality if there
// are not enough affixes for it.
void ItemMagic_Enchant(const MagicTables *tables, const ItemKind *kind, int level, ItemQuality quality,
                       uint32_t *random, HeroItem *item);

#endif // ABYSS_ITEM_MAGIC_H
