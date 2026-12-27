#undef NDEBUG
#include "../src/common/WeaponSounds.h"
#include <assert.h>
#include <string.h>

static void check(const ItemKind *weapon, const char *swing, const char *impact) {
    assert(strstr(WeaponSounds_GetSwing(weapon), swing) != NULL);
    assert(strstr(WeaponSounds_GetImpact(weapon), impact) != NULL);
}

int main(void) {
    const ItemKind knife  = {.type = "knif", .weapon_class = "1ht", .height = 2};
    const ItemKind axe    = {.type = "axe", .weapon_class = "1hs", .height = 2};
    const ItemKind sword  = {.type = "swor", .weapon_class = "1hs", .height = 3};
    const ItemKind mace   = {.type = "mace", .weapon_class = "1hs", .height = 3};
    const ItemKind staff  = {.type = "staf", .weapon_class = "stf", .height = 4};
    const ItemKind maul   = {.type = "hamm", .weapon_class = "stf", .height = 3};
    const ItemKind spear  = {.type = "spea", .weapon_class = "2ht", .height = 4};
    const ItemKind katar  = {.type = "h2h", .weapon_class = "ht1", .height = 3};
    const ItemKind archer = {.type = "bow", .weapon_class = "bow", .height = 3, .ammunition = "bowq"};
    check(NULL, "PUNCH", "PUNCH");
    check(&archer, "PUNCH", "PUNCH");
    check(&knife, "1HT", "THRUST");
    check(&axe, "1HS_SMALL", "BLADE_SWING");
    check(&sword, "1HS_LARGE", "BLADE_SWING");
    check(&mace, "1HS_LARGE", "BLUNT");
    check(&staff, "STAFF", "BLUNT");
    check(&maul, "2HS_LARGE", "BLUNT");
    check(&spear, "2HT", "THRUST");
    check(&katar, "1HS_LARGE", "CLAW");
    return 0;
}
