#undef NDEBUG
#include "../src/common/HeroLook.h"
#include <assert.h>
#include <string.h>

static void equip(Inventory *inventory, const ItemKind *kind, ItemPlace place) {
    inventory->items[inventory->count].kind          = kind;
    inventory->items[inventory->count++].saved.place = place;
}

int main(void) {
    static const ItemKind helm  = {.look = "cap", .component = BODY_PART_HEAD};
    static const ItemKind armor = {
        .look = "plt", .component = BODY_PART_TORSO, .armor_weights = {0, 1, 2, 9, -1, 1}
    };
    static const ItemKind staff = {
        .look = "bst", .component = BODY_PART_RIGHT_HAND, .weapon = true, .weapon_class = "stf"};
    static const ItemKind shield = {.look = "buc", .component = BODY_PART_SHIELD};
    static const ItemKind ring   = {.look = "rin", .component = 16};

    static Inventory inventory;
    const HeroLook   naked = HeroLook_Create(&inventory);
    assert(strcmp(naked.weapon_class, "hth") == 0);
    assert(strcmp(naked.parts[BODY_PART_HEAD], "lit") == 0);

    // Only what is worn can be seen, and rings are too small
    equip(&inventory, &helm, ITEM_PLACE_BACKPACK);
    equip(&inventory, &ring, ITEM_PLACE_EQUIPMENT);
    HeroLook look = HeroLook_Create(&inventory);
    assert(memcmp(&look, &naked, sizeof(look)) == 0);

    equip(&inventory, &helm, ITEM_PLACE_EQUIPMENT);
    equip(&inventory, &armor, ITEM_PLACE_EQUIPMENT);
    equip(&inventory, &staff, ITEM_PLACE_EQUIPMENT);
    equip(&inventory, &shield, ITEM_PLACE_EQUIPMENT);
    look = HeroLook_Create(&inventory);
    assert(strcmp(look.weapon_class, "stf") == 0);
    assert(strcmp(look.parts[BODY_PART_HEAD], "cap") == 0);
    assert(strcmp(look.parts[BODY_PART_RIGHT_HAND], "bst") == 0);
    assert(strcmp(look.parts[BODY_PART_SHIELD], "buc") == 0);
    assert(strcmp(look.parts[BODY_PART_RIGHT_ARM], "lit") == 0);
    assert(strcmp(look.parts[BODY_PART_LEFT_ARM], "med") == 0);
    assert(strcmp(look.parts[BODY_PART_TORSO], "hvy") == 0);
    assert(strcmp(look.parts[BODY_PART_LEGS], "hvy") == 0); // Invalid weights are limited
    assert(strcmp(look.parts[BODY_PART_RIGHT_SHOULDER], "lit") == 0);

    // Hirelings have fewer images
    look = HeroLook_CreateHireling(HIRELING_KIND_FIRE, NULL, 0);
    assert(strcmp(look.weapon_class, "hth") == 0);
    assert(strcmp(look.parts[BODY_PART_HEAD], "lit") == 0 && strcmp(look.parts[BODY_PART_TORSO], "lit") == 0);
    assert(strcmp(look.parts[BODY_PART_LEFT_HAND], "sbw") == 0);
    static const ItemKind long_bow = {
        .look = "lbb", .component = BODY_PART_LEFT_HAND, .weapon = true, .weapon_class = "bow"};
    static const ItemKind short_bow = {
        .look = "sbb", .component = BODY_PART_LEFT_HAND, .weapon = true, .weapon_class = "bow"};
    const InventoryItem  things[] = {{.kind = &helm}, {.kind = &armor}, {.kind = &long_bow}, {.kind = &short_bow}};
    const InventoryItem *worn[]   = {&things[0], &things[1], &things[2]};
    look                          = HeroLook_CreateHireling(HIRELING_KIND_FIRE, worn, 3);
    assert(strcmp(look.weapon_class, "hth") == 0);
    assert(strcmp(look.parts[BODY_PART_HEAD], "med") == 0 && strcmp(look.parts[BODY_PART_TORSO], "med") == 0);
    assert(strcmp(look.parts[BODY_PART_RIGHT_SHOULDER], "lit") == 0);
    assert(strcmp(look.parts[BODY_PART_LEFT_SHOULDER], "med") == 0);
    assert(strcmp(look.parts[BODY_PART_LEFT_HAND], "lbw") == 0);
    worn[2] = &things[3];
    look    = HeroLook_CreateHireling(HIRELING_KIND_FIRE, worn, 3);
    assert(strcmp(look.parts[BODY_PART_LEFT_HAND], "sbw") == 0);
    static const ItemKind spear      = {.look = "pik", .type = "spea", .weapon = true};
    static const ItemKind big_shield = {.look = "kit", .component = BODY_PART_SHIELD, .height = 3};
    const InventoryItem   others[]   = {{.kind = &spear}, {.kind = &big_shield}, {.kind = &helm}};
    worn[0]                          = &others[0];
    look                             = HeroLook_CreateHireling(HIRELING_KIND_AIM, worn, 1);
    assert(strcmp(look.parts[BODY_PART_RIGHT_HAND], "spr") == 0);
    worn[0] = &others[1];
    look    = HeroLook_CreateHireling(HIRELING_KIND_WOLF_COLD, worn, 1);
    assert(strcmp(look.parts[BODY_PART_SHIELD], "kit") == 0 && strcmp(look.parts[BODY_PART_RIGHT_HAND], "lsd") == 0);
    look = HeroLook_CreateHireling(HIRELING_KIND_BARBARIAN, worn, 0);
    assert(look.parts[BODY_PART_HEAD][0] == '\0');
    worn[0] = &others[2];
    look    = HeroLook_CreateHireling(HIRELING_KIND_BARBARIAN, worn, 1);
    assert(strcmp(look.parts[BODY_PART_HEAD], "ghm") == 0);
    return 0;
}
