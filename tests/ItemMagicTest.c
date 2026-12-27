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

static const ItemKind dagger = {.code = "dgr", .name = "Dagger", .type = "dagg", .slots = 1, .weapon = true};
static const ItemKind hat    = {.code = "cap", .name = "Cap", .type = "hat", .slots = 1};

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

    // All codes can be found again
    for (int i = 0; i < ITEM_STAT_COUNT; i++) {
        assert(ItemStat_Find(ItemStat_GetCode((ItemStat)i)) == (ItemStat)i);
    }
    char text[64];
    ItemProperty_Describe(&(ItemProperty){ITEM_STAT_DEFENSE_PERCENT, 25}, text, sizeof(text));
    assert(strcmp(text, "+25% Enhanced Defense") == 0);

    DataTable_Destroy(&words);
    DataTable_Destroy(&suffixes);
    DataTable_Destroy(&prefixes);
    DataTable_Destroy(&types);
    return 0;
}
