#include "ItemTable.h"
#include "../types/DataTable.h"
#include "Combat.h"
#include "FileManager.h"
#include "GameText.h"
#include "ItemMagic.h"
#include "Logging.h"
#include "ResourcePaths.h"
#include <stdlib.h>
#include <string.h>

#define FIRST_FIRE_POTION 44 // Rows of the table of missiles, from the weakest to the strongest
#define LAST_FIRE_POTION  46
#define FIRST_GAS_POTION  47
#define LAST_GAS_POTION   49
#define POISON_UNIT       256 // Poison is given in parts of a point for each tick
#define MAX_ITEM_SIZE     4
#define GROUP_LEVELS      3
#define MAX_STOCK         100

struct ItemTable {
    DataTable *types;
    ItemKind  *kinds;
    int        count;
};

static const char *const slot_codes[EQUIPMENT_SLOT_COUNT] = {
    [EQUIPMENT_SLOT_HEAD] = "head",      [EQUIPMENT_SLOT_NECK] = "neck",     [EQUIPMENT_SLOT_TORSO] = "tors",
    [EQUIPMENT_SLOT_RIGHT_ARM] = "rarm", [EQUIPMENT_SLOT_LEFT_ARM] = "larm", [EQUIPMENT_SLOT_RIGHT_HAND] = "rrin",
    [EQUIPMENT_SLOT_LEFT_HAND] = "lrin", [EQUIPMENT_SLOT_BELT] = "belt",     [EQUIPMENT_SLOT_FEET] = "feet",
    [EQUIPMENT_SLOT_GLOVES] = "glov",
};

static const char *const trader_columns[TRADER_COUNT] = {
    [TRADER_AKARA] = "Akara",     [TRADER_GHEED] = "Gheed",       [TRADER_CHARSI] = "Charsi",
    [TRADER_FARA] = "Fara",       [TRADER_LYSANDER] = "Lysander", [TRADER_DROGNAN] = "Drognan",
    [TRADER_ELZIX] = "Elzix",     [TRADER_HRATLI] = "Hralti",     [TRADER_ORMUS] = "Ormus",
    [TRADER_ALKOR] = "Alkor",     [TRADER_ASHEARA] = "Asheara",   [TRADER_HALBU] = "Halbu",
    [TRADER_JAMELLA] = "Jamella", [TRADER_LARZUK] = "Larzuk",     [TRADER_MALAH] = "Malah",
    [TRADER_ANYA] = "Drehya"};

int ItemTable_FindSlot(const char *code) {
    for (int slot = 0; slot < EQUIPMENT_SLOT_COUNT; slot++) {
        if (strcmp(code, slot_codes[slot]) == 0) {
            return slot;
        }
    }
    return NO_ITEM;
}

static int ItemTable__GetStock(const DataTable *items, int row, const char *column) {
    const int result = DataTable_GetInt(items, row, column);
    return result < 0 ? 0 : (result > MAX_STOCK ? MAX_STOCK : result);
}

static void ItemTable__LoadLook(ItemKind *kind, const DataTable *items, int row) {
    static const char *const columns[ITEM_ARMOR_PARTS] = {"rArm", "lArm", "Torso", "Legs", "rSPad", "lSPad"};
    // The tables do not agree on the name of this column
    const char *look = DataTable_GetString(items, row, "alternategfx");
    if (look[0] == '\0') {
        look = DataTable_GetString(items, row, "alternateGfx");
    }
    snprintf(kind->look, sizeof(kind->look), "%s", look);
    kind->component = DataTable_GetInt(items, row, "component");
    for (int i = 0; i < ITEM_ARMOR_PARTS; i++) {
        kind->armor_weights[i] = DataTable_GetInt(items, row, columns[i]);
    }
    if (kind->weapon) {
        snprintf(kind->weapon_class, sizeof(kind->weapon_class), "%s",
                 DataTable_GetString(items, row, kind->two_handed ? "2handedwclass" : "wclass"));
    }
}

