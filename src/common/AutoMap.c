#include "AutoMap.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_IMAGES  4
#define ANY         (-1)
#define KIND_LENGTH 31

typedef struct Rule {
    char kind[KIND_LENGTH + 1];
    int  orientation;
    int  main_index;
    int  first; // Range of the sub index, ANY for no limit
    int  last;
    int  images[MAX_IMAGES];
    int  image_count;
} Rule;

struct AutoMap {
    Rule *rules;
    int   count;
};

static int AutoMap__GetOrientation(const char *name) {
    // In the order of the orientations of the tiles
    static const char *const names[] = {"fl",  "wl",  "wr", "wtlr", "wtll", "wtr", "wbl", "wbr", "wld", "wrd",
                                        "wle", "wre", "co", "sh",   "tr",   "rf",  "ld",  "rd",  "fd",  "fi"};
    for (int i = 0; i < (int)(sizeof(names) / sizeof(names[0])); i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return ANY;
}

AutoMap *AutoMap_Create(const DataTable *table) {
    const int rows   = DataTable_GetRowCount(table);
    AutoMap  *result = calloc(1, sizeof(AutoMap));
    if (result == NULL || (result->rules = calloc((size_t)rows + 1, sizeof(Rule))) == NULL) {
        free(result);
        return NULL;
    }
    for (int row = 0; row < rows; row++) {
        Rule rule = {.orientation = AutoMap__GetOrientation(DataTable_GetString(table, row, "TileName")),
                     .main_index  = DataTable_GetInt(table, row, "Style"),
                     .first       = DataTable_GetInt(table, row, "StartSequence"),
                     .last        = DataTable_GetInt(table, row, "EndSequence")};
        snprintf(rule.kind, sizeof(rule.kind), "%s", DataTable_GetString(table, row, "LevelName"));
        for (int i = 0; i < MAX_IMAGES; i++) {
            char column[8];
            snprintf(column, sizeof(column), "Cel%d", i + 1);
            const int image = DataTable_GetInt(table, row, column);
            if (DataTable_GetString(table, row, column)[0] != '\0' && image >= 0) {
                rule.images[rule.image_count++] = image;
            }
        }
        if (rule.orientation != ANY) {
            result->rules[result->count++] = rule;
        }
    }
    return result;
}

void AutoMap_Destroy(AutoMap **map) {
    if (*map == NULL) {
        return;
    }
    free((*map)->rules);
    free(*map);
    *map = NULL;
}

int AutoMap_Find(const AutoMap *map, const char *kind, int orientation, int main_index, int sub_index,
                 uint32_t random) {
    for (int i = 0; i < map->count; i++) {
        const Rule *rule = &map->rules[i];
        if (rule->orientation == orientation && rule->main_index == main_index &&
            (rule->first == ANY || sub_index >= rule->first) && (rule->last == ANY || sub_index <= rule->last) &&
            strcmp(rule->kind, kind) == 0) {
            return rule->image_count == 0 ? AUTO_MAP_NOTHING : rule->images[random % (uint32_t)rule->image_count];
        }
    }
    return AUTO_MAP_NOTHING;
}
