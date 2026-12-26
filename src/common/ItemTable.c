#include "ItemTable.h"
#include "../types/DataTable.h"
#include "FileManager.h"
#include "Logging.h"
#include "ResourcePaths.h"
#include <stdlib.h>
#include <string.h>

#define MAX_TYPE_DEPTH 8
#define MAX_ITEM_SIZE  4

struct ItemTable {
    ItemKind *kinds;
    int       count;
};

static const char *const slot_codes[EQUIPMENT_SLOT_COUNT] = {
    [EQUIPMENT_SLOT_HEAD] = "head",      [EQUIPMENT_SLOT_NECK] = "neck",     [EQUIPMENT_SLOT_TORSO] = "tors",
    [EQUIPMENT_SLOT_RIGHT_ARM] = "rarm", [EQUIPMENT_SLOT_LEFT_ARM] = "larm", [EQUIPMENT_SLOT_RIGHT_HAND] = "rrin",
    [EQUIPMENT_SLOT_LEFT_HAND] = "lrin", [EQUIPMENT_SLOT_BELT] = "belt",     [EQUIPMENT_SLOT_FEET] = "feet",
    [EQUIPMENT_SLOT_GLOVES] = "glov",
};

int ItemTable_FindSlot(const char *code) {
    for (int slot = 0; slot < EQUIPMENT_SLOT_COUNT; slot++) {
        if (strcmp(code, slot_codes[slot]) == 0) {
            return slot;
        }
    }
    return NO_ITEM;
}

// Item types may belong to up to two more general ones
static bool ItemTable__IsOfType(const DataTable *types, const char *type, const char *wanted, int depth) {
    if (type[0] == '\0' || depth > MAX_TYPE_DEPTH) {
        return false;
    }
    if (strcmp(type, wanted) == 0) {
        return true;
    }
    const int row = DataTable_FindRowByText(types, "Code", type);
    return row != DATA_TABLE_NOT_FOUND &&
           (ItemTable__IsOfType(types, DataTable_GetString(types, row, "Equiv1"), wanted, depth + 1) ||
            ItemTable__IsOfType(types, DataTable_GetString(types, row, "Equiv2"), wanted, depth + 1));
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
    // TODO: Read the names from the string tables of the game
    snprintf(kind->name, sizeof(kind->name), "%s", DataTable_GetString(items, row, "name"));
    snprintf(kind->image, sizeof(kind->image), "%s", DataTable_GetString(items, row, "invfile"));

    kind->slots = 0;
    if (DataTable_GetInt(types, type_row, "Body") != 0) {
        const int first  = ItemTable_FindSlot(DataTable_GetString(types, type_row, "BodyLoc1"));
        const int second = ItemTable_FindSlot(DataTable_GetString(types, type_row, "BodyLoc2"));
        kind->slots      = (first == NO_ITEM ? 0 : 1U << first) | (second == NO_ITEM ? 0 : 1U << second);
    }
    kind->weapon       = ItemTable__IsOfType(types, type, "weap", 0);
    kind->quiver       = ItemTable__IsOfType(types, type, "misl", 0);
    kind->two_handed   = DataTable_GetInt(items, row, "2handed") != 0;
    kind->beltable     = DataTable_GetInt(types, type_row, "Beltable") != 0;
    kind->prefers_belt = DataTable_GetInt(items, row, "autobelt") != 0;
    // Weapons that need both hands have their own columns
    const char *min_column = kind->two_handed ? "2handmindam" : "mindam";
    const char *max_column = kind->two_handed ? "2handmaxdam" : "maxdam";
    if (kind->weapon) {
        kind->min_damage     = DataTable_GetInt(items, row, min_column);
        kind->max_damage     = DataTable_GetInt(items, row, max_column);
        kind->strength_bonus = DataTable_GetInt(items, row, "StrBonus");
    }
    // TODO: Roll the defense of each item
    kind->defense = (DataTable_GetInt(items, row, "minac") + DataTable_GetInt(items, row, "maxac")) / 2;
    if (DataTable_GetInt(items, row, "stackable") != 0) {
        const int spawned = DataTable_GetInt(items, row, "spawnstack");
        kind->stack_size  = spawned > 0 ? spawned : DataTable_GetInt(items, row, "minstack");
    }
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
        }
        DataTable_Destroy(&items);
    }
    DataTable_Destroy(&types);
    LOG_DEBUG("%d kinds of items loaded", result->count);
    return result;
}

void ItemTable_Destroy(ItemTable **table) {
    if (*table == NULL) {
        return;
    }
    free((*table)->kinds);
    free(*table);
    *table = NULL;
}

const ItemKind *ItemTable_Find(const ItemTable *table, const char *code) {
    for (int i = 0; i < table->count; i++) {
        if (strcmp(table->kinds[i].code, code) == 0) {
            return &table->kinds[i];
        }
    }
    return NULL;
}
