#ifndef ABYSS_CUBE_H
#define ABYSS_CUBE_H

#include "ItemMagic.h"

#define CUBE_ITEMS_MAX (CUBE_COLUMNS * CUBE_ROWS)
#define NO_RECIPE      (-1)

// The recipes of the Horadric Cube, as the table of the game tells them
typedef struct Cube Cube;

Cube *Cube_Create(const DataTable *table); // Returns NULL if out of memory. Copies what it needs
void  Cube_Destroy(Cube **cube);
int   Cube_GetCount(const Cube *cube);

// Finds the recipe for exactly these items, in any order. Returns NO_RECIPE if there is none.
int Cube_Find(const Cube *cube, const InventoryItem *const *items, int count);

bool Cube_IsPortal(const Cube *cube, int recipe); // Whether it opens the way to the cows and makes nothing

// The code of what comes out. It may be another one of the same kind as an ingredient.
const char *Cube_GetProduct(const Cube *cube, int recipe, const InventoryItem *const *items, int count);

// Makes the product, for which the caller has looked up the kind
HeroItem Cube_Make(const Cube *cube, int recipe, const MagicTables *tables, const ItemKind *kind, int hero_level,
                   uint32_t *random);

#endif // ABYSS_CUBE_H
