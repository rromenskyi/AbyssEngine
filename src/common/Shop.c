#include "Shop.h"
#include "Combat.h"
#include <string.h>

#define RATE_ONE    1024
#define LEVEL_AHEAD 5 // Our own choice, the files do not tell when better items are offered

Trader Shop_FindTrader(const char *name) {
    static const char *const names[TRADER_COUNT] = {
        [TRADER_AKARA] = "Akara", [TRADER_GHEED] = "Gheed", [TRADER_CHARSI] = "Charsi"};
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

int Shop_GetPrice(const Shop *shop, const ItemKind *kind, int quantity) {
    return (int)Shop__GetValue(kind, quantity, shop->rates.sell);
}

int Shop_GetOffer(const Shop *shop, const ItemKind *kind, int quantity) {
    const int64_t value = Shop__GetValue(kind, quantity, shop->rates.buy);
    return (int)(value > shop->rates.max_buy ? shop->rates.max_buy : value);
}
