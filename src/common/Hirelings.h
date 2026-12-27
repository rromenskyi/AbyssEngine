#ifndef ABYSS_HIRELINGS_H
#define ABYSS_HIRELINGS_H

#include "../types/DataTable.h"
#include "Inventory.h"
#include "Skills.h"

#define HIRELING_SKILL (-1) // Stands for the skill that calls other allies

// Somebody from the first act who is about as experienced as the hero
HeroHireling Hirelings_Roll(const DataTable *table, int hero_level, uint32_t *random);

int Hirelings_GetPrice(const DataTable *table, const HeroHireling *hireling);
int Hirelings_GetRevivalPrice(const HeroHireling *hireling);

// Attributes without those of items, for the requirements
int Hirelings_GetStrength(const DataTable *table, const HeroHireling *hireling);
int Hirelings_GetDexterity(const DataTable *table, const HeroHireling *hireling);

// How strong the hireling is with the given items, which have to be usable
Summon Hirelings_GetSummon(const DataTable *table, const HeroHireling *hireling, const InventoryItem *const *items,
                           int count);

// Nobody gets ahead of the hero. Returns true if a new level was reached.
bool Hirelings_AddExperience(const DataTable *table, HeroHireling *hireling, int experience, int hero_level);

#endif // ABYSS_HIRELINGS_H
