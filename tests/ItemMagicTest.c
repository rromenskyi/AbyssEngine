#undef NDEBUG
#include "../src/common/ItemMagic.h"
#include <assert.h>
#include <string.h>

// Made up tables, not those of the game
static const char type_text[] =
    "Code\tEquiv1\tEquiv2\nweap\t\t\nblad\tweap\t\ndagg\tblad\t\nhat\t\t\nloop\tloop\tloop\n";
static const char prefix_text[] = "Name\tspawnable\trare\tlevel\tmaxlevel\tclasspecific\tfrequency\tgroup\tmod1code\t"
                                  "mod1min\tmod1max\tmod2code\tmod2min\tmod2max\titype1\tetype1\n"
                                  "Good\t1\t1\t1\t\t\t\t1\tdmg%\t10\t20\t\t\t\tblad\t\n"
                                  "Better\t1\t1\t30\t\t\t\t1\tdmg%\t100\t200\t\t\t\tblad\t\n"
                                  "Blunt\t1\t1\t1\t\t\t\t2\tatt\t5\t5\t\t\t\tweap\tblad\n"
                                  "Strange\t1\t1\t1\t\t\t\t3\tnot-yet\t5\t5\t\t\t\tblad\t\n"
                                  "Strong\t1\t1\t1\t\t\t\t4\tstr\t2\t2\tmove2\t10\t10\tblad\t\n";
static const char suffix_text[] = "Name\tspawnable\trare\tlevel\tfrequency\tgroup\tmod1code\tmod1min\tmod1max\titype1\n"
                                  "of Might\t1\t1\t1\t\t10\tstr\t3\t3\tblad\n"
                                  "of Plain\t1\t0\t1\t\t11\tdex\t1\t1\tblad\n"
                                  "of Never\t1\t1\t1\t0\t12\tdex\t9\t9\tblad\n";
static const char word_text[]   = "name\titype1\nSome\tweap\nWrong\that\n";

static const char unique_text[] = "name\tcompleted\tLevel\tLevelReq\tcode\tItemMod1Code\tItemMod1Param\tItemMod1Min\t"
                                  "ItemMod1Max\tItemMod2Code\tItemMod2Param\tItemMod2Min\tItemMod2Max\n"
                                  "Nobody\t0\t1\t1\tdgr\tstr\t\t1\t1\t\t\t\t\n"
                                  "Needle\t1\t5\t4\tdgr\tdmg-fire\t\t3\t9\tnot-yet\t\t1\t1\n";
static const char set_text[] =
    "Name\tlevel\tNumItems\tItem1\tItem1 Suffix\tItem1 Lvlreq\tI1Code1\tI1Param1\tI1Min1\t"
    "I1Max1\tI1CodeA\tI1ParamA\tI1MinA\tI1MaxA\tItem2\tItem2 Suffix\tItem2 LvlReq\tI2Code1\t"
    "I2Param1\tI2Min1\tI2Max1\tFCode1\tFParam1\tFMin1\tFMax1\n"
    "Other\t90\t2\tdgr\tFar\t9\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
    "Pair\t3\t2\tdgr\tTooth\t3\tstr\t\t2\t2\tdex\t\t7\t7\tcap\tSkin\t2\tac\t\t5\t5\thp\t\t30\t30\n";
static const char gem_text[] =
    "code\tweaponMod1Code\tweaponMod1Min\tweaponMod1Max\thelmMod1Code\thelmMod1Min\thelmMod1Max\n"
    "gem\tatt\t40\t40\tstr\t3\t3\nr01\tstr\t1\t1\tac\t1\t1\nr02\tdex\t1\t1\tac\t2\t2\n";
static const char rune_text[] = "Rune Name\tcomplete\titype1\tRune1\tRune2\tRune3\tT1Code1\tT1Param1\tT1Min1\tT1Max1\n"
                                "Word\t1\tweap\tr01\tr02\t\thp\t\t50\t50\nLate\t0\tweap\tr02\tr01\t\thp\t\t9\t9\n";

static const ItemKind dagger = {
    .code = "dgr", .name = "Dagger", .type = "dagg", .slots = 1, .weapon = true, .durability = 20, .max_sockets = 2};
static const ItemKind hat = {.code = "cap", .name = "Cap", .type = "hat", .slots = 1, .socket_effect = 1};

static DataTable *parse(const char *text) {
    DataTable *result = DataTable_Parse(text, strlen(text));
    assert(result != NULL);
    return result;
}

