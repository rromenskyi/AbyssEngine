#ifndef ABYSS_WEAPON_SOUNDS_H
#define ABYSS_WEAPON_SOUNDS_H

#include "Inventory.h"

// Return the beginning of the handles in the table of sounds, several variants of each end with a number. The weapon is
// NULL for bare hands.
const char *WeaponSounds_GetSwing(const ItemKind *weapon);
const char *WeaponSounds_GetImpact(const ItemKind *weapon);

#endif // ABYSS_WEAPON_SOUNDS_H