static bool ItemTable__Load(ItemKind *kind, const DataTable *items, int row, const DataTable *types) {
    const char *code     = DataTable_GetString(items, row, "code");
    const char *type     = DataTable_GetString(items, row, "type");
    const int   type_row = DataTable_FindRowByText(types, "Code", type);
    kind->width          = DataTable_GetInt(items, row, "invwidth");
    kind->height         = DataTable_GetInt(items, row, "invheight");
    if (code[0] == '\0' || strlen(code) > HERO_ITEM_CODE_MAX_LENGTH || type_row == DATA_TABLE_NOT_FOUND ||
        kind->width < 1 || kind->width > MAX_ITEM_SIZE || kind->height < 1 || kind->height > MAX_ITEM_SIZE) {
        return false;
    }
    snprintf(kind->code, sizeof(kind->code), "%s", code);
    // Some names have instructions above them
    const char *name = GameText_Get(code, DataTable_GetString(items, row, "name"));
    const char *last = strrchr(name, '\n');
    snprintf(kind->name, sizeof(kind->name), "%s", last == NULL ? name : last + 1);
    snprintf(kind->image, sizeof(kind->image), "%s", DataTable_GetString(items, row, "invfile"));
    const int variants = DataTable_GetInt(types, type_row, "VarInvGfx");
    for (int i = 0; i < variants && i < ITEM_VARIANTS_MAX; i++) {
        char column[16];
        snprintf(column, sizeof(column), "InvGfx%d", i + 1);
        snprintf(kind->variants[i], sizeof(kind->variants[i]), "%s", DataTable_GetString(types, type_row, column));
        kind->variant_count += kind->variants[i][0] != '\0' && kind->variant_count == i;
    }
    snprintf(kind->ground_image, sizeof(kind->ground_image), "%s", DataTable_GetString(items, row, "flippyfile"));
    snprintf(kind->type, sizeof(kind->type), "%s", type);
    kind->sound     = DataTable_GetInt(items, row, "sound");
    kind->level     = DataTable_GetInt(items, row, "level");
    kind->spawnable = DataTable_GetInt(items, row, "spawnable") != 0;

    kind->slots = 0;
    if (DataTable_GetInt(types, type_row, "Body") != 0) {
        const int first  = ItemTable_FindSlot(DataTable_GetString(types, type_row, "BodyLoc1"));
        const int second = ItemTable_FindSlot(DataTable_GetString(types, type_row, "BodyLoc2"));
        kind->slots      = (first == NO_ITEM ? 0 : 1U << first) | (second == NO_ITEM ? 0 : 1U << second);
    }
    kind->weapon       = ItemMagic_IsOfType(types, type, "weap");
    kind->quiver       = ItemMagic_IsOfType(types, type, "misl");
    kind->two_handed   = DataTable_GetInt(items, row, "2handed") != 0;
    kind->beltable     = DataTable_GetInt(types, type_row, "Beltable") != 0;
    kind->prefers_belt = DataTable_GetInt(items, row, "autobelt") != 0;
    if (kind->weapon) {
        snprintf(kind->ammunition, sizeof(kind->ammunition), "%s", DataTable_GetString(types, type_row, "Shoots"));
    }
    // Weapons that need both hands have their own columns
    const char *min_column = kind->two_handed ? "2handmindam" : "mindam";
    const char *max_column = kind->two_handed ? "2handmaxdam" : "maxdam";
    if (kind->weapon) {
        kind->min_damage      = DataTable_GetInt(items, row, min_column);
        kind->max_damage      = DataTable_GetInt(items, row, max_column);
        kind->strength_bonus  = DataTable_GetInt(items, row, "StrBonus");
        kind->dexterity_bonus = DataTable_GetInt(items, row, "DexBonus");
    }
    // Bows have missiles in the table, too
    if (kind->weapon && kind->ammunition[0] == '\0' && DataTable_GetInt(items, row, "stackable") != 0) {
        kind->missile   = DataTable_GetInt(items, row, "missiletype");
        kind->min_throw = DataTable_GetInt(items, row, "minmisdam");
        kind->max_throw = DataTable_GetInt(items, row, "maxmisdam");
        kind->grenade   = ItemMagic_IsOfType(types, type, "tpot");
        // The table mixes up the small and the large ones
        if (kind->grenade && kind->missile >= FIRST_FIRE_POTION && kind->missile <= LAST_FIRE_POTION) {
            kind->missile = FIRST_FIRE_POTION + LAST_FIRE_POTION - kind->missile;
        } else if (kind->grenade && kind->missile >= FIRST_GAS_POTION && kind->missile <= LAST_GAS_POTION) {
            kind->missile = FIRST_GAS_POTION + LAST_GAS_POTION - kind->missile;
        }
    }
    // TODO: Roll the defense of each item
    kind->defense            = (DataTable_GetInt(items, row, "minac") + DataTable_GetInt(items, row, "maxac")) / 2;
    kind->cost               = DataTable_GetInt(items, row, "cost");
    kind->block              = DataTable_GetInt(items, row, "block");
    kind->required_strength  = DataTable_GetInt(items, row, "reqstr");
    kind->required_dexterity = DataTable_GetInt(items, row, "reqdex");
    kind->required_level     = DataTable_GetInt(items, row, "levelreq");
    kind->durability =
        DataTable_GetInt(items, row, "nodurability") != 0 ? 0 : DataTable_GetInt(items, row, "durability");
    kind->max_sockets   = DataTable_GetInt(items, row, "gemsockets");
    kind->socket_effect = DataTable_GetInt(items, row, "gemapplytype");
    kind->socketable    = ItemMagic_IsOfType(types, type, "gem") || ItemMagic_IsOfType(types, type, "rune") ||
                       ItemMagic_IsOfType(types, type, "jewl");
    kind->hero_class = ItemMagic_FindClass(DataTable_GetString(types, type_row, "Class"));
    if (kind->max_sockets > DataTable_GetInt(types, type_row, "MaxSock1")) {
        kind->max_sockets = DataTable_GetInt(types, type_row, "MaxSock1");
    }
    kind->always_in_stock = DataTable_GetInt(items, row, "PermStoreItem") != 0;
    for (int i = 0; i < TRADER_COUNT; i++) {
        char column[16];
        snprintf(column, sizeof(column), "%sMin", trader_columns[i]);
        kind->stock_min[i] = ItemTable__GetStock(items, row, column);
        snprintf(column, sizeof(column), "%sMax", trader_columns[i]);
        kind->stock_max[i] = ItemTable__GetStock(items, row, column);
    }
    if (DataTable_GetInt(items, row, "stackable") != 0) {
        const int spawned = DataTable_GetInt(items, row, "spawnstack");
        kind->stack_size  = spawned > 0 ? spawned : DataTable_GetInt(items, row, "minstack");
        kind->max_stack   = DataTable_GetInt(items, row, "maxstack");
    }
    ItemTable__LoadLook(kind, items, row);
    return true;
}

