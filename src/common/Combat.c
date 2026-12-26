#include "Combat.h"

#define MIN_HIT_CHANCE 5
#define MAX_HIT_CHANCE 95
#define STAGGER_PART   12 // Hits that take at least this fraction of the life interrupt

uint32_t Combat_Random(uint32_t *state, uint32_t limit) {
    *state = (*state * 1664525U) + 1013904223U;
    return (*state >> 16) % limit;
}

int Combat_GetHitChance(const Fighter *attacker, const Fighter *target) {
    const int64_t rating  = attacker->attack_rating > 0 ? attacker->attack_rating : 0;
    const int64_t defense = target->defense > 0 ? target->defense : 0;
    const int64_t levels  = (int64_t)attacker->level + target->level;
    if (rating + defense == 0 || levels <= 0) {
        return MIN_HIT_CHANCE;
    }
    const int64_t chance = 200 * rating * attacker->level / ((rating + defense) * levels);
    return chance < MIN_HIT_CHANCE ? MIN_HIT_CHANCE : (chance > MAX_HIT_CHANCE ? MAX_HIT_CHANCE : (int)chance);
}

int Combat_Strike(const Fighter *attacker, const Fighter *target, uint32_t *random) {
    if (Combat_Random(random, 100) >= (uint32_t)Combat_GetHitChance(attacker, target)) {
        return 0;
    }
    const int min = attacker->min_damage > 1 ? attacker->min_damage : 1;
    const int max = attacker->max_damage > min ? attacker->max_damage : min;
    return min + (int)Combat_Random(random, (uint32_t)(max - min) + 1);
}

bool Combat_IsStaggering(int damage, int max_life) { return damage > 0 && damage >= max_life / STAGGER_PART; }

int Combat_ScaleExperience(int experience, int hero_level, int monster_level) {
    static const int percents[] = {100, 100, 100, 100, 100, 100, 81, 62, 43, 24, 5}; // By the difference in level
    const int        last       = (int)(sizeof(percents) / sizeof(percents[0])) - 1;
    const int        difference = hero_level - monster_level;
    const int        index      = difference < 0 ? 0 : (difference > last ? last : difference);
    const int64_t    result     = (int64_t)experience * percents[index] / 100;
    return result < 1 && experience > 0 ? 1 : (int)result;
}
