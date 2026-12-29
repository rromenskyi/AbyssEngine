#include "HeroTable.h"
#include "../types/DataTable.h"
#include "FileManager.h"
#include "Logging.h"
#include "ResourcePaths.h"
#include <stdlib.h>

#define MAX_FIRST_ITEMS 10

struct HeroTable {
    DataTable *stats;
    DataTable *experience;
};

static DataTable *HeroTable__ReadFile(const char *path) {
    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(path, &size);
    DataTable *result = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result);
    free(data);
    return result;
}

HeroTable *HeroTable_Create(void) {
    HeroTable *result = calloc(1, sizeof(HeroTable));
    FAIL_IF_NULL(result);
    result->stats      = HeroTable__ReadFile(TABLE_HERO_STATS);
    result->experience = HeroTable__ReadFile(TABLE_EXPERIENCE);
    return result;
}

void HeroTable_Destroy(HeroTable **table) {
    if (*table == NULL) {
        return;
    }
    DataTable_Destroy(&(*table)->stats);
    DataTable_Destroy(&(*table)->experience);
    free(*table);
    *table = NULL;
}

// What a level or a point of an attribute adds, the table has it in fourths
static int HeroTable__GetGain(const DataTable *stats, int row, const char *column, int count) {
    return count * DataTable_GetInt(stats, row, column) / 4;
}

HeroStats HeroTable_GetStats(const HeroTable *table, HeroClass hero_class, int level,
                             const int added[HERO_ATTRIBUTE_COUNT]) {
    static const char *const columns[HERO_ATTRIBUTE_COUNT] = {"str", "dex", "vit", "int"};
    const DataTable         *stats                         = table->stats;
    const int                row    = DataTable_FindRowByText(stats, "class", HeroClass_GetName(hero_class));
    const int                levels = level - 1;
    HeroStats                result = {.attack_bonus = DataTable_GetInt(stats, row, "ToHitFactor"),
                                       .block        = DataTable_GetInt(stats, row, "BlockFactor")};
    for (int i = 0; i < HERO_ATTRIBUTE_COUNT; i++) {
        result.attributes[i] = DataTable_GetInt(stats, row, columns[i]) + added[i];
    }
    result.life = DataTable_GetInt(stats, row, "vit") + DataTable_GetInt(stats, row, "hpadd") +
                  HeroTable__GetGain(stats, row, "LifePerLevel", levels) +
                  HeroTable__GetGain(stats, row, "LifePerVitality", added[HERO_ATTRIBUTE_VITALITY]);
    result.mana = DataTable_GetInt(stats, row, "int") + HeroTable__GetGain(stats, row, "ManaPerLevel", levels) +
                  HeroTable__GetGain(stats, row, "ManaPerMagic", added[HERO_ATTRIBUTE_ENERGY]);
    result.run_drain = DataTable_GetInt(stats, row, "RunDrain");
    result.stamina   = DataTable_GetInt(stats, row, "stamina") +
                     HeroTable__GetGain(stats, row, "StaminaPerLevel", levels) +
                     HeroTable__GetGain(stats, row, "StaminaPerVitality", added[HERO_ATTRIBUTE_VITALITY]);
    return result;
}

int64_t HeroTable_GetNextLevel(const HeroTable *table, HeroClass hero_class, int level) {
    char name[16];
    snprintf(name, sizeof(name), "%d", level);
    const int       row = DataTable_FindRowByText(table->experience, "Level", name);
    const long long result =
        strtoll(DataTable_GetString(table->experience, row, HeroClass_GetName(hero_class)), NULL, 10);
    return level >= HERO_LEVEL_MAX || result <= 0 ? INT64_MAX : result;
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
