#ifndef ABYSS_ITEM_TABLE_H
#define ABYSS_ITEM_TABLE_H

#include "Inventory.h"

// All kinds of items in the game
typedef struct ItemTable ItemTable;

ItemTable      *ItemTable_Create(void);
void            ItemTable_Destroy(ItemTable **table);
const ItemKind *ItemTable_Find(const ItemTable *table, const char *code); // Returns NULL if there is no such item
int             ItemTable_FindSlot(const char *code);                     // Returns an equipment slot or NO_ITEM

#endif // ABYSS_ITEM_TABLE_H
