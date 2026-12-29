#undef NDEBUG
#include "../src/common/Inventory.h"
#include <assert.h>
#include <string.h>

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

static const ItemKind bow = {.code       = "sbw",
                             .width      = 1,
                             .height     = 3,
                             .slots      = ARMS,
                             .weapon     = true,
                             .two_handed = true,
                             .ammunition = "bowq",
                             .hero_class = HERO_CLASS_AMAZON};
static const ItemKind cap = {
    .code = "cap", .width = 2, .height = 2, .slots = 1U << EQUIPMENT_SLOT_HEAD, .hero_class = HERO_CLASS_COUNT};
static const ItemKind druid_cap = {
    .code = "dr1", .width = 2, .height = 2, .slots = 1U << EQUIPMENT_SLOT_HEAD, .hero_class = HERO_CLASS_DRUID};

// Hirelings only take what they can use
static void check_hireling(void) {
    static Inventory inventory;
    assert(Inventory_Hold(&inventory, &bow, &(HeroItem){0}));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_HIRELING, EQUIPMENT_SLOT_LEFT_ARM, 0));
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_HIRELING, EQUIPMENT_SLOT_RIGHT_ARM, 0));
    assert(Inventory_GetLauncher(&inventory) == NULL); // It is not in the hands of the hero
    assert(Inventory_Hold(&inventory, &sword, &(HeroItem){0}));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_HIRELING, EQUIPMENT_SLOT_RIGHT_ARM, 0));
    Inventory_Remove(&inventory, Inventory_FindHeld(&inventory));
    assert(Inventory_Hold(&inventory, &druid_cap, &(HeroItem){0}));
    assert(!Inventory_PutDown(&inventory, ITEM_PLACE_HIRELING, EQUIPMENT_SLOT_HEAD, 0));
    Inventory_Remove(&inventory, Inventory_FindHeld(&inventory));
    assert(Inventory_Hold(&inventory, &cap, &(HeroItem){0}));
    assert(Inventory_PutDown(&inventory, ITEM_PLACE_HIRELING, EQUIPMENT_SLOT_HEAD, 0));
    assert(Inventory_FindAt(&inventory, ITEM_PLACE_HIRELING, EQUIPMENT_SLOT_HEAD, 0) == 1);
}

