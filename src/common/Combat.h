#ifndef ABYSS_COMBAT_H
#define ABYSS_COMBAT_H

#include <stdbool.h>
#include <stdint.h>

// What decides a fight, for heroes and monsters alike
typedef struct Fighter {
    int level;
    int attack_rating;
    int defense;
    int min_damage;
    int max_damage;
} Fighter;

uint32_t Combat_Random(uint32_t *state, uint32_t limit);                      // Below the limit, which is not zero
int      Combat_GetHitChance(const Fighter *attacker, const Fighter *target); // In percent
int      Combat_Strike(const Fighter *attacker, const Fighter *target, uint32_t *random); // The damage, zero if missed
bool     Combat_IsStaggering(int damage, int max_life); // Whether a hit interrupts the target

// Heroes learn less from monsters far below their level
int Combat_ScaleExperience(int experience, int hero_level, int monster_level);

#endif // ABYSS_COMBAT_H
