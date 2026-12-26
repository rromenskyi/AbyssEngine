#include "HeroLook.h"
#include <stdio.h>
#include <string.h>

static void HeroLook__SetPart(HeroLook *look, int part, const char *name) {
    memset(look->parts[part], 0, sizeof(look->parts[part]));
    snprintf(look->parts[part], sizeof(look->parts[part]), "%s", name);
}

static void HeroLook__Wear(HeroLook *look, const ItemKind *kind) {
    static const char *const weights[] = {"lit", "med", "hvy"};
    static const int         parts[]   = {BODY_PART_RIGHT_ARM, BODY_PART_LEFT_ARM,       BODY_PART_TORSO,
                                          BODY_PART_LEGS,      BODY_PART_RIGHT_SHOULDER, BODY_PART_LEFT_SHOULDER};
    if (kind->component == BODY_PART_TORSO) {
        for (int i = 0; i < ITEM_ARMOR_PARTS; i++) {
            const int weight = kind->armor_weights[i];
            HeroLook__SetPart(look, parts[i], weights[weight < 0 ? 0 : (weight > 2 ? 2 : weight)]);
        }
    } else if (kind->component >= 0 && kind->component < BODY_PART_COUNT && kind->look[0] != '\0') {
        HeroLook__SetPart(look, kind->component, kind->look); // Rings, gloves and the like cannot be seen
    }
    if (kind->weapon && kind->weapon_class[0] != '\0') {
        memset(look->weapon_class, 0, sizeof(look->weapon_class));
        snprintf(look->weapon_class, sizeof(look->weapon_class), "%s", kind->weapon_class);
    }
}

HeroLook HeroLook_Create(const Inventory *inventory) {
    HeroLook result;
    memset(&result, 0, sizeof(result));
    snprintf(result.weapon_class, sizeof(result.weapon_class), "hth"); // Bare hands
    for (int i = 0; i < BODY_PART_COUNT; i++) {
        HeroLook__SetPart(&result, i, "lit");
    }
    for (int i = 0; i < inventory->count; i++) {
        if (inventory->items[i].saved.place == ITEM_PLACE_EQUIPMENT) {
            HeroLook__Wear(&result, inventory->items[i].kind);
        }
    }
    return result;
}