int main(void) {
    static Inventory inventory;
    check_hireling();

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

    // Putting something on replaces what is in the way
    static Inventory worn;
    add(&worn, &sword, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0);
    assert(Inventory_Equip(&worn, add(&worn, &shield, ITEM_PLACE_BACKPACK, 0, 0)));
    assert(Inventory_FindAt(&worn, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0) != NO_ITEM);
    assert(!Inventory_Equip(&worn, 0));
    assert(Inventory_Equip(&worn, add(&worn, &staff, ITEM_PLACE_BACKPACK, 5, 0)));
    assert(worn.count == 3);
    assert(worn.items[Inventory_FindAt(&worn, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0)].kind == &staff);
    assert(Inventory_FindAt(&worn, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0) == NO_ITEM);
    assert(!Inventory_Equip(&worn, add(&worn, &potion, ITEM_PLACE_BACKPACK, 9, 3)));

    // Nothing changes without room for the old items
    static Inventory packed;
    add(&packed, &sword, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0);
    add(&packed, &shield, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0);
    const int next = add(&packed, &staff, ITEM_PLACE_BACKPACK, 0, 0);
    for (int i = 0; i < BACKPACK_COLUMNS * BACKPACK_ROWS; i++) {
        if (Inventory_FindAt(&packed, ITEM_PLACE_BACKPACK, i % BACKPACK_COLUMNS, i / BACKPACK_COLUMNS) == NO_ITEM) {
            add(&packed, &potion, ITEM_PLACE_BACKPACK, i % BACKPACK_COLUMNS, i / BACKPACK_COLUMNS);
        }
    }
    const int count = packed.count;
    assert(!Inventory_Equip(&packed, next));
    assert(packed.count == count && packed.items[next].saved.place == ITEM_PLACE_BACKPACK);

    // Scrolls go into their book until it is full, stacks are joined
    static const ItemKind scroll = {.code = "tsc", .width = 1, .height = 1, .beltable = true};
    static const ItemKind book   = {.code = "tbk", .width = 1, .height = 2, .stack_size = 5, .max_stack = 20};
    static const ItemKind keys   = {.code = "key", .width = 1, .height = 1, .stack_size = 6, .max_stack = 12};
    static Inventory      stacks;
    add(&stacks, &book, ITEM_PLACE_BACKPACK, 0, 0);
    stacks.items[0].saved.quantity = 19;
    assert(Inventory_PickUp(&stacks, add(&stacks, &scroll, ITEM_PLACE_BACKPACK, 1, 0)));
    assert(Inventory_PutDown(&stacks, ITEM_PLACE_BACKPACK, 0, 1));
    assert(stacks.count == 1 && stacks.items[0].saved.quantity == 20);
    assert(Inventory_PickUp(&stacks, add(&stacks, &scroll, ITEM_PLACE_BACKPACK, 1, 0)));
    assert(Inventory_PutDown(&stacks, ITEM_PLACE_BACKPACK, 0, 0)); // Swapped
    assert(stacks.count == 2 && stacks.items[Inventory_FindHeld(&stacks)].kind == &book);

    static Inventory ring;
    ring.items[add(&ring, &keys, ITEM_PLACE_BACKPACK, 0, 0)].saved.quantity = 10;
    ring.items[add(&ring, &keys, ITEM_PLACE_BACKPACK, 1, 0)].saved.quantity = 6;
    assert(Inventory_PickUp(&ring, 1));
    assert(Inventory_PutDown(&ring, ITEM_PLACE_BACKPACK, 0, 0));
    assert(ring.items[0].saved.quantity == 12 && ring.items[Inventory_FindHeld(&ring)].saved.quantity == 4);

    // Bows only go with arrows, crossbows with bolts
    static const ItemKind bow    = {.code       = "sbw",
                                    .type       = "bow",
                                    .width      = 2,
                                    .height     = 3,
                                    .slots      = ARMS,
                                    .weapon     = true,
                                    .two_handed = true,
                                    .ammunition = "bowq"};
    static const ItemKind arrows = {
        .code = "aqv", .type = "bowq", .width = 1, .height = 3, .slots = ARMS, .quiver = true, .max_stack = 350};
    static const ItemKind bolts = {
        .code = "cqv", .type = "xboq", .width = 1, .height = 3, .slots = ARMS, .quiver = true, .max_stack = 250};
    static Inventory archer;
    assert(Inventory_GetLauncher(&archer) == NULL && !Inventory_UseAmmunition(&archer));
    add(&archer, &bow, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0);
    archer.items[add(&archer, &bolts, ITEM_PLACE_BACKPACK, 0, 0)].saved.quantity = 9;
    assert(Inventory_GetLauncher(&archer) == &bow && !Inventory_Reload(&archer));
    assert(archer.count == 2);

    // The next quiver comes from the backpack, never from the stash
    archer.items[add(&archer, &arrows, ITEM_PLACE_BACKPACK, 1, 0)].saved.quantity = 2;
    archer.items[add(&archer, &arrows, ITEM_PLACE_BACKPACK, 2, 0)].saved.quantity = 1;
    archer.items[add(&archer, &arrows, ITEM_PLACE_STASH, 0, 0)].saved.quantity    = 5;
    assert(Inventory_Reload(&archer));
    assert(Inventory_FindAt(&archer, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0) != NO_ITEM);
    for (int i = 0; i < 3; i++) {
        assert(Inventory_UseAmmunition(&archer));
    }
    assert(!Inventory_UseAmmunition(&archer));
    assert(archer.count == 3); // The bow, the bolts and what is in the stash

    // What does not fit anywhere can be held and exchanged for something else
    static const ItemKind plate = {.code = "aar", .type = "tors", .width = 2, .height = 3};
    static Inventory      laden;
    HeroItem              heavy = {.quantity = 0};
    while (Inventory_Carry(&laden, &plate, &heavy)) {
    }
    const int before = laden.count;
    assert(before > 0 && Inventory_Hold(&laden, &plate, &heavy) && laden.count == before + 1);
    assert(!Inventory_Hold(&laden, &plate, &heavy) && laden.count == before + 1);
    const int in_hand = Inventory_FindHeld(&laden);
    assert(Inventory_PutDown(&laden, ITEM_PLACE_BACKPACK, 0, 0));
    assert(laden.items[in_hand].saved.place == ITEM_PLACE_BACKPACK && Inventory_FindHeld(&laden) != NO_ITEM);

    // A scroll finds its book at each of its cells, but not a book for other scrolls
    static const ItemKind tome      = {.code = "tbk", .width = 1, .height = 2, .max_stack = 20};
    static const ItemKind parchment = {.code = "tsc", .width = 1, .height = 1};
    static const ItemKind riddle    = {.code = "isc", .width = 1, .height = 1};
    static Inventory      shelf;
    const int             tome_index = add(&shelf, &tome, ITEM_PLACE_BACKPACK, 3, 1);
    assert(Inventory_FindReceiver(&shelf, ITEM_PLACE_BACKPACK, 3, 1) == NO_ITEM);
    add(&shelf, &parchment, ITEM_PLACE_HAND, 0, 0);
    assert(Inventory_FindReceiver(&shelf, ITEM_PLACE_BACKPACK, 3, 1) == tome_index);
    assert(Inventory_FindReceiver(&shelf, ITEM_PLACE_BACKPACK, 3, 2) == tome_index);
    assert(Inventory_FindReceiver(&shelf, ITEM_PLACE_BACKPACK, 4, 1) == NO_ITEM && shelf.count == 2);
    Inventory_Remove(&shelf, Inventory_FindHeld(&shelf));
    add(&shelf, &riddle, ITEM_PLACE_HAND, 0, 0);
    assert(Inventory_FindReceiver(&shelf, ITEM_PLACE_BACKPACK, 3, 1) == NO_ITEM);

    // Weapons that are thrown come from the hand, the next ones from the backpack
    static const ItemKind potion = {
        .code = "opl", .type = "tpot", .width = 1, .height = 1, .slots = ARMS, .weapon = true, .missile = 46};
    static Inventory thrower;
    assert(Inventory_FindThrown(&thrower) == NO_ITEM);
    Inventory_Throw(&thrower);
    thrower.items[add(&thrower, &potion, ITEM_PLACE_BACKPACK, 0, 0)].saved.quantity = 1;
    assert(Inventory_FindThrown(&thrower) == NO_ITEM);
    thrower.items[add(&thrower, &potion, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0)].saved.quantity = 2;
    Inventory_Throw(&thrower);
    assert(thrower.items[Inventory_FindThrown(&thrower)].saved.quantity == 1 && thrower.count == 2);
    Inventory_Throw(&thrower);
    assert(Inventory_FindThrown(&thrower) != NO_ITEM && thrower.count == 1);
    Inventory_Throw(&thrower);
    assert(Inventory_FindThrown(&thrower) == NO_ITEM && thrower.count == 0);

    // Other weapons do not keep the quiver
    static Inventory hunter;
    add(&hunter, &bow, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0);
    add(&hunter, &arrows, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0);
    assert(hunter.items[1].saved.place == ITEM_PLACE_EQUIPMENT);
    assert(Inventory_Equip(&hunter, add(&hunter, &sword, ITEM_PLACE_BACKPACK, 0, 0)));
    assert(hunter.count == 3 && Inventory_GetLauncher(&hunter) == NULL);
    assert(Inventory_FindAt(&hunter, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0) == NO_ITEM ||
           Inventory_FindAt(&hunter, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0) == NO_ITEM);

    // The other weapon and shield
    static Inventory      swapped;
    static const ItemKind cap = {.code = "cap", .width = 2, .height = 2, .slots = 1U << EQUIPMENT_SLOT_HEAD};
    add(&swapped, &staff, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0);
    add(&swapped, &cap, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_HEAD, 0);
    Inventory_SwapSets(&swapped);
    assert(swapped.items[0].saved.place == ITEM_PLACE_SECOND_SET);
    assert(swapped.items[1].saved.place == ITEM_PLACE_EQUIPMENT); // Everybody has only one head
    assert(Inventory_Equip(&swapped, add(&swapped, &sword, ITEM_PLACE_BACKPACK, 0, 0)) && swapped.count == 3);
    assert(Inventory_Equip(&swapped, add(&swapped, &shield, ITEM_PLACE_BACKPACK, 0, 0)) && swapped.count == 4);
    Inventory_SwapSets(&swapped);
    const int back = Inventory_FindAt(&swapped, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_RIGHT_ARM, 0);
    assert(back != NO_ITEM && swapped.items[back].kind == &staff);
    assert(Inventory_FindAt(&swapped, ITEM_PLACE_EQUIPMENT, EQUIPMENT_SLOT_LEFT_ARM, 0) == NO_ITEM);
    assert(Inventory_FindAt(&swapped, ITEM_PLACE_SECOND_SET, EQUIPMENT_SLOT_LEFT_ARM, 0) != NO_ITEM);

    // Scrolls that are found go into a book of their kind in the backpack, until all are full
    static const ItemKind town_book    = {.code = "tbk", .width = 1, .height = 2, .max_stack = 20};
    static const ItemKind town_scroll  = {.code = "tsc", .width = 1, .height = 1};
    static const ItemKind other_scroll = {.code = "isc", .width = 1, .height = 1};
    static Inventory      reader;
    const int             far_book = add(&reader, &town_book, ITEM_PLACE_STASH, 0, 0);
    assert(!Inventory_AddToBook(&reader, &town_scroll)); // Too far away
    const int near_book                    = add(&reader, &town_book, ITEM_PLACE_BACKPACK, 0, 0);
    reader.items[near_book].saved.quantity = 19;
    assert(!Inventory_AddToBook(&reader, &other_scroll) && !Inventory_AddToBook(&reader, &town_book));
    assert(Inventory_AddToBook(&reader, &town_scroll) && reader.items[near_book].saved.quantity == 20);
    assert(!Inventory_AddToBook(&reader, &town_scroll) && reader.items[far_book].saved.quantity < 20);
    assert(reader.count == 2);

    // Every magic item of a kind with several images has one of them, and always the same
    static const ItemKind charm = {
        .image = "plain", .variants = {"one", "two", "three"},
             .variant_count = 3
    };
    HeroItem token = {.quality = ITEM_QUALITY_NORMAL, .property_count = 1};
    int      seen  = 0;
    assert(strcmp(Inventory_GetImage(&charm, &token), "plain") == 0);
    token.quality = ITEM_QUALITY_MAGIC;
    for (int i = 0; i < 50; i++) {
        token.properties[0].value = i;
        const char *image         = Inventory_GetImage(&charm, &token);
        assert(image == Inventory_GetImage(&charm, &token) && strcmp(image, "plain") != 0);
        for (int k = 0; k < 3; k++) {
            seen |= strcmp(image, charm.variants[k]) == 0 ? 1 << k : 0;
        }
    }
    assert(seen == 7);
    return 0;
}