static int find(const HeroItem *item, ItemStat stat) {
    for (int i = 0; i < item->property_count; i++) {
        if (item->properties[i].stat == stat) {
            return item->properties[i].value;
        }
    }
    return 0;
}

// How well things are made
static void test_form(const DataTable *types) {
    DataTable     *superior  = parse("mod1code\tmod1param\tmod1min\tmod1max\tmod2code\tarmor\tweapon\n"
                                     "dmg%\t0\t5\t15\t\t0\t1\nac%\t0\t5\t15\t\t1\t0\nnot-yet\t0\t1\t1\t\t0\t1\n");
    const ItemKind sword     = {.code              = "swd",
                                .name              = "Sword",
                                .type              = "dagg",
                                .slots             = 1,
                                .weapon            = true,
                                .min_damage        = 10,
                                .max_damage        = 20,
                                .durability        = 50,
                                .required_strength = 30,
                                .max_sockets       = 2};
    MagicTables    tables    = {.types = types, .superior = superior};
    uint32_t       random    = 7;
    int            counts[3] = {0, 0, 0};
    char           text[96];
    for (int i = 0; i < 3000; i++) {
        HeroItem item = {.socket_count = 1};
        ItemMagic_SetForm(&tables, &sword, 1 + (i % 40), &random, &item);
        const ItemKind form  = ItemMagic_GetForm(&sword, &item);
        counts[0]           += item.grade == ITEM_GRADE_SUPERIOR;
        counts[1]           += item.grade >= ITEM_GRADE_LOW;
        counts[2]           += item.ethereal;
        assert(item.grade < ITEM_GRADE_COUNT &&
               (item.grade < ITEM_GRADE_LOW || (item.socket_count == 0 && !item.ethereal)));
        const int bonus = find(&item, ITEM_STAT_DAMAGE_PERCENT);
        assert(item.grade == ITEM_GRADE_SUPERIOR ? bonus >= 5 && bonus <= 15 : bonus == 0);
        if (item.ethereal) {
            assert(form.max_damage > 20 && form.required_strength < 30 &&
                   ItemMagic_GetMaxDurability(&sword, &item) < 50);
        } else {
            assert(item.grade >= ITEM_GRADE_LOW ? form.max_damage < 20 && form.durability < 50 : form.max_damage == 20);
        }
    }
    assert(counts[0] > 100 && counts[1] > counts[0] / 2 && counts[2] > 20 && counts[2] < 300);
    HeroItem item = {.grade = ITEM_GRADE_SUPERIOR, .maker = "Ann"};
    ItemMagic_DescribeName(&tables, &sword, &item, text, sizeof(text));
    assert(strcmp(text, "Ann's Superior Sword") == 0);
    item = (HeroItem){.quality = ITEM_QUALITY_RARE, .title = "Some Tooth", .unidentified = true};
    ItemMagic_DescribeName(&tables, &sword, &item, text, sizeof(text));
    assert(strcmp(text, "Sword") == 0);

    // Only what is used in a fight is made well or badly, and nothing that has a name already
    static const ItemKind others[] = {
        {.code = "hp1", .name = "Potion", .type = "hpot"},
        {.code = "tsc", .name = "Scroll", .type = "scro"},
        {.code = "gem", .name = "Gem", .type = "gem"},
        {.code = "rin", .name = "Ring", .type = "ring", .slots = 1},
        {.code = "aqv", .name = "Arrows", .type = "bowq", .slots = 1, .quiver = true},
    };
    for (int i = 0; i < 500; i++) {
        item = (HeroItem){0};
        ItemMagic_SetForm(&tables, &others[i % 5], 10, &random, &item);
        assert(item.grade == ITEM_GRADE_NORMAL && !item.ethereal && item.property_count == 0);
        item = (HeroItem){.quality = i % 2 == 0 ? ITEM_QUALITY_UNIQUE : ITEM_QUALITY_SET, .title = "Thing"};
        ItemMagic_SetForm(&tables, &sword, 10, &random, &item);
        assert(item.grade == ITEM_GRADE_NORMAL && (!item.ethereal || item.quality == ITEM_QUALITY_UNIQUE));
    }
    tables.low = parse("Name\nCrude\nCracked\nDamaged\nLow Quality\n");
    item       = (HeroItem){.grade = ITEM_GRADE_LOW};
    ItemMagic_DescribeName(&tables, &sword, &item, text, sizeof(text));
    assert(strcmp(text, "Crude Sword") == 0);
    item.grade = (ItemGrade)(ITEM_GRADE_LOW + 3);
    ItemMagic_DescribeName(&tables, &sword, &item, text, sizeof(text));
    assert(strcmp(text, "Low Quality Sword") == 0);
    DataTable *low = (DataTable *)tables.low;
    DataTable_Destroy(&low);

    // Poison comes with its time, and skills are not added up
    double min  = 0;
    double max  = 0;
    int    time = 0;
    item        = (HeroItem){0};
    assert(ItemMagic_AddProperty(&item, "dmg-pois", "75", 256, 512, &random));
    ItemMagic_AddPoison(&item, &min, &max, &time);
    assert(min == 75 && max == 150 && time == 3000);
    assert(ItemMagic_AddProperty(&item, "hit-skill", "36", 10, 5, &random)); // Fire Bolt
    assert(ItemMagic_AddProperty(&item, "hit-skill", "36", 0, 7, &random));
    assert(find(&item, ITEM_STAT_CAST_ON_HIT) == (10 * ITEM_CAST_CHANCE) + 5 && item.property_count == 5);
    assert(!ItemMagic_AddProperty(&item, "hit-skill", "98", 10, 5, &random)); // Auras need a hero who wants them
    DataTable_Destroy(&superior);
}

