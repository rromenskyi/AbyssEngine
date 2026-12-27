#undef NDEBUG
#include "../src/common/Hirelings.h"
#include <assert.h>
#include <string.h>

// All numbers are made up
static const char *text =
    "SubType\tAct\tLevel\tGold\tExp/Lvl\tHP\tHP/Lvl\tDefense\tDef/Lvl\tDmg-Min\tDmg-Max\tDmg/Lvl\t"
    "Chance2\tChancePerLevel2\n"
    "Fire - Normal\t1\t3\t70\t10\t30\t5\t11\t4\t2\t4\t8\t20\t1\n"
    "Fire - Normal\t1\t20\t70\t10\t200\t6\t90\t5\t9\t12\t16\t50\t0\n"
    "Ice - Normal\t1\t3\t90\t10\t33\t5\t11\t4\t2\t4\t8\t20\t1\n"
    "Fire - Normal\t2\t5\t1\t1\t1\t1\t1\t1\t1\t1\t1\t1\t1\n";

int main(void) {
    DataTable *table  = DataTable_Parse(text, strlen(text));
    uint32_t   random = 5;
    bool       cold   = false;
    bool       fire   = false;
    for (int i = 0; i < 200; i++) {
        const HeroHireling hireling = Hirelings_Roll(table, 1 + (i % 30), &random);
        assert(hireling.name >= 1 && hireling.name <= HIRELING_NAME_COUNT && !hireling.dead);
        assert(hireling.level >= 3 && hireling.level <= (i % 30 < 3 ? 3 : 1 + (i % 30)));
        cold |= hireling.kind == HIRELING_KIND_COLD;
        fire |= hireling.kind == HIRELING_KIND_FIRE;
    }
    assert(cold && fire);

    // Strength follows the row for the level
    HeroHireling hireling = {.name = 1, .kind = HIRELING_KIND_FIRE, .level = 5};
    Summon       summon   = Hirelings_GetSummon(table, &hireling);
    assert(summon.life == 40 && summon.defense == 19 && summon.min_damage == 4 && summon.max_damage == 6);
    assert(summon.special == SUMMON_SHOT_FIRE_ARROW && summon.special_chance == 22 && summon.special_hit.chill == 0);
    assert(summon.special_hit.max[ELEMENT_FIRE] > summon.special_hit.min[ELEMENT_FIRE]);
    hireling.level = 21;
    summon         = Hirelings_GetSummon(table, &hireling);
    assert(summon.life == 206 && summon.min_damage == 11);
    const int price = Hirelings_GetPrice(table, &hireling);
    hireling.level  = 5;
    assert(price > Hirelings_GetPrice(table, &hireling) && Hirelings_GetPrice(table, &hireling) > 70);
    assert(Hirelings_GetRevivalPrice(&hireling) > 0);
    hireling.kind = HIRELING_KIND_COLD;
    summon        = Hirelings_GetSummon(table, &hireling);
    assert(summon.life == 43 && summon.special == SUMMON_SHOT_COLD_ARROW && summon.special_hit.chill > 0);

    // They learn, but never more than the hero
    assert(!Hirelings_AddExperience(table, &hireling, 1, 50) && hireling.level == 5);
    assert(Hirelings_AddExperience(table, &hireling, 1000000, 8) && hireling.level == 8);
    assert(!Hirelings_AddExperience(table, &hireling, 1, 8));
    DataTable_Destroy(&table);
    return 0;
}
