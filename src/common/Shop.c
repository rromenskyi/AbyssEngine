#include "Shop.h"
#include "Combat.h"
#include <string.h>

#define RATE_ONE 1024
// Gambling is far more expensive than the plain item, how much is our own choice
#define GAMBLE_WARES       14
#define GAMBLE_FACTOR      3
#define GAMBLE_LEVEL_PRICE 400 // For each level of the hero
#define GAMBLE_ROLLS       1000
#define GAMBLE_UNIQUE      3 // Out of all rolls
#define GAMBLE_SET         6
#define GAMBLE_RARE        100

#define LEVEL_AHEAD 5 // Our own choice, the files do not tell when better items are offered

Trader Shop_FindTrader(const char *name) {
    static const char *const names[TRADER_COUNT] = {
        [TRADER_AKARA] = "Akara",     [TRADER_GHEED] = "Gheed",       [TRADER_CHARSI] = "Charsi",
        [TRADER_FARA] = "Fara",       [TRADER_LYSANDER] = "Lysander", [TRADER_DROGNAN] = "Drognan",
        [TRADER_ELZIX] = "Elzix",     [TRADER_HRATLI] = "Hratli",     [TRADER_ORMUS] = "Ormus",
        [TRADER_ALKOR] = "Alkor",     [TRADER_ASHEARA] = "Asheara",   [TRADER_HALBU] = "Halbu",
        [TRADER_JAMELLA] = "Jamella", [TRADER_LARZUK] = "Larzuk",     [TRADER_MALAH] = "Malah",
        [TRADER_ANYA] = "Anya"};
    for (int i = 0; name != NULL && i < TRADER_COUNT; i++) {
        if (strcmp(name, names[i]) == 0) {
            return (Trader)i;
        }
    }
    return NO_TRADER;
}

static bool Shop__IsFree(const Shop *shop, const ItemKind *kind, ShopTab tab, int x, int y) {
    for (int i = 0; i < shop->count; i++) {
        const ShopWare *ware = &shop->wares[i];
        if (ware->tab == tab && x < ware->x + ware->kind->width && ware->x < x + kind->width &&
            y < ware->y + ware->kind->height && ware->y < y + kind->height) {
            return false;
        }
    }
    return true;
}

static bool Shop__AddToTab(Shop *shop, const ItemKind *kind, int quantity, bool endless, ShopTab tab) {
    for (int y = 0; y <= SHOP_ROWS - kind->height; y++) {
        for (int x = 0; x <= SHOP_COLUMNS - kind->width; x++) {
            if (Shop__IsFree(shop, kind, tab, x, y)) {
                shop->wares[shop->count++] = (ShopWare){kind, quantity, tab, x, y, endless};
                return true;
            }
        }
    }
    return false;
}

bool Shop_Add(Shop *shop, const ItemKind *kind, int quantity, bool endless) {
    if (shop->count >= SHOP_WARES_MAX) {
        return false;
    }
    if (kind->weapon) {
        return Shop__AddToTab(shop, kind, quantity, endless, SHOP_TAB_WEAPONS) ||
               Shop__AddToTab(shop, kind, quantity, endless, SHOP_TAB_MORE_WEAPONS);
    }
    return Shop__AddToTab(shop, kind, quantity, endless, kind->armor ? SHOP_TAB_ARMOR : SHOP_TAB_MISC);
}

bool Shop_CanGamble(Trader trader) {
    return trader == TRADER_GHEED || trader == TRADER_ELZIX || trader == TRADER_ALKOR || trader == TRADER_JAMELLA ||
           trader == TRADER_ANYA;
}

bool Shop_CanRepair(Trader trader) {
    return trader == TRADER_CHARSI || trader == TRADER_FARA || trader == TRADER_HRATLI || trader == TRADER_HALBU ||
           trader == TRADER_LARZUK;
}

void Shop_Stock(Shop *shop, Trader trader, const ItemKind *kind, int hero_level, uint32_t *random) {
    const int min = kind->stock_min[trader];
    const int max = kind->stock_max[trader];
    if (max <= 0 || kind->level > hero_level + LEVEL_AHEAD) {
        return;
    }
    if (kind->always_in_stock) {
        Shop_Add(shop, kind, kind->stack_size, true);
        return;
    }
    const int count = min >= max ? max : min + (int)Combat_Random(random, (uint32_t)(max - min) + 1);
    for (int i = 0; i < count; i++) {
        if (!Shop_Add(shop, kind, kind->stack_size, false)) {
            return;
        }
    }
}

void Shop_Remove(Shop *shop, int index) {
    if (index < 0 || index >= shop->count || shop->wares[index].endless) {
        return;
    }
    shop->count--;
    for (int i = index; i < shop->count; i++) {
        shop->wares[i] = shop->wares[i + 1];
    }
}

int Shop_FindAt(const Shop *shop, ShopTab tab, int x, int y) {
    for (int i = 0; i < shop->count; i++) {
        const ShopWare *ware = &shop->wares[i];
        if (ware->tab == tab && x >= ware->x && x < ware->x + ware->kind->width && y >= ware->y &&
            y < ware->y + ware->kind->height) {
            return i;
        }
    }
    return NO_WARE;
}

// The value in the files is taken for a new stack, a part of it is worth less
static int64_t Shop__GetValue(const ItemKind *kind, int quantity, int rate) {
    int64_t result = (int64_t)kind->cost * rate / RATE_ONE;
    if (kind->stack_size > 0) {
        result = result * (quantity > 0 ? quantity : 0) / kind->stack_size;
    }
    return result < 1 ? 1 : (result > INT32_MAX ? INT32_MAX : result);
}

void Shop_StockGamble(Shop *shop, const ItemKind *const *kinds, int count, int hero_level, uint32_t *random) {
    shop->gamble_level = hero_level > 1 ? hero_level : 1;
    for (int i = 0; count > 0 && i < GAMBLE_WARES; i++) {
        Shop_Add(shop, kinds[Combat_Random(random, (uint32_t)count)], 0, false);
    }
}

ItemQuality Shop_RollGamble(uint32_t *random) {
    const int roll = (int)Combat_Random(random, GAMBLE_ROLLS);
    if (roll < GAMBLE_UNIQUE) {
        return ITEM_QUALITY_UNIQUE;
    }
    if (roll < GAMBLE_UNIQUE + GAMBLE_SET) {
        return ITEM_QUALITY_SET;
    }
    return roll < GAMBLE_UNIQUE + GAMBLE_SET + GAMBLE_RARE ? ITEM_QUALITY_RARE : ITEM_QUALITY_MAGIC;
}

int Shop_GetPrice(const Shop *shop, const ItemKind *kind, int quantity) {
    if (shop->gamble_level > 0) {
        const int64_t price =
            ((int64_t)kind->cost * GAMBLE_FACTOR) + ((int64_t)shop->gamble_level * GAMBLE_LEVEL_PRICE);
        return (int)(price > INT32_MAX ? INT32_MAX : price);
    }
    return (int)Shop__GetValue(kind, quantity, shop->rates.sell);
}

int Shop_GetOffer(const Shop *shop, const ItemKind *kind, int quantity) {
    const int64_t value = Shop__GetValue(kind, quantity, shop->rates.buy);
    return (int)(value > shop->rates.max_buy ? shop->rates.max_buy : value);
}
