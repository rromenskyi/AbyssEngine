#undef NDEBUG
#include "../src/common/Treasure.h"
#include <assert.h>
#include <string.h>

// Made up classes, not those of the game
static const char table_text[] = "Treasure Class\tPicks\tNoDrop\tItem1\tProb1\tItem2\tProb2\n"
                                 "Coins\t1\t0\t\"gld,mul=512\"\t1\t\t\n"
                                 "Half\t1\t50\taaa\t25\tCoins\t25\n"
                                 "Fixed\t-3\t100\taaa\t2\tbbb\t1\n"
                                 "Loop\t2\t0\tLoop\t1\t\t\n"
                                 "Many\t100\t0\taaa\t1\t\t\n"
                                 "Empty\t1\t0\t\t\t\t\n";

int main(void) {
    DataTable   *table  = DataTable_Parse(table_text, sizeof(table_text) - 1);
    uint32_t     random = 1;
    TreasureDrop drops[TREASURE_DROPS_MAX];
    assert(table != NULL);

    // Options are not part of the code
    assert(Treasure_Roll(table, "Coins", &random, drops) == 1);
    assert(strcmp(drops[0].code, "gld") == 0 && drops[0].multiplier == 512);

    // Chances, also those of nested classes
    int nothing = 0;
    int items   = 0;
    int coins   = 0;
    for (int i = 0; i < 10000; i++) {
        if (Treasure_Roll(table, "Half", &random, drops) == 0) {
            nothing++;
        } else if (strcmp(drops[0].code, "aaa") == 0) {
            assert(drops[0].multiplier == 256);
            items++;
        } else {
            coins++;
        }
    }
    assert(nothing > 4500 && nothing < 5500);
    assert(items > 2100 && items < 2900);
    assert(coins > 2100 && coins < 2900);

    // A negative number of picks gives every entry as often as it says
    assert(Treasure_Roll(table, "Fixed", &random, drops) == 3);
    assert(strcmp(drops[0].code, "aaa") == 0 && strcmp(drops[1].code, "aaa") == 0 && strcmp(drops[2].code, "bbb") == 0);

    // Broken and unknown classes
    assert(Treasure_Roll(table, "Loop", &random, drops) == 0);
    assert(Treasure_Roll(table, "Many", &random, drops) == TREASURE_DROPS_MAX);
    assert(Treasure_Roll(table, "Empty", &random, drops) == 0);
    assert(Treasure_Roll(table, "Missing", &random, drops) == 0);
    assert(Treasure_Roll(table, "", &random, drops) == 0);

    for (int i = 0; i < 1000; i++) {
        const int gold = Treasure_RollGold(2, 256, &random);
        assert(gold >= 9 && gold <= 27);
        assert(Treasure_RollGold(0, 1, &random) == 1);
        assert(Treasure_RollGold(20, 256, &random) > gold);
    }

    // Better monsters and magic find help
    int counts[3][ITEM_QUALITY_COUNT] = {{0}};
    for (int i = 0; i < 30000; i++) {
        counts[0][Treasure_RollQuality(1, 0, &random)]++;
        counts[1][Treasure_RollQuality(40, 0, &random)]++;
        counts[2][Treasure_RollQuality(1, 100, &random)]++;
    }
    assert(counts[0][ITEM_QUALITY_NORMAL] > 20000 && counts[0][ITEM_QUALITY_RARE] > 200);
    assert(counts[0][ITEM_QUALITY_UNIQUE] > 50 && counts[0][ITEM_QUALITY_SET] > 50);
    assert(counts[0][ITEM_QUALITY_MAGIC] > counts[0][ITEM_QUALITY_RARE] * 5);
    for (int i = 1; i < 3; i++) {
        assert(counts[i][ITEM_QUALITY_MAGIC] > counts[0][ITEM_QUALITY_MAGIC] * 3 / 2);
        assert(counts[i][ITEM_QUALITY_RARE] > counts[0][ITEM_QUALITY_RARE] * 3 / 2);
    }
    DataTable_Destroy(&table);
    return 0;
}
