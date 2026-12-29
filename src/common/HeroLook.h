#ifndef ABYSS_HERO_LOOK_H
#define ABYSS_HERO_LOOK_H

#include "Inventory.h"

// The numbers of the body parts are the same in the item tables and the animations
enum BodyPart {
    BODY_PART_HEAD,
    BODY_PART_TORSO,
    BODY_PART_LEGS,
    BODY_PART_RIGHT_ARM,
    BODY_PART_LEFT_ARM,
    BODY_PART_RIGHT_HAND,
    BODY_PART_LEFT_HAND,
    BODY_PART_SHIELD,
    BODY_PART_RIGHT_SHOULDER,
    BODY_PART_LEFT_SHOULDER,
    BODY_PART_COUNT = 16
};

// The short names of the images that show what a hero wears. Can be compared with memcmp().
typedef struct HeroLook {
    char weapon_class[4]; // How the hero stands and fights
    char parts[BODY_PART_COUNT][ITEM_LOOK_MAX_LENGTH + 1];
} HeroLook;

HeroLook HeroLook_Create(const Inventory *inventory);

// There are only a few images of each body part of a hireling, and of what they hold
HeroLook HeroLook_CreateHireling(HirelingKind hireling, const InventoryItem *const *items, int count);

#endif // ABYSS_HERO_LOOK_H
