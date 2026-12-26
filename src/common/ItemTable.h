#ifndef ABYSS_ITEM_TABLE_H
#define ABYSS_ITEM_TABLE_H

#include "Inventory.h"

// All kinds of items in the game
typedef struct ItemTable ItemTable;

ItemTable      *ItemTable_Create(void);
void            ItemTable_Destroy(ItemTable **table);
int             ItemTable_GetCount(const ItemTable *table);
const ItemKind *ItemTable_GetKind(const ItemTable *table, int index);
const ItemKind *ItemTable_Find(const ItemTable *table, const char *code); // Returns NULL if there is no such item
int             ItemTable_FindSlot(const char *code);                     // Returns an equipment slot or NO_ITEM

// Picks an item by its code or from a group of similar ones: "weap6" stands for the weapons of the levels 4 to 6.
// Returns NULL if there is nothing to choose from.
const ItemKind *ItemTable_Pick(const ItemTable *table, const char *code, uint32_t *random);

#endif // ABYSS_ITEM_TABLE_H
