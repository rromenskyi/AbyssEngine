#include "Cube.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INGREDIENTS     7 // Columns of the table
#define MODS            5
#define PORTAL_FUNCTION 1 // Of the recipe in the table
#define GEM_GRADES      5
#define ANY_NUMBER      0

// What the letters in the table stand for
typedef enum Demand {
    DEMAND_CODE, // One certain item, or any one without a code
    DEMAND_TYPE,
    DEMAND_WEAPON,
    DEMAND_GEM
} Demand;

typedef struct Ingredient {
    Demand      demand;
    char        code[8]; // Of the item or the type
    int         count;
    ItemQuality quality; // Or ITEM_QUALITY_COUNT for any
    char        color;   // Of a gem, or zero for any
    int         grade;   // From 1 for chipped to 5 for perfect, or ANY_NUMBER
} Ingredient;

typedef struct Mod {
    char code[16];
    char param[16];
    int  min;
    int  max;
} Mod;

typedef struct Recipe {
    bool        portal; // Opens the way to the cows instead of making something
    Ingredient  ingredients[INGREDIENTS];
    int         ingredient_count;
    int         item_count; // Of all of them together
    char        product[HERO_ITEM_CODE_MAX_LENGTH + 1];
    int         model; // The ingredient whose kind the product has, or NO_ITEM
    ItemQuality quality;
    int         level_percent; // Of the level of the hero
    int         fixed_level;
    int         sockets;
    Mod         mods[MODS];
} Recipe;

struct Cube {
    Recipe *recipes;
    int     count;
};

static const char *Cube__Get(const DataTable *table, int row, const char *format, char letter) {
    char name[32];
    snprintf(name, sizeof(name), format, letter);
    return DataTable_GetString(table, row, name);
}

static int Cube__GetNumber(const DataTable *table, int row, const char *format, char letter) {
    return (int)strtol(Cube__Get(table, row, format, letter), NULL, 10);
}

static ItemQuality Cube__FindQuality(const char *code) {
    static const struct {
        const char *code;
        ItemQuality quality;
    } qualities[] = {
        {"mag", ITEM_QUALITY_MAGIC },
        {"rar", ITEM_QUALITY_RARE  },
        {"unq", ITEM_QUALITY_UNIQUE},
        {"set", ITEM_QUALITY_SET   },
        {"crf", ITEM_QUALITY_MAGIC }, // Always has the same good properties, and some of
                                                                  // magic items
    };
    for (size_t i = 0; i < sizeof(qualities) / sizeof(qualities[0]); i++) {
        if (strcmp(code, qualities[i].code) == 0) {
            return qualities[i].quality;
        }
    }
    return ITEM_QUALITY_COUNT;
}

// The last letter of the codes of gems
static char Cube__FindColor(const char *code) {
    static const struct {
        const char *code;
        char        color;
    } colors[] = {
        {"ame", 'v'},
        {"rub", 'r'},
        {"sap", 'b'},
        {"top", 'y'},
        {"eme", 'g'},
        {"dim", 'w'},
        {"sku", 's'}
    };
    for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
        if (strcmp(code, colors[i].code) == 0) {
            return colors[i].color;
        }
    }
    return 0;
}

// Returns zero if it is no gem
static int Cube__GetGemGrade(const char *code, char *color) {
    static const char *const skulls[GEM_GRADES] = {"skc", "skf", "sku", "skl", "skz"};
    if (strlen(code) != 3) {
        return 0;
    }
    for (int i = 0; i < GEM_GRADES; i++) {
        if (strcmp(code, skulls[i]) == 0) {
            *color = 's';
            return i + 1;
        }
    }
    if (code[0] != 'g' || strchr("vrbygw", code[2]) == NULL) {
        return 0;
    }
    *color = code[2];
    switch (code[1]) {
    case 'c':
        return 1;
    case 'f':
        return 2;
    case 's':
        return 3;
    case 'l':
    case 'z':
        return 4;
    case 'p':
        return 5;
    default:
        return 0;
    }
}

