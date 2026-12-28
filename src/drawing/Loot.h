#ifndef ABYSS_LOOT_H
#define ABYSS_LOOT_H

#include "../common/Inventory.h"
#include "LevelMap.h"

#define NO_LOOT (-1)

// The items and the gold that lie on the ground. They are referred to by index, which changes when something is
// removed.
typedef struct Loot Loot;

Loot *Loot_Create(const LevelMap *map, const char *palette_name);
void  Loot_Destroy(Loot **loot);

// Lets something fall to a free place around a position, given in subtiles. The quantity of gold is its amount.
void Loot_Drop(Loot *loot, const ItemKind *kind, const HeroItem *item, double x, double y);
// For several players. The host gives an id to everything. Whoever drops something chooses the place, which stays free
// for a moment until the host has answered.
PathPoint Loot_ReservePlace(Loot *loot, double x, double y);
void      Loot_Add(Loot *loot, const ItemKind *kind, const HeroItem *item, PathPoint cell, uint32_t id, bool old);
void      Loot_Clear(Loot *loot);
int       Loot_FindId(const Loot *loot, uint32_t id); // Returns an index or NO_LOOT
uint32_t  Loot_GetId(const Loot *loot, int index);

void Loot_SetQuantity(Loot *loot, int index, int quantity);
void Loot_Remove(Loot *loot, int index);
void Loot_Update(Loot *loot, uint64_t delta);

size_t          Loot_GetCount(const Loot *loot);
void            Loot_GetMapObjects(Loot *loot, MapObject *result);       // Has room for all of them
int             Loot_FindAt(const Loot *loot, int world_x, int world_y); // Returns an index or NO_LOOT
const ItemKind *Loot_GetKind(const Loot *loot, int index);
const HeroItem *Loot_GetItem(const Loot *loot, int index);
PathPoint       Loot_GetCell(const Loot *loot, int index);

#endif // ABYSS_LOOT_H
