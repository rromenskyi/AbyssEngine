#include "WeaponSounds.h"
#include <string.h>

#define LARGE_HEIGHT 3 // Cells of a weapon for one hand that sounds heavy

static bool WeaponSounds__IsClass(const ItemKind *weapon, const char *weapon_class) {
    return strcmp(weapon->weapon_class, weapon_class) == 0;
}

static bool WeaponSounds__IsBlunt(const ItemKind *weapon) {
    static const char *const types[] = {"club", "mace", "hamm", "scep", "wand", "staf", "orb"};
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        if (strcmp(weapon->type, types[i]) == 0) {
            return true;
        }
    }
    return false;
}

// Nobody hits with a bow, the hands have to do it
static bool WeaponSounds__IsBare(const ItemKind *weapon) { return weapon == NULL || weapon->ammunition[0] != '\0'; }

const char *WeaponSounds_GetSwing(const ItemKind *weapon) {
    if (WeaponSounds__IsBare(weapon)) {
        return "ESOUND_WEAPON_PUNCH";
    }
    if (WeaponSounds__IsClass(weapon, "1ht")) {
        return "ESOUND_WEAPON_1HT";
    }
    if (WeaponSounds__IsClass(weapon, "2ht")) {
        return "ESOUND_WEAPON_2HT";
    }
    if (strcmp(weapon->type, "staf") == 0) {
        return "ESOUND_WEAPON_STAFF";
    }
    if (WeaponSounds__IsClass(weapon, "stf") || WeaponSounds__IsClass(weapon, "2hs")) {
        return "ESOUND_WEAPON_2HS_LARGE";
    }
    return weapon->height >= LARGE_HEIGHT ? "ESOUND_WEAPON_1HS_LARGE" : "ESOUND_WEAPON_1HS_SMALL";
}

const char *WeaponSounds_GetImpact(const ItemKind *weapon) {
    if (WeaponSounds__IsBare(weapon)) {
        return "ESOUND_IMPACT_PUNCH";
    }
    if (WeaponSounds__IsClass(weapon, "ht1")) {
        return "ESOUND_IMPACT_CLAW";
    }
    if (WeaponSounds__IsBlunt(weapon)) {
        return "ESOUND_IMPACT_BLUNT";
    }
    return WeaponSounds__IsClass(weapon, "1ht") || WeaponSounds__IsClass(weapon, "2ht") ? "ESOUND_IMPACT_BLADE_THRUST"
                                                                                        : "ESOUND_IMPACT_BLADE_SWING";
}