static bool Cube__ReadIngredient(Ingredient *result, const DataTable *table, int row, char letter) {
    static const struct {
        const char *word;
        const char *type;
    } types[] = {
        {"hpt", "hpot"},
        {"mpt", "mpot"},
        {"axe", "axe" },
        {"dag", "knif"},
        {"spr", "spea"},
        {"swr", "swor"},
        {"stf", "staf"},
        {"blt", "belt"}
    };
    const char *word = Cube__Get(table, row, "require %c", letter);
    if (word[0] == '\0') {
        return false;
    }
    const char *modifier = Cube__Get(table, row, "modifier %c", letter);
    const int   count    = Cube__GetNumber(table, row, "number of %c", letter);
    *result              = (Ingredient){.count = count > 0 ? count : 1, .quality = Cube__FindQuality(modifier)};
    snprintf(result->code, sizeof(result->code), "%s", Cube__Get(table, row, "code %c", letter));
    if (strcmp(word, "wep") == 0) {
        result->demand = DEMAND_WEAPON;
    } else if (strcmp(word, "gem") == 0) {
        result->demand = DEMAND_GEM;
        result->color  = Cube__FindColor(modifier);
        result->grade  = Cube__GetNumber(table, row, "param1 %c", letter);
    }
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        if (strcmp(word, types[i].word) == 0) {
            result->demand = DEMAND_TYPE;
            snprintf(result->code, sizeof(result->code), "%s", types[i].type);
        }
    }
    return true;
}

static void Cube__ReadRecipe(Recipe *result, const DataTable *table, int row) {
    *result = (Recipe){.model = NO_ITEM};
    for (char letter = 'a'; letter < 'a' + INGREDIENTS; letter++) {
        if (Cube__ReadIngredient(&result->ingredients[result->ingredient_count], table, row, letter)) {
            result->item_count += result->ingredients[result->ingredient_count].count;
            result->ingredient_count++;
        }
    }
    snprintf(result->product, sizeof(result->product), "%s", DataTable_GetString(table, row, "product code a"));
    const int model       = DataTable_GetInt(table, row, "uses a");
    result->model         = model > 0 && model <= result->ingredient_count ? model - 1 : NO_ITEM;
    result->quality       = Cube__FindQuality(DataTable_GetString(table, row, "pmod1a"));
    result->level_percent = DataTable_GetInt(table, row, "playerlevel pct a");
    result->fixed_level   = DataTable_GetInt(table, row, "fixedlevel a");
    result->sockets       = DataTable_GetInt(table, row, "psocketsa");
    for (int i = 0; i < MODS; i++) {
        Mod       *mod    = &result->mods[i];
        const char number = (char)('1' + i);
        snprintf(mod->code, sizeof(mod->code), "%s", Cube__Get(table, row, "mod%ca", number));
        snprintf(mod->param, sizeof(mod->param), "%s", Cube__Get(table, row, "mod%caparam", number));
        mod->min = Cube__GetNumber(table, row, "mod%camin", number);
        mod->max = Cube__GetNumber(table, row, "mod%camax", number);
    }
}

Cube *Cube_Create(const DataTable *table) {
    const int rows   = DataTable_GetRowCount(table);
    Cube     *result = calloc(1, sizeof(Cube));
    if (result == NULL) {
        return NULL;
    }
    result->recipes = calloc((size_t)rows + 1, sizeof(Recipe));
    if (result->recipes == NULL) {
        free(result);
        return NULL;
    }
    for (int i = 0; i < rows; i++) {
        const int function = DataTable_GetInt(table, i, "function");
        if (DataTable_GetInt(table, i, "enabled") != 1 || (function != 0 && function != PORTAL_FUNCTION)) {
            continue;
        }
        Recipe *recipe = &result->recipes[result->count];
        Cube__ReadRecipe(recipe, table, i);
        recipe->portal   = function == PORTAL_FUNCTION;
        const bool known = recipe->portal || recipe->model != NO_ITEM ||
                           (recipe->product[0] != '\0' && strcmp(recipe->product, "non") != 0);
        result->count += known && recipe->item_count > 0 && recipe->item_count <= CUBE_ITEMS_MAX;
    }
    return result;
}

void Cube_Destroy(Cube **cube) {
    if (*cube != NULL) {
        free((*cube)->recipes);
        free(*cube);
        *cube = NULL;
    }
}

int Cube_GetCount(const Cube *cube) { return cube->count; }

