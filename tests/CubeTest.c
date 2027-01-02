#undef NDEBUG
#include "../src/common/Cube.h"
#include <assert.h>
#include <string.h>

// Made up recipes in the form of the table of the game
static const char recipe_text[] =
    "enabled\trequire a\tcode a\tnumber of a\tmodifier a\tparam1 a\trequire b\tcode b\tnumber of b\tmodifier b\t"
    "param1 b\tfunction\tproduct code a\tuses a\tplayerlevel pct a\tpmod1a\tpsocketsa\tmod1a\tmod1amin\tmod1amax\n"
    "0\titm\tone\t1\t\t0\t\t\t\t\t\t0\ttwo\t0\t0\t\t0\t\t0\t0\n"
    "1\titm\tone\t1\t\t0\t\t\t\t\t\t1\tnon\t0\t0\t\t0\t\t0\t0\n"
    "1\tgem\t\t3\tame\t1\t\t\t\t\t\t0\tgfv\t0\t0\t\t0\t\t0\t0\n"
    "1\thpt\t\t2\t\t0\tgem\t\t1\t\t0\t0\trvs\t0\t0\t\t0\t\t0\t0\n"
    "1\titm\t\t1\tmag\t0\tgem\t\t3\t\t5\t0\tnon\t1\t100\tmag\t0\t\t0\t0\n"
    "1\titm\trin\t1\t\t0\tgem\t\t1\trub\t0\t0\trin\t0\t50\t\t0\tres-fire\t6\t6\n"
    "1\tswr\t\t1\t\t0\titm\tr01\t1\t\t0\t0\tlsd\t0\t50\t\t3\t\t0\t0\n";

static const ItemKind chipped = {.code = "gcv", .type = "gem0", .socketable = true, .width = 1, .height = 1};
static const ItemKind perfect = {.code = "gpr", .type = "gem4", .socketable = true, .width = 1, .height = 1};
static const ItemKind skull   = {.code = "skz", .type = "gem4", .socketable = true, .width = 1, .height = 1};
static const ItemKind potion  = {.code = "hp1", .type = "hpot", .width = 1, .height = 1};
static const ItemKind ring    = {.code = "rin", .name = "Ring", .type = "ring", .width = 1, .height = 1};
static const ItemKind sword   = {
      .code = "ssd", .name = "Sword", .type = "swor", .width = 1, .height = 3, .weapon = true, .max_sockets = 2};
static const ItemKind glaive = {.code = "glv", .type = "jave", .width = 1, .height = 4, .weapon = true};
static const ItemKind rune = {.code = "r01", .type = "rune", .width = 1, .height = 1};

static int find(const Cube *cube, const ItemKind *const *kinds, const ItemQuality *qualities, int count,
                const char **product) {
    InventoryItem        items[CUBE_ITEMS_MAX] = {{NULL, {{0}}}};
    const InventoryItem *list[CUBE_ITEMS_MAX];
    for (int i = 0; i < count; i++) {
        items[i].kind          = kinds[i];
        items[i].saved.quality = qualities == NULL ? ITEM_QUALITY_NORMAL : qualities[i];
        list[i]                = &items[i];
    }
    const int result = Cube_Find(cube, list, count);
    *product         = result == NO_RECIPE ? "" : Cube_GetProduct(cube, result, list, count);
    return result;
}

int main(void) {
    DataTable  *table = DataTable_Parse(recipe_text, strlen(recipe_text));
    Cube       *cube  = Cube_Create(table);
    const char *product;
    uint32_t    random = 7;
    assert(cube != NULL && Cube_GetCount(cube) == 6); // Not the first one
    DataTable_Destroy(&table);

    const ItemKind *const three[] = {&chipped, &chipped, &chipped, &chipped};
    assert(find(cube, three, NULL, 3, &product) != NO_RECIPE && strcmp(product, "gfv") == 0);
    assert(find(cube, three, NULL, 2, &product) == NO_RECIPE && find(cube, three, NULL, 4, &product) == NO_RECIPE);
    assert(find(cube, three, NULL, 0, &product) == NO_RECIPE);
    assert(!Cube_IsPortal(cube, find(cube, three, NULL, 3, &product)) && !Cube_IsPortal(cube, NO_RECIPE));
    static const ItemKind one       = {.code = "one", .width = 1, .height = 1};
    const ItemKind *const portal[1] = {&one};
    assert(Cube_IsPortal(cube, find(cube, portal, NULL, 1, &product)));

    const ItemKind *const sharp[] = {&chipped, &chipped, &glaive}; // Its code looks like that of a gem
    assert(find(cube, sharp, NULL, 3, &product) == NO_RECIPE);
    const ItemKind *const spear[] = {&potion, &potion, &glaive};
    assert(find(cube, spear, NULL, 3, &product) == NO_RECIPE);

    // Nothing may be left over, and the order does not matter
    const ItemKind *const brew[] = {&potion, &skull, &potion, &ring};
    assert(find(cube, brew, NULL, 3, &product) != NO_RECIPE && strcmp(product, "rvs") == 0);
    assert(find(cube, brew, NULL, 4, &product) == NO_RECIPE);

    // A new one of the same kind, but only for magic items and perfect gems
    const ItemKind *const reroll[]  = {&perfect, &skull, &sword, &perfect};
    const ItemQuality     magic[]   = {ITEM_QUALITY_NORMAL, ITEM_QUALITY_NORMAL, ITEM_QUALITY_MAGIC, ITEM_QUALITY_NORMAL};
    const ItemKind *const cheaper[] = {&perfect, &chipped, &sword, &perfect};
    assert(find(cube, reroll, magic, 4, &product) != NO_RECIPE && strcmp(product, "ssd") == 0);
    assert(find(cube, reroll, NULL, 4, &product) == NO_RECIPE && find(cube, cheaper, magic, 4, &product) == NO_RECIPE);

    // Properties of their own
    const ItemKind *const hot[]  = {&ring, &perfect};
    const MagicTables     none   = {NULL};
    const int             recipe = find(cube, hot, NULL, 2, &product);
    assert(recipe != NO_RECIPE && strcmp(product, "rin") == 0);
    const HeroItem made = Cube_Make(cube, recipe, &none, &ring, 20, &random);
    assert(made.quality == ITEM_QUALITY_MAGIC && made.property_count == 1 && made.properties[0].value == 6);
    assert(!made.unidentified && strcmp(made.code, "rin") == 0);

    // No more sockets than there is room for
    const ItemKind *const forge[] = {&rune, &sword};
    const int             blade   = find(cube, forge, NULL, 2, &product);
    assert(blade != NO_RECIPE && Cube_Make(cube, blade, &none, &sword, 20, &random).socket_count == 2);

    Cube_Destroy(&cube);
    assert(cube == NULL);
    return 0;
}
