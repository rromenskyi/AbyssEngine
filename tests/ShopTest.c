#undef NDEBUG
#include "../src/common/Shop.h"
#include <assert.h>

// Made up items, not those of the game
static const ItemKind potion = {
    .code = "aaa", .width = 1, .height = 1, .cost = 30, .always_in_stock = true, .stock_min = {8}, .stock_max = {16}};
static const ItemKind sword  = {.code      = "bbb",
                                .width     = 2,
                                .height    = 4,
                                .cost      = 1000,
                                .weapon    = true,
                                .level     = 3,
                                .stock_min = {2},
                                .stock_max = {4}};
static const ItemKind arrows = {.code = "ccc", .width = 1, .height = 3, .cost = 200, .stack_size = 100};
static const ItemKind mail   = {.code = "ddd", .width = 2, .height = 3, .cost = 90000, .armor = true};

int main(void) {
    static Shop shop = {
        .rates = {512, 1088, 5000}
    };
    uint32_t random = 1;
    assert(Shop_FindTrader("Akara") == TRADER_AKARA);
    assert(Shop_FindTrader("Rogue") == NO_TRADER && Shop_FindTrader(NULL) == NO_TRADER);

    // One endless ware instead of many
    Shop_Stock(&shop, TRADER_AKARA, &potion, 1, &random);
    assert(shop.count == 1 && Shop_FindAt(&shop, SHOP_TAB_MISC, 0, 0) == 0);
    Shop_Remove(&shop, 0);
    assert(shop.count == 1);

    // Not for low levels, and not from everybody
    Shop_Stock(&shop, TRADER_AKARA, &sword, -3, &random);
    Shop_Stock(&shop, TRADER_GHEED, &sword, 1, &random);
    assert(shop.count == 1);
    Shop_Stock(&shop, TRADER_AKARA, &sword, 1, &random);
    assert(shop.count >= 3 && shop.count <= 5);
    assert(Shop_FindAt(&shop, SHOP_TAB_WEAPONS, 1, 3) == 1 && Shop_FindAt(&shop, SHOP_TAB_WEAPONS, 2, 0) == 2);
    Shop_Remove(&shop, 1);
    assert(Shop_FindAt(&shop, SHOP_TAB_WEAPONS, 0, 0) == NO_WARE);
    Shop_Remove(&shop, NO_WARE);

    // Weapons have two tabs, and wares never overlap
    while (Shop_Add(&shop, &sword, 0, false)) {
    }
    assert(shop.count == 1 + (2 * 10));
    for (int i = 0; i < shop.count; i++) {
        const ShopWare *ware = &shop.wares[i];
        assert(Shop_FindAt(&shop, ware->tab, ware->x + ware->kind->width - 1, ware->y + ware->kind->height - 1) == i);
    }
    assert(Shop_Add(&shop, &mail, 0, false) && Shop_FindAt(&shop, SHOP_TAB_ARMOR, 0, 0) == shop.count - 1);

    // Prices
    assert(Shop_GetPrice(&shop, &sword, 0) == 1062 && Shop_GetOffer(&shop, &sword, 0) == 500);
    assert(Shop_GetOffer(&shop, &mail, 0) == 5000);
    assert(Shop_GetOffer(&shop, &arrows, 100) == 100 && Shop_GetOffer(&shop, &arrows, 50) == 50);
    assert(Shop_GetOffer(&shop, &arrows, 0) == 1);
    for (int i = 1; i <= 100; i++) {
        assert(Shop_GetOffer(&shop, &arrows, i) <= Shop_GetPrice(&shop, &arrows, i));
    }

    // Gambling costs more, the more so for better heroes, and rarely pays
    static Shop gamble = {
        .rates = {512, 1088, 5000}
    };
    const ItemKind *const kinds[] = {&sword, &mail};
    Shop_StockGamble(&gamble, kinds, 2, 10, &random);
    const int price = Shop_GetPrice(&gamble, &sword, 0);
    assert(gamble.count > 0 && price > Shop_GetPrice(&shop, &sword, 0));
    gamble.gamble_level = 20;
    assert(Shop_GetPrice(&gamble, &sword, 0) > price);
    int counts[ITEM_QUALITY_COUNT] = {0};
    for (int i = 0; i < 100000; i++) {
        counts[Shop_RollGamble(&random)]++;
    }
    assert(counts[ITEM_QUALITY_NORMAL] == 0 && counts[ITEM_QUALITY_MAGIC] > counts[ITEM_QUALITY_RARE]);
    assert(counts[ITEM_QUALITY_RARE] > counts[ITEM_QUALITY_SET] && counts[ITEM_QUALITY_UNIQUE] > 0);
    return 0;
}
