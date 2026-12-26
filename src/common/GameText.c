#include "GameText.h"
#include "../types/StringTable.h"
#include "FileManager.h"
#include "Logging.h"
#include "ResourcePaths.h"
#include <stdlib.h>

#define TABLE_COUNT 3

static StringTable *tables[TABLE_COUNT]; // Those that were not loaded are NULL

void GameText_CreateSingleton(void) {
    // Later releases replace texts of earlier ones
    static const char *const paths[TABLE_COUNT] = {STRINGS_PATCH, STRINGS_EXPANSION, STRINGS_CLASSIC};
    for (int i = 0; i < TABLE_COUNT; i++) {
        if (!FileManager_FileExists(paths[i])) {
            LOG_WARN("Missing texts '%s'", paths[i]);
            continue;
        }
        size_t   size;
        uint8_t *data = FileManager_ReadFile(paths[i], &size);
        tables[i]     = StringTable_Parse(data, size);
        free(data);
        if (tables[i] == NULL) {
            LOG_ERROR("Invalid texts '%s'", paths[i]);
        }
    }
}

void GameText_DestroySingleton(void) {
    for (int i = 0; i < TABLE_COUNT; i++) {
        StringTable_Destroy(&tables[i]);
    }
}

const char *GameText_Get(const char *key, const char *fallback) {
    for (int i = 0; i < TABLE_COUNT; i++) {
        const char *result = tables[i] == NULL ? NULL : StringTable_Find(tables[i], key);
        if (result != NULL && result[0] != '\0') {
            return result;
        }
    }
    return fallback;
}
