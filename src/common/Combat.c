#include "Combat.h"

#define POINTS_PER_MIN_DAMAGE 20 // Points of an attribute, our own choice
#define POINTS_PER_MAX_DAMAGE 10
#define MIN_HIT_CHANCE        5
#define MAX_HIT_CHANCE        95
#define STAGGER_PART          12 // Hits that take at least this fraction of the life interrupt

uint32_t Combat_Random(uint32_t *state, uint32_t limit) {
    *state = (*state * 1664525U) + 1013904223U;
    return (*state >> 16) % limit;
}

int Combat_GetHitChance(const Fighter *attacker, const Fighter *target) {
    const int64_t rating  = attacker->attack_rating > 0 ? attacker->attack_rating : 0;
    const int64_t defense = target->defense > 0 ? target->defense : 0;
    const int64_t levels  = (int64_t)attacker->level + target->level;
    const int     least   = attacker->min_chance > MIN_HIT_CHANCE ? attacker->min_chance : MIN_HIT_CHANCE;
    if (rating + defense == 0 || levels <= 0) {
        return least;
    }
    const int64_t chance = 200 * rating * attacker->level / ((rating + defense) * levels);
    return chance < least ? least : (chance > MAX_HIT_CHANCE ? MAX_HIT_CHANCE : (int)chance);
}

int Combat_Strike(const Fighter *attacker, const Fighter *target, uint32_t *random) {
    if (Combat_Random(random, 100) >= (uint32_t)Combat_GetHitChance(attacker, target)) {
        return 0;
    }
    if (target->dodge > 0 && Combat_Random(random, 100) < (uint32_t)target->dodge) {
        return 0;
    }
    if (target->block > 0 && Combat_Random(random, 100) < (uint32_t)target->block) {
        return 0;
    }
    const int min = attacker->min_damage > 1 ? attacker->min_damage : 1;
    const int max = attacker->max_damage > min ? attacker->max_damage : min;
    return min + (int)Combat_Random(random, (uint32_t)(max - min) + 1);
}

static double Combat__GetPart(const Hit *hit, int element, const int resistances[ELEMENT_COUNT], uint32_t *random) {
    const double part   = Combat_Random(random, 1001) / 1000.0;
    const double damage = hit->min[element] + ((hit->max[element] - hit->min[element]) * part);
    return damage * (100 - resistances[element]) / 100.0;
}

double Combat_GetPoison(const Hit *hit, const int resistances[ELEMENT_COUNT], uint32_t *random) {
    const double result = Combat__GetPart(hit, ELEMENT_POISON, resistances, random);
    return result > 0 ? result : 0;
}

double Combat_Hit(const Hit *hit, const Fighter *target, const int resistances[ELEMENT_COUNT], uint32_t *random) {
    double result = 0;
    if (hit->weapon) {
        const int damage = Combat_Strike(&hit->fighter, target, random);
        if (damage == 0) {
            return 0;
        }
        const bool doubled = Combat_Random(random, 100) < (uint32_t)(hit->critical > 0 ? hit->critical : 0);
        result             = damage * (doubled ? 2 : 1) * (100 - resistances[hit->weapon_element]) / 100.0;
    }
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        result += i == ELEMENT_POISON ? 0 : Combat__GetPart(hit, i, resistances, random);
    }
    return result > 0 ? result : 0;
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

AttributeDamage Combat_GetAttributeDamage(int strength, int strength_bonus, int dexterity, int dexterity_bonus) {
    const int percent = ((strength * strength_bonus) + (dexterity * dexterity_bonus)) / 100;
    return (AttributeDamage){percent, percent / POINTS_PER_MIN_DAMAGE, percent / POINTS_PER_MAX_DAMAGE};
}