static DataTable *ItemTable__ReadFile(const char *path) {
    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(path, &size);
    DataTable *result = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result);
    free(data);
    return result;
}

// What grenades do is in the table of missiles
static void ItemTable__LoadGrenades(ItemTable *table) {
    DataTable *missiles = ItemTable__ReadFile(TABLE_MISSILES);
    for (int i = 0; i < table->count; i++) {
        ItemKind *kind = &table->kinds[i];
        if (!kind->grenade) {
            continue;
        }
        const int  row    = DataTable_FindRow(missiles, "Id", kind->missile);
        const bool poison = strcmp(DataTable_GetString(missiles, row, "EType"), "pois") == 0;
        const int  min    = DataTable_GetInt(missiles, row, "EMin");
        const int  max    = DataTable_GetInt(missiles, row, "EMax");
        const int  time   = DataTable_GetInt(missiles, row, "ELen");
        kind->min_throw   = DataTable_GetInt(missiles, row, "MinDamage");
        kind->max_throw   = DataTable_GetInt(missiles, row, "MaxDamage");
        // TODO: Poison should work over time
        kind->throw_element     = poison ? ELEMENT_POISON : ELEMENT_FIRE;
        kind->min_throw_element = poison ? min * time / POISON_UNIT : min;
        kind->max_throw_element = poison ? (max > min ? max : min) * time / POISON_UNIT : (max > min ? max : min);
    }
    DataTable_Destroy(&missiles);
}

ItemTable *ItemTable_Create(void) {
    static const char *const paths[] = {TABLE_WEAPONS, TABLE_ARMOR, TABLE_MISC_ITEMS};
    ItemTable               *result  = calloc(1, sizeof(ItemTable));
    FAIL_IF_NULL(result);
    DataTable *types = ItemTable__ReadFile(TABLE_ITEM_TYPES);
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        DataTable *items = ItemTable__ReadFile(paths[i]);
        const int  rows  = DataTable_GetRowCount(items);
        ItemKind  *kinds = realloc(result->kinds, ((size_t)result->count + (size_t)rows + 1) * sizeof(ItemKind));
        FAIL_IF_NULL(kinds);
        result->kinds = kinds;
        for (int row = 0; row < rows; row++) {
            ItemKind *kind = &result->kinds[result->count];
            memset(kind, 0, sizeof(ItemKind));
            result->count += ItemTable__Load(kind, items, row, types) ? 1 : 0;
            kind->armor    = strcmp(paths[i], TABLE_ARMOR) == 0;
        }
        DataTable_Destroy(&items);
    }
    result->types = types;
    ItemTable__LoadGrenades(result);
    LOG_DEBUG("%d kinds of items loaded", result->count);
    return result;
}

void ItemTable_Destroy(ItemTable **table) {
    if (*table == NULL) {
        return;
    }
    DataTable_Destroy(&(*table)->types);
    free((*table)->kinds);
    free(*table);
    *table = NULL;
}

int ItemTable_GetCount(const ItemTable *table) { return table->count; }

const ItemKind *ItemTable_GetKind(const ItemTable *table, int index) { return &table->kinds[index]; }

const ItemKind *ItemTable_Find(const ItemTable *table, const char *code) {
    for (int i = 0; i < table->count; i++) {
        if (strcmp(table->kinds[i].code, code) == 0) {
            return &table->kinds[i];
        }
    }
    return NULL;
}

const ItemKind *ItemTable_Pick(const ItemTable *table, const char *code, uint32_t *random) {
    const ItemKind *result = ItemTable_Find(table, code);
    const size_t    length = strcspn(code, "0123456789");
    char            type[8];
    if (result != NULL || code[length] == '\0' || length >= sizeof(type)) {
        return result;
    }
    snprintf(type, sizeof(type), "%.*s", (int)length, code);
    const long level = strtol(code + length, NULL, 10);
    uint32_t   found = 0;
    for (int i = 0; i < table->count; i++) {
        const ItemKind *kind = &table->kinds[i];
        if (kind->spawnable && kind->level <= level && kind->level > level - GROUP_LEVELS &&
            ItemMagic_IsOfType(table->types, kind->type, type) && Combat_Random(random, ++found) == 0) {
            result = kind; // Each one ends up here with the same chance
        }
    }
    return result;
}
