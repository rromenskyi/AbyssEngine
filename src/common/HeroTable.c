#include "HeroTable.h"
#include "../types/DataTable.h"
#include "FileManager.h"
#include "Logging.h"
#include "ResourcePaths.h"
#include <stdlib.h>

#define MAX_FIRST_ITEMS 10

struct HeroTable {
    DataTable *stats;
};

HeroTable *HeroTable_Create(void) {
    HeroTable *result = calloc(1, sizeof(HeroTable));
    FAIL_IF_NULL(result);
    size_t   size;
    uint8_t *data = FileManager_ReadFile(TABLE_HERO_STATS, &size);
    result->stats = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result->stats);
    free(data);
    return result;
}

void HeroTable_Destroy(HeroTable **table) {
    if (*table == NULL) {
        return;
    }
    DataTable_Destroy(&(*table)->stats);
    free(*table);
    *table = NULL;
}

HeroStats HeroTable_GetStats(const HeroTable *table, HeroClass hero_class, int level) {
    const DataTable *stats  = table->stats;
    const int        row    = DataTable_FindRowByText(stats, "class", HeroClass_GetName(hero_class));
    const int        gained = level - 1;
    // The gains per level are in fourths
    return (HeroStats){
        .life = DataTable_GetInt(stats, row, "vit") + DataTable_GetInt(stats, row, "hpadd") +
                (gained * DataTable_GetInt(stats, row, "LifePerLevel") / 4),
        .mana = DataTable_GetInt(stats, row, "int") + (gained * DataTable_GetInt(stats, row, "ManaPerLevel") / 4),
        .stamina =
            DataTable_GetInt(stats, row, "stamina") + (gained * DataTable_GetInt(stats, row, "StaminaPerLevel") / 4),
    };
}

void HeroTable_AddFirstItems(const HeroTable *table, HeroClass hero_class, const ItemTable *items,
                             Inventory *inventory) {
    const int row = DataTable_FindRowByText(table->stats, "class", HeroClass_GetName(hero_class));
    for (int i = 1; i <= MAX_FIRST_ITEMS; i++) {
        char column[24];
        snprintf(column, sizeof(column), "item%d", i);
        const char     *code = DataTable_GetString(table->stats, row, column);
        const ItemKind *kind = ItemTable_Find(items, code);
        if (kind == NULL) {
            continue; // Unused columns hold a zero
        }
        snprintf(column, sizeof(column), "item%dloc", i);
        const int slot = ItemTable_FindSlot(DataTable_GetString(table->stats, row, column));
        snprintf(column, sizeof(column), "item%dcount", i);
        const int count = DataTable_GetInt(table->stats, row, column);

        HeroItem item = {.place = slot == NO_ITEM ? ITEM_PLACE_BACKPACK : ITEM_PLACE_EQUIPMENT, .x = slot};
        snprintf(item.code, sizeof(item.code), "%s", kind->code);
        item.quantity = kind->stack_size;
        for (int added = 0; added < count; added++) {
            if (!Inventory_Add(inventory, kind, &item)) {
                LOG_WARN("No room for the first '%s'", kind->code);
                break;
            }
        }
    }
}
