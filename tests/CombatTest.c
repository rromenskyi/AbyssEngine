#undef NDEBUG
#include "../src/common/Combat.h"
#include <assert.h>

int main(void) {
    const Fighter hero   = {.level = 1, .attack_rating = 75, .defense = 6, .min_damage = 2, .max_damage = 5};
    const Fighter zombie = {.level = 1, .attack_rating = 3, .defense = 5, .min_damage = 1, .max_damage = 3};
    const Fighter nobody = {0};
    const Fighter giant  = {.level = 99, .attack_rating = 2000000000, .defense = 2000000000};
    assert(Combat_GetHitChance(&hero, &zombie) == 93);
    assert(Combat_GetHitChance(&zombie, &hero) == 33);
    Fighter archer    = zombie;
    archer.min_chance = 40;
    assert(Combat_GetHitChance(&archer, &hero) == 40 && Combat_GetHitChance(&archer, &zombie) >= 40);
    assert(Combat_GetHitChance(&nobody, &nobody) == 5);
    assert(Combat_GetHitChance(&hero, &giant) == 5);
    assert(Combat_GetHitChance(&giant, &hero) == 95);

    uint32_t random  = 1;
    int      hits    = 0;
    int      seen[6] = {0};
    for (int i = 0; i < 10000; i++) {
        const int damage = Combat_Strike(&hero, &zombie, &random);
        assert(damage == 0 || (damage >= 2 && damage <= 5));
        hits += damage > 0;
        seen[damage]++;
    }
    assert(hits > 9000 && hits < 9600);
    assert(seen[2] > 0 && seen[3] > 0 && seen[4] > 0 && seen[5] > 0);

    Fighter dancer = zombie;
    dancer.dodge   = 100;
    for (int i = 0; i < 100; i++) {
        assert(Combat_Strike(&hero, &dancer, &random) == 0);
    }

    // Poison works later
    const Hit poison = {
        .min = {[ELEMENT_FIRE] = 5, [ELEMENT_POISON] = 40},
          .max = {[ELEMENT_FIRE] = 5, [ELEMENT_POISON] = 40}
    };
    const int half[ELEMENT_COUNT] = {[ELEMENT_POISON] = 50};
    assert((int)Combat_Hit(&poison, &zombie, half, &random) == 5);
    assert((int)Combat_GetPoison(&poison, half, &random) == 20);

    assert(Combat_IsStaggering(5, 60) && !Combat_IsStaggering(4, 60) && !Combat_IsStaggering(0, 1));

    assert(Combat_ScaleExperience(33, 1, 1) == 33 && Combat_ScaleExperience(33, 1, 50) == 33);
    assert(Combat_ScaleExperience(100, 7, 1) == 81 && Combat_ScaleExperience(100, 99, 1) == 5);
    assert(Combat_ScaleExperience(3, 99, 1) == 1 && Combat_ScaleExperience(0, 1, 1) == 0);

    // Strength is worth something with every weapon, even if a percentage of its damage is less than one
    const AttributeDamage weak   = Combat_GetAttributeDamage(15, 75, 20, 75);
    const AttributeDamage strong = Combat_GetAttributeDamage(30, 75, 20, 75);
    assert(weak.percent == 26 && weak.min == 1 && weak.max == 2);
    assert(strong.percent == 37 && strong.min == 1 && strong.max == 3);
    assert(Combat_GetAttributeDamage(30, 0, 30, 0).max == 0);
    return 0;
}
