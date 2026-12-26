#undef NDEBUG
#include "../src/common/Inventory.h"
#include <assert.h>

#define ARMS ((1U << EQUIPMENT_SLOT_RIGHT_ARM) | (1U << EQUIPMENT_SLOT_LEFT_ARM))

static const ItemKind potion = {.code = "hp1", .width = 1, .height = 1, .beltable = true, .prefers_belt = true};
static const ItemKind sword  = {.code = "ssd", .width = 1, .height = 3, .slots = ARMS, .weapon = true};
static const ItemKind staff  = {
     .code = "sst", .width = 1, .height = 3, .slots = ARMS, .weapon = true, .two_handed = true};
static const ItemKind shield = {.code = "buc", .width = 2, .height = 2, .slots = ARMS};

static int add(Inventory *inventory, const ItemKind *kind, ItemPlace place, int x, int y) {
    const HeroItem item = {.place = place, .x = x, .y = y};
    assert(Inventory_Add(inventory, kind, &item));
    return inventory->count - 1;
}

int main(void) {
    static Inventory inventory;

    // Potions go to the belt first, then to the backpack
    for (int i = 0; i < BELT_COLUMNS + 1; i++) {
        add(&inventory, &potion, ITEM_PLACE_BACKPACK, -1, 0);
    }
    assert(Inventory_FindAt(&inventory, ITEM_PLACE_BELT, 3, 0) == 3);
    assert(Inventory_FindAt(&inventory, ITEM_PLACE_BACKPACK, 0, 0) == 4);

    // Large items cover several cells
    const int buckler = add(&inventory, &shield, ITEM_PLACE_BACKPACK, 1, 0);
    assert(Inventory_FindAt(&inventory, ITEM_PLACE_BACKPACK, 2, 1) == buckler);
    assert(Inventory_FindAt(&inventory, ITEM_PLACE_BACKPACK, 3, 0) == NO_ITEM);

    // Only one item fits into the hand, and it stays there if it cannot be put down
    assert(!Inventory_PickUp(&inventory, NO_ITEM));
    assert(Inventory_PickUp(&inventory, buckler));
    assert(!Inventory_PickUp(&inventory, 0));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_BACKPACK, BACKPACK_COLUMNS - 1, 0));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_BACKPACK, 0, -1));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_BELT, 0, 0));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_HEAD, 0));
    assert(Inventory_FindHeld(&inventory) == buckler);

    // A single item in the way is swapped
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_BACKPACK, 0, 0));
    assert(Inventory_FindHeld(&inventory) == 4);
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_BACKPACK, 0, 2));
    const int second = add(&inventory, &potion, ITEM_PLACE_BACKPACK, 1, 2);
    assert(Inventory_PickUp(&inventory, buckler));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_BACKPACK, 0, 2)); // Two items
    assert(Inventory_FindAt(&inventory, ITEM_PLACE_BACKPACK, 1, 2) == second);

    // A shield goes along with a sword, but not with a staff
    const int blade = add(&inventory, &sword, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0);
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0));
    assert(Inventory_FindHeld(&inventory) == NO_ITEM);
    const int pole = add(&inventory, &staff, ITEM_PLACE_STASH, 0, 0);
    assert(Inventory_PickUp(&inventory, pole));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0));
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_STASH, 5, 5));
    assert(Inventory_PickUp(&inventory, buckler));
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_STASH, 0, 0));
    assert(Inventory_PickUp(&inventory, pole));
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0));
    assert(Inventory_FindHeld(&inventory) == blade); // Both arms are needed

    // Nothing is added if there is no room
    static Inventory full;
    const HeroItem   item = {.place = ITEM_PLACE_BACKPACK};
    while (Inventory_Add(&full, &potion, &item)) {
    }
    assert(full.count == BELT_COLUMNS + (BACKPACK_COLUMNS * BACKPACK_ROWS) + (STASH_COLUMNS * STASH_ROWS));

    // What is picked up never goes to the stash
    static Inventory carried;
    const HeroItem   found = {.place = ITEM_PLACE_STASH};
    while (Inventory_Carry(&carried, &potion, &found)) {
    }
    assert(carried.count == BELT_COLUMNS + (BACKPACK_COLUMNS * BACKPACK_ROWS));
    assert(Inventory_FindAt(&carried, ITEM_PLACE_STASH, 0, 0) == NO_ITEM);
    return 0;
}
