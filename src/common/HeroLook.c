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

static HeroLook HeroLook__CreateNaked(void) {
    HeroLook result;
    memset(&result, 0, sizeof(result));
    snprintf(result.weapon_class, sizeof(result.weapon_class), "hth"); // Bare hands
    for (int i = 0; i < BODY_PART_COUNT; i++) {
        HeroLook__SetPart(&result, i, "lit");
    }
    return result;
}

HeroLook HeroLook_Create(const Inventory *inventory) {
    HeroLook result = HeroLook__CreateNaked();
    for (int i = 0; i < inventory->count; i++) {
        if (inventory->items[i].saved.place == ITEM_PLACE_EQUIPMENT) {
            HeroLook__Wear(&result, inventory->items[i].kind);
        }
    }
    return result;
}

static const char *HeroLook__GetHeld(HirelingKind hireling, const ItemKind *kind) {
    if (hireling <= HIRELING_KIND_COLD) {
        // The images of short bows are called "sb?", all others are long
        return kind == NULL || strncmp(kind->look, "sb", 2) == 0 ? "sbw" : "lbw";
    }
    if (hireling <= HIRELING_KIND_AIM) {
        return kind == NULL || strcmp(kind->type, "pole") == 0 ? "glv" : "spr";
    }
    return "lsd";
}

HeroLook HeroLook_CreateHireling(HirelingKind hireling, const InventoryItem *const *items, int count) {
    const bool rogue     = hireling <= HIRELING_KIND_COLD;
    const bool wolf      = hireling >= HIRELING_KIND_WOLF_FIRE && hireling <= HIRELING_KIND_WOLF_LIGHTNING;
    const bool barbarian = hireling == HIRELING_KIND_BARBARIAN;
    const int  hand      = rogue ? BODY_PART_LEFT_HAND : BODY_PART_RIGHT_HAND;
    HeroLook   result    = HeroLook__CreateNaked();
    HeroLook__SetPart(&result, hand, HeroLook__GetHeld(hireling, NULL));
    if (wolf) {
        HeroLook__SetPart(&result, BODY_PART_SHIELD, "buc");
    } else if (barbarian) {
        HeroLook__SetPart(&result, BODY_PART_HEAD, "");
        HeroLook__SetPart(&result, BODY_PART_LEFT_HAND, "");
    }
    for (int i = 0; i < count; i++) {
        const ItemKind *kind = items[i]->kind;
        if (kind->weapon) {
            HeroLook__SetPart(&result, hand, HeroLook__GetHeld(hireling, kind));
        } else if (kind->component == BODY_PART_HEAD) {
            HeroLook__SetPart(&result, BODY_PART_HEAD, barbarian ? "ghm" : "med"); // All helmets look the same
        } else if (kind->component == BODY_PART_SHIELD) {
            HeroLook__SetPart(&result, BODY_PART_SHIELD, kind->height > 2 ? "kit" : "buc");
        } else {
            HeroLook__Wear(&result, kind);
        }
    }
    for (int i = 0; i < BODY_PART_COUNT && !barbarian; i++) {
        if (strcmp(result.parts[i], "hvy") == 0) {
            HeroLook__SetPart(&result, i, "med");
        }
    }
    return result;
}