// Larzuk adds sockets to what has none and can have some
static void test_drill(void) {
    const ItemKind sword  = {.weapon = true, .max_sockets = 4};
    const ItemKind ring   = {.max_sockets = 0};
    uint32_t       random = 7;
    for (int i = 0; i < 200; i++) {
        HeroItem plain  = {.quality = ITEM_QUALITY_NORMAL};
        HeroItem magic  = {.quality = ITEM_QUALITY_MAGIC};
        HeroItem rare   = {.quality = ITEM_QUALITY_RARE};
        HeroItem broken = {.quality = ITEM_QUALITY_NORMAL, .grade = ITEM_GRADE_LOW};
        assert(ItemMagic_DrillSockets(&sword, &random, &plain) && plain.socket_count >= 1 && plain.socket_count <= 4);
        assert(!ItemMagic_DrillSockets(&sword, &random, &plain));
        assert(ItemMagic_DrillSockets(&sword, &random, &magic) && magic.socket_count >= 1 && magic.socket_count <= 2);
        assert(ItemMagic_DrillSockets(&sword, &random, &rare) && rare.socket_count == 1);
        assert(!ItemMagic_DrillSockets(&sword, &random, &broken));
        assert(!ItemMagic_DrillSockets(&ring, &random, &broken));
    }
}

