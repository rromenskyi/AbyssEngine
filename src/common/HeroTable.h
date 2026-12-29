#ifndef ABYSS_HERO_TABLE_H
#define ABYSS_HERO_TABLE_H

#include "ItemTable.h"

// What the game files say about the hero classes
typedef struct HeroTable HeroTable;

typedef struct HeroStats {
    int life;
    int mana;
    int stamina;
    int run_drain; // Of stamina
    int attributes[HERO_ATTRIBUTE_COUNT];
    int attack_bonus;
    int block; // Percent, in addition to that of the shield
} HeroStats;

HeroTable *HeroTable_Create(void);
void       HeroTable_Destroy(HeroTable **table);
HeroStats  HeroTable_GetStats(const HeroTable *table, HeroClass hero_class, int level,
                              const int added[HERO_ATTRIBUTE_COUNT]);                       // Without items and skills
int64_t    HeroTable_GetNextLevel(const HeroTable *table, HeroClass hero_class, int level); // Experience it takes
void       HeroTable_AddFirstItems(const HeroTable *table, HeroClass hero_class, const ItemTable *items,
                                   Inventory *inventory);

#endif // ABYSS_HERO_TABLE_H
