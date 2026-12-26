#ifndef ABYSS_HERO_TABLE_H
#define ABYSS_HERO_TABLE_H

#include "ItemTable.h"

// What the game files say about the hero classes
typedef struct HeroTable HeroTable;

typedef struct HeroStats {
    int life;
    int mana;
    int stamina;
} HeroStats;

HeroTable *HeroTable_Create(void);
void       HeroTable_Destroy(HeroTable **table);
HeroStats  HeroTable_GetStats(const HeroTable *table, HeroClass hero_class, int level); // Without any bonuses
void       HeroTable_AddFirstItems(const HeroTable *table, HeroClass hero_class, const ItemTable *items,
                                   Inventory *inventory);

#endif // ABYSS_HERO_TABLE_H
