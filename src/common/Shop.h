#ifndef ABYSS_SHOP_H
#define ABYSS_SHOP_H

#include "Inventory.h"

#define SHOP_COLUMNS   10
#define SHOP_ROWS      10
#define SHOP_WARES_MAX 256
#define NO_WARE        (-1)

typedef enum ShopTab { SHOP_TAB_ARMOR, SHOP_TAB_WEAPONS, SHOP_TAB_MORE_WEAPONS, SHOP_TAB_MISC, SHOP_TAB_COUNT } ShopTab;

// How a trader calculates prices, in 1024ths of the value of an item
typedef struct ShopRates {
    int buy;     // What the hero gets
    int sell;    // What the hero pays
    int max_buy; // The trader never pays more than this
} ShopRates;

typedef struct ShopWare {
    const ItemKind *kind;
    int             quantity;
    ShopTab         tab;
    int             x;
    int             y;
    bool            endless; // Can be bought again and again
} ShopWare;

// Everything a trader sells. Start with an empty (zeroed) one and set the rates.
typedef struct Shop {
    ShopRates rates;
    int       gamble_level; // Of the hero, or zero if this is an honest shop
    ShopWare  wares[SHOP_WARES_MAX];
    int       count;
} Shop;

Trader Shop_FindTrader(const char *name); // Returns NO_TRADER for everybody else

bool Shop_CanGamble(Trader trader);
bool Shop_CanRepair(Trader trader);

// Adds as many items of this kind as the trader would have. Nothing far above the level of the hero is offered.
void Shop_Stock(Shop *shop, Trader trader, const ItemKind *kind, int hero_level, uint32_t *random);
bool Shop_Add(Shop *shop, const ItemKind *kind, int quantity, bool endless); // Returns false if there is no room
void Shop_Remove(Shop *shop, int index);                                     // Endless wares stay
int  Shop_FindAt(const Shop *shop, ShopTab tab, int x, int y);               // Returns the index of a ware or NO_WARE

// Fills an empty shop with things nobody knows anything about before they are paid. Items are picked by the caller.
void        Shop_StockGamble(Shop *shop, const ItemKind *const *kinds, int count, int hero_level, uint32_t *random);
ItemQuality Shop_RollGamble(uint32_t *random); // What such a thing turns out to be

int Shop_GetPrice(const Shop *shop, const ItemKind *kind, int quantity); // What the hero pays
int Shop_GetOffer(const Shop *shop, const ItemKind *kind, int quantity); // What the hero gets

#endif // ABYSS_SHOP_H
