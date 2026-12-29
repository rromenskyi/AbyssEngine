#ifndef ABYSS_HIRELINGS_H
#define ABYSS_HIRELINGS_H

#include "../types/DataTable.h"
#include "Inventory.h"
#include "Skills.h"

#define HIRELING_SKILL (-1) // Stands for the skill that calls other allies

typedef enum HirelingOrigin {
    HIRELING_ORIGIN_ROGUES,
    HIRELING_ORIGIN_GUARDS,
    HIRELING_ORIGIN_WOLVES,
    HIRELING_ORIGIN_BARBARIANS
} HirelingOrigin;

HirelingOrigin Hirelings_GetOrigin(HirelingKind kind);
int            Hirelings_GetFirstLevel(const DataTable *table, HirelingKind kind);          // Nobody of them has less
void           Hirelings_GetNameKey(const HeroHireling *hireling, char *text, size_t size); // In the texts of the game
const char    *Hirelings_GetTrade(HirelingKind kind);                                       // What they can do

// Somebody from the camp of the rogues, or of the given kind, who is about as experienced as the hero
HeroHireling Hirelings_Roll(const DataTable *table, int hero_level, uint32_t *random);
HeroHireling Hirelings_RollKind(const DataTable *table, HirelingKind kind, int hero_level, uint32_t *random);

// What the hero gets from the aura of a guard
void Hirelings_AddAura(const HeroHireling *hireling, SkillBonuses *bonuses);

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
