#include "GameSound.h"
#include "../common/FileManager.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../managers/AudioManager.h"
#include <stdlib.h>

DataTable *GameSound_LoadTable(void) {
    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(TABLE_SOUNDS, &size);
    DataTable *result = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result);
    free(data);
    return result;
}

GameSound GameSound_Find(const DataTable *table, const char *handle) {
    GameSound result = {.volume = 0};
    const int row    = DataTable_FindRowByText(table, "Handle", handle);
    if (row == DATA_TABLE_NOT_FOUND) {
        LOG_WARN("Unknown sound '%s'", handle);
        return result;
    }
    snprintf(result.path, sizeof(result.path), SOUND_PATH, DataTable_GetString(table, row, "FileName"));
    if (!FileManager_FileExists(result.path)) {
        snprintf(result.path, sizeof(result.path), SPEECH_PATH, DataTable_GetString(table, row, "FileName"));
    }
    for (char *ch = result.path; *ch != '\0'; ch++) {
        *ch = *ch == '\\' ? '/' : *ch;
    }
    result.volume = (float)SDL_clamp(DataTable_GetInt(table, row, "Volume"), 0, 255) / 255.0F;
    return result;
}

void GameSound_Play(const GameSound *sound) {
    if (sound->path[0] != '\0') {
        AudioManager_PlaySound(sound->path, sound->volume);
    }
}