static bool Cube__Accepts(const Ingredient *wanted, const InventoryItem *item) {
    const ItemKind *kind = item->kind;
    if (wanted->quality != ITEM_QUALITY_COUNT && item->saved.quality != wanted->quality) {
        return false;
    }
    switch (wanted->demand) {
    case DEMAND_CODE:
        return wanted->code[0] == '\0' ? wanted->quality != ITEM_QUALITY_COUNT : strcmp(kind->code, wanted->code) == 0;
    case DEMAND_TYPE:
        return strcmp(kind->type, wanted->code) == 0;
    case DEMAND_WEAPON:
        return kind->weapon;
    default: {
        char      color = 0;
        const int grade = kind->socketable ? Cube__GetGemGrade(kind->code, &color) : 0; // Glaives sound like gems
        return grade > 0 && (wanted->grade == ANY_NUMBER || wanted->grade == grade) &&
               (wanted->color == 0 || wanted->color == color);
    }
    }
}

// Gives every ingredient its items. Some fit to several, so this may have to try them all. The owners are the numbers
// of the ingredients.
static bool Cube__Assign(const Recipe *recipe, const InventoryItem *const *items, int count, int ingredient, int placed,
                         int first, int *owners) {
    if (ingredient == recipe->ingredient_count) {
        return true;
    }
    const Ingredient *wanted = &recipe->ingredients[ingredient];
    if (placed == wanted->count) {
        return Cube__Assign(recipe, items, count, ingredient + 1, 0, 0, owners);
    }
    for (int i = first; i < count; i++) {
        if (owners[i] == NO_ITEM && Cube__Accepts(wanted, items[i])) {
            owners[i] = ingredient;
            if (Cube__Assign(recipe, items, count, ingredient, placed + 1, i + 1, owners)) {
                return true;
            }
            owners[i] = NO_ITEM;
        }
    }
    return false;
}

static bool Cube__Matches(const Recipe *recipe, const InventoryItem *const *items, int count, int *owners) {
    if (count != recipe->item_count) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        owners[i] = NO_ITEM;
    }
    return Cube__Assign(recipe, items, count, 0, 0, 0, owners);
}

int Cube_Find(const Cube *cube, const InventoryItem *const *items, int count) {
    int owners[CUBE_ITEMS_MAX];
    for (int i = 0; count > 0 && count <= CUBE_ITEMS_MAX && i < cube->count; i++) {
        if (Cube__Matches(&cube->recipes[i], items, count, owners)) {
            return i;
        }
    }
    return NO_RECIPE;
}

const char *Cube_GetProduct(const Cube *cube, int recipe, const InventoryItem *const *items, int count) {
    const Recipe *wanted = &cube->recipes[recipe];
    int           owners[CUBE_ITEMS_MAX];
    if (wanted->model != NO_ITEM && Cube__Matches(wanted, items, count, owners)) {
        for (int i = 0; i < count; i++) {
            if (owners[i] == wanted->model) {
                return items[i]->kind->code;
            }
        }
    }
    return wanted->product;
}

HeroItem Cube_Make(const Cube *cube, int recipe, const MagicTables *tables, const ItemKind *kind, int hero_level,
                   uint32_t *random) {
    const Recipe *wanted = &cube->recipes[recipe];
    const int     part   = wanted->level_percent > 0 ? hero_level * wanted->level_percent / 100 : wanted->fixed_level;
    const int     level  = part > 0 ? part : hero_level;
    HeroItem      result = {.quantity = kind->stack_size};
    snprintf(result.code, sizeof(result.code), "%s", kind->code);
    if (wanted->quality != ITEM_QUALITY_COUNT) {
        ItemMagic_Enchant(tables, kind, level > 1 ? level : 1, wanted->quality, random, &result);
    }
    bool special = false;
    for (int i = 0; i < MODS; i++) {
        const Mod *mod = &wanted->mods[i];
        special |=
            mod->code[0] != '\0' && ItemMagic_AddProperty(&result, mod->code, mod->param, mod->min, mod->max, random);
    }
    if (special && result.quality == ITEM_QUALITY_NORMAL) {
        result.quality = ITEM_QUALITY_MAGIC;
        snprintf(result.title, sizeof(result.title), "%s", kind->name);
    }
    if (wanted->sockets > 0 && kind->max_sockets > 0) {
        const int room =
            kind->width * kind->height < kind->max_sockets ? kind->width * kind->height : kind->max_sockets;
        result.socket_count = wanted->sockets < room ? wanted->sockets : room;
        result.socket_count = result.socket_count < ITEM_SOCKETS_MAX ? result.socket_count : ITEM_SOCKETS_MAX;
    }
    result.unidentified = false;
    return result;
}

bool Cube_IsPortal(const Cube *cube, int recipe) { return recipe != NO_RECIPE && cube->recipes[recipe].portal; }
