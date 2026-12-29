#undef NDEBUG
#include "../src/common/Hirelings.h"
#include <assert.h>
#include <string.h>

// All numbers are made up
static const char *text = "Str\tStr/Lvl\tDex\tDex/Lvl\tSubType\tAct\tLevel\tGold\tExp/Lvl\tHP\tHP/Lvl\tDefense\tDef/"
                          "Lvl\tDmg-Min\tDmg-Max\tDmg/Lvl\t"
                          "Chance2\tChancePerLevel2\n"
                          "20\t8\t30\t16\tFire - Normal\t1\t3\t70\t10\t30\t5\t11\t4\t2\t4\t8\t20\t1\n"
                          "20\t8\t30\t16\tFire - Normal\t1\t20\t70\t10\t200\t6\t90\t5\t9\t12\t16\t50\t0\n"
                          "20\t8\t30\t16\tIce - Normal\t1\t3\t90\t10\t33\t5\t11\t4\t2\t4\t8\t20\t1\n"
                          "20\t8\t30\t16\tFire - Normal\t2\t5\t1\t1\t1\t1\t1\t1\t1\t1\t1\t1\t1\n"
                          "50\t8\t30\t16\tDef-Normal\t2\t9\t300\t10\t120\t8\t40\t8\t6\t12\t8\t70\t0\n"
                          "40\t8\t30\t16\tCold-Normal\t3\t15\t900\t10\t150\t6\t80\t4\t1\t7\t8\t70\t0\n"
                          "90\t8\t30\t16\t1hs-Normal\t5\t28\t9000\t10\t280\t12\t180\t7\t16\t20\t8\t70\t0\n";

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
    Summon       summon   = Hirelings_GetSummon(table, &hireling, NULL, 0);
    assert(summon.life == 40 && summon.defense == 19 && summon.min_damage == 4 && summon.max_damage == 6);
    assert(summon.special == SUMMON_SHOT_FIRE_ARROW && summon.special_chance == 22 && summon.special_hit.chill == 0);
    assert(summon.special_hit.max[ELEMENT_FIRE] > summon.special_hit.min[ELEMENT_FIRE]);
    hireling.level = 21;
    summon         = Hirelings_GetSummon(table, &hireling, NULL, 0);
    assert(summon.life == 206 && summon.min_damage == 11);
    const int price = Hirelings_GetPrice(table, &hireling);
    hireling.level  = 5;
    assert(price > Hirelings_GetPrice(table, &hireling) && Hirelings_GetPrice(table, &hireling) > 70);
    assert(Hirelings_GetRevivalPrice(&hireling) > 0);
    hireling.kind = HIRELING_KIND_COLD;
    summon        = Hirelings_GetSummon(table, &hireling, NULL, 0);
    assert(summon.life == 43 && summon.special == SUMMON_SHOT_COLD_ARROW && summon.special_hit.chill > 0);

    // Items make them stronger
    assert(Hirelings_GetStrength(table, &hireling) == 22 && Hirelings_GetDexterity(table, &hireling) == 34);
    const ItemKind      bow_kind = {.weapon = true, .min_damage = 10, .max_damage = 20};
    const ItemKind      cap_kind = {.defense = 10};
    const InventoryItem bow      = {
        &bow_kind,
        {.property_count = 3,
                  .properties     = {
             {ITEM_STAT_DAMAGE_PERCENT, 50, 0}, {ITEM_STAT_ATTACK_SPEED, 100, 0}, {ITEM_STAT_MAX_FIRE, 9, 0}}}
    };
    const InventoryItem cap = {
        &cap_kind, {.property_count = 1, .properties = {{ITEM_STAT_LIFE, 25, 0}}}
    };
    const InventoryItem *gear[]   = {&bow, &cap};
    const Summon         stronger = Hirelings_GetSummon(table, &hireling, gear, 2);
    assert(stronger.min_damage >= summon.min_damage + 15 && stronger.max_damage >= summon.max_damage + 30);
    assert(stronger.life == summon.life + 25 && stronger.defense == summon.defense + 10);
    assert(stronger.pause == summon.pause / 2 && stronger.hit.max[ELEMENT_FIRE] == 9);
    assert(stronger.hit.fighter.min_damage == stronger.min_damage);

    // They learn, but never more than the hero
    assert(!Hirelings_AddExperience(table, &hireling, 1, 50) && hireling.level == 5);
    assert(Hirelings_AddExperience(table, &hireling, 1000000, 8) && hireling.level == 8);
    assert(!Hirelings_AddExperience(table, &hireling, 1, 8));

    // Those of the other acts fight in their own ways, and nobody of them is a beginner
    assert(Hirelings_GetFirstLevel(table, HIRELING_KIND_DEFIANCE) == 9);
    for (int i = 0; i < 50; i++) {
        const HeroHireling guard = Hirelings_RollKind(table, HIRELING_KIND_DEFIANCE, 1 + i, &random);
        assert(guard.level >= 9 && guard.level <= (i < 9 ? 9 : 1 + i) && guard.name >= 1 && guard.name <= 21);
    }
    char               key[16];
    const HeroHireling guard = {.name = 3, .kind = HIRELING_KIND_DEFIANCE, .level = 10};
    const HeroHireling wolf  = {.name = 1, .kind = HIRELING_KIND_WOLF_COLD, .level = 20};
    const HeroHireling barb  = {.name = 60, .kind = HIRELING_KIND_BARBARIAN, .level = 30};
    Hirelings_GetNameKey(&guard, key, sizeof(key));
    assert(strcmp(key, "merca203") == 0);
    Hirelings_GetNameKey(&barb, key, sizeof(key));
    assert(strcmp(key, "MercX160") == 0);
    summon = Hirelings_GetSummon(table, &guard, NULL, 0);
    assert(summon.shot == SUMMON_SHOT_NONE && !summon.archer && strcmp(summon.name, "Guard") == 0);
    assert(summon.special_hit.fighter.max_damage > summon.max_damage && summon.defense > 48); // With the own aura
    SkillBonuses bonuses = {0};
    Hirelings_AddAura(&guard, &bonuses);
    assert(bonuses.defense > 0 && bonuses.attack == 0);
    summon = Hirelings_GetSummon(table, &wolf, NULL, 0);
    assert(summon.archer && !summon.hit.weapon && summon.shot == SUMMON_SHOT_COLD);
    assert(summon.hit.min[ELEMENT_COLD] > 10 && summon.hit.chill > 0);
    assert(summon.special_hit.max[ELEMENT_COLD] > summon.hit.max[ELEMENT_COLD]);
    summon = Hirelings_GetSummon(table, &barb, NULL, 0);
    assert(summon.shot == SUMMON_SHOT_NONE && summon.special_hit.stun > 0 && summon.life == 304);
    const ItemKind sword = {.type = "swor", .weapon = true, .hero_class = HERO_CLASS_COUNT};
    const ItemKind spear = {.type = "spea", .weapon = true, .two_handed = true, .hero_class = HERO_CLASS_COUNT};
    assert(Inventory_IsForHireling(HIRELING_KIND_AIM, &spear, EQUIPMENT_SLOT_RIGHT_ARM));
    assert(!Inventory_IsForHireling(HIRELING_KIND_AIM, &sword, EQUIPMENT_SLOT_RIGHT_ARM));
    assert(Inventory_IsForHireling(HIRELING_KIND_BARBARIAN, &sword, EQUIPMENT_SLOT_RIGHT_ARM));
    assert(!Inventory_IsForHireling(HIRELING_KIND_FIRE, &sword, EQUIPMENT_SLOT_RIGHT_ARM));
    DataTable_Destroy(&table);
    return 0;
}