int main(void) {
    DataTable        *types    = parse(type_text);
    DataTable        *prefixes = parse(prefix_text);
    DataTable        *suffixes = parse(suffix_text);
    DataTable        *words    = parse(word_text);
    const MagicTables tables   = {
        .types = types, .affixes = {prefixes, suffixes},
             .names = {words,    words   }
    };
    uint32_t random = 1;

    assert(ItemMagic_IsOfType(types, "dagg", "weap") && !ItemMagic_IsOfType(types, "weap", "dagg"));
    assert(!ItemMagic_IsOfType(types, "loop", "weap") && !ItemMagic_IsOfType(types, "", ""));

    int prefix_count = 0;
    int suffix_count = 0;
    for (int i = 0; i < 1000; i++) {
        HeroItem item = {.code = "dgr"};
        ItemMagic_Enchant(&tables, &dagger, 10, ITEM_QUALITY_MAGIC, &random, &item);
        assert(item.quality == ITEM_QUALITY_MAGIC && item.unidentified && item.property_count > 0);
        assert(strstr(item.title, "Dagger") != NULL);
        const int damage = find(&item, ITEM_STAT_DAMAGE_PERCENT);
        assert(damage == 0 || (damage >= 10 && damage <= 20)); // Better ones need a higher level
        assert(find(&item, ITEM_STAT_ATTACK) == 0 && find(&item, ITEM_STAT_DEXTERITY) != 9);
        assert(strstr(item.title, "Strange") == NULL);
        prefix_count += strncmp(item.title, "Dagger", 6) != 0;
        suffix_count += strstr(item.title, " of ") != NULL;
    }
    assert(prefix_count > 500 && prefix_count < 850 && suffix_count > 500 && suffix_count < 850);

    // Three groups are just enough for a rare one, and properties of the same kind are added up
    int rare_count = 0;
    for (int i = 0; i < 1000; i++) {
        HeroItem item = {.code = "dgr"};
        ItemMagic_Enchant(&tables, &dagger, 40, ITEM_QUALITY_RARE, &random, &item);
        if (item.quality == ITEM_QUALITY_RARE) {
            rare_count++;
            assert(strcmp(item.title, "Some Some") == 0);
            assert(find(&item, ITEM_STAT_STRENGTH) == 5 && find(&item, ITEM_STAT_WALK_SPEED) == 10);
            assert(find(&item, ITEM_STAT_DAMAGE_PERCENT) >= 10 && find(&item, ITEM_STAT_DEXTERITY) == 0);
            assert(item.property_count == 3);
        } else {
            assert(item.quality == ITEM_QUALITY_MAGIC);
        }
    }
    assert(rare_count > 500);

    // Nothing fits
    HeroItem plain = {.code = "cap"};
    ItemMagic_Enchant(&tables, &hat, 40, ITEM_QUALITY_RARE, &random, &plain);
    assert(plain.quality == ITEM_QUALITY_NORMAL && !plain.unidentified && plain.property_count == 0);

    // Somebody has these already
    const HeroItem worn = {
        .code = "dgr", .place = ITEM_PLACE_EQUIPMENT, .x = 4, .y = 1, .ethereal = true, .wear = 7, .maker = "Somebody"};
    HeroItem same = worn;
    assert(ItemMagic_Improve(&tables, &dagger, 40, ITEM_QUALITY_RARE, &random, &same));
    assert(same.quality == ITEM_QUALITY_RARE && same.property_count == 3 && same.place == worn.place);
    assert(same.x == 4 && same.y == 1 && same.ethereal && same.wear == 7 && strcmp(same.maker, "Somebody") == 0);
    same = (HeroItem){.code = "cap", .place = ITEM_PLACE_STASH, .x = 3, .grade = ITEM_GRADE_SUPERIOR};
    assert(!ItemMagic_Improve(&tables, &hat, 40, ITEM_QUALITY_RARE, &random, &same));
    assert(same.quality == ITEM_QUALITY_NORMAL && same.x == 3 && same.grade == ITEM_GRADE_SUPERIOR);

    // All codes can be found again
    for (int i = 0; i < ITEM_STAT_COUNT; i++) {
        assert(ItemStat_Find(ItemStat_GetCode((ItemStat)i)) == (ItemStat)i);
    }
    // Unique items, with a property that does not work yet
    DataTable  *uniques = parse(unique_text);
    DataTable  *sets    = parse(set_text);
    DataTable  *gems    = parse(gem_text);
    DataTable  *runes   = parse(rune_text);
    MagicTables all     = tables;
    all.uniques         = uniques;
    all.sets            = sets;
    all.gems            = gems;
    all.runewords       = runes;
    HeroItem needle     = {.code = "dgr"};
    ItemMagic_Enchant(&all, &dagger, 5, ITEM_QUALITY_UNIQUE, &random, &needle);
    assert(needle.quality == ITEM_QUALITY_UNIQUE && strcmp(needle.title, "Needle") == 0 && needle.required_level == 4);
    assert(find(&needle, ITEM_STAT_MIN_FIRE) == 3 && find(&needle, ITEM_STAT_MAX_FIRE) == 9);
    assert(find(&needle, ITEM_STAT_MISSING) == 1 && find(&needle, ITEM_STAT_STRENGTH) == 0);
    ItemMagic_Enchant(&all, &dagger, 4, ITEM_QUALITY_UNIQUE, &random, &needle);
    assert(needle.quality == ITEM_QUALITY_RARE || needle.quality == ITEM_QUALITY_MAGIC); // The level is too low

    // The parts of a set
    HeroItem tooth = {.code = "dgr"};
    HeroItem skin  = {.code = "cap"};
    HeroItem bonus;
    ItemMagic_Enchant(&all, &dagger, 5, ITEM_QUALITY_SET, &random, &tooth);
    ItemMagic_Enchant(&all, &hat, 5, ITEM_QUALITY_SET, &random, &skin);
    assert(strcmp(tooth.title, "Tooth") == 0 && tooth.required_level == 3 && skin.required_level == 2);
    assert(find(&tooth, ITEM_STAT_STRENGTH) == 2 && find(&tooth, ITEM_STAT_DEXTERITY) == 0);
    assert(strcmp(ItemMagic_GetSetName(&all, &skin), "Pair") == 0);
    ItemMagic_GetSetBonus(&all, (const HeroItem *const[]){&tooth, &tooth}, 2, &bonus);
    assert(bonus.property_count == 0); // The same part twice
    ItemMagic_GetSetBonus(&all, (const HeroItem *const[]){&tooth, &needle, &skin}, 3, &bonus);
    assert(find(&bonus, ITEM_STAT_DEXTERITY) == 7 && find(&bonus, ITEM_STAT_LIFE) == 30);

    // Sockets, and runes in the right and in the wrong order
    const ItemKind gem   = {.code = "gem", .socketable = true, .required_level = 6};
    const ItemKind rune1 = {.code = "r01", .socketable = true};
    const ItemKind rune2 = {.code = "r02", .socketable = true};
    const HeroItem loose = {0};
    HeroItem       right = {.code = "dgr", .socket_count = 2};
    HeroItem       wrong = right;
    HeroItem       cap   = {.code = "cap", .socket_count = 1};
    assert(ItemMagic_Insert(&all, &dagger, &right, &rune1, &loose) && right.title[0] == '\0');
    assert(ItemMagic_Insert(&all, &dagger, &right, &rune2, &loose) && strcmp(right.title, "Word") == 0);
    assert(find(&right, ITEM_STAT_LIFE) == 50 && find(&right, ITEM_STAT_STRENGTH) == 1);
    assert(!ItemMagic_Insert(&all, &dagger, &right, &gem, &loose)); // Full
    const HeroItem in_weapon = ItemMagic_PreviewGem(&all, &gem, SOCKET_USE_WEAPON);
    const HeroItem in_helmet = ItemMagic_PreviewGem(&all, &gem, SOCKET_USE_ARMOR);
    const HeroItem in_shield = ItemMagic_PreviewGem(&all, &gem, SOCKET_USE_SHIELD);
    assert(in_weapon.property_count == 1 && find(&in_weapon, ITEM_STAT_ATTACK) == 40);
    assert(in_helmet.property_count == 1 && find(&in_helmet, ITEM_STAT_STRENGTH) == 3);
    assert(in_shield.property_count == 0);
    assert(ItemMagic_Insert(&all, &dagger, &wrong, &rune2, &loose));
    assert(ItemMagic_Insert(&all, &dagger, &wrong, &rune1, &loose) && wrong.title[0] == '\0');
    assert(ItemMagic_Insert(&all, &hat, &cap, &gem, &loose) && find(&cap, ITEM_STAT_STRENGTH) == 3);
    assert(cap.required_level == 6 && !ItemMagic_Insert(&all, &hat, &cap, &hat, &loose));

    // Durability
    HeroItem strong = {
        .property_count = 2, .properties = {{ITEM_STAT_DURABILITY_PERCENT, 50, 0}, {ITEM_STAT_DURABILITY, 5, 0}}
    };
    assert(ItemMagic_GetMaxDurability(&dagger, &loose) == 20 && ItemMagic_GetMaxDurability(&dagger, &strong) == 35);
    strong.properties[0].stat = ITEM_STAT_INDESTRUCTIBLE;
    assert(ItemMagic_GetMaxDurability(&dagger, &strong) == 0);

    // Charges and skills, only of those that work
    HeroItem wand = {0};
    assert(ItemMagic_AddProperty(&wand, "charged", "36", 25, 3, &random) && wand.charges == 25 &&
           wand.charge_level == 3);
    assert(!ItemMagic_AddProperty(&wand, "charged", "99999", 25, 3, &random));
    assert(ItemMagic_AddProperty(&wand, "sor", "", 1, 1, &random));
    assert(wand.properties[0].stat == ITEM_STAT_CLASS_SKILLS && wand.properties[0].param == HERO_CLASS_SORCERESS);
    DataTable_Destroy(&runes);
    DataTable_Destroy(&gems);
    DataTable_Destroy(&sets);
    DataTable_Destroy(&uniques);

    char text[64];
    ItemProperty_Describe(&(ItemProperty){ITEM_STAT_LIFE_PER_LEVEL, 12, 0}, text, sizeof(text));
    assert(strcmp(text, "+1.5 to Life for each Level") == 0);
    ItemProperty_Describe(&(ItemProperty){ITEM_STAT_DEFENSE_PERCENT, 25, 0}, text, sizeof(text));
    assert(strcmp(text, "+25% Enhanced Defense") == 0);

    DataTable_Destroy(&words);
    DataTable_Destroy(&suffixes);
    DataTable_Destroy(&prefixes);
    test_form(types);
    DataTable_Destroy(&types);
    test_drill();
    return 0;
}
