#include "GameSound.h"
#include "../common/FileManager.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../managers/AudioManager.h"
#include <stdlib.h>
#include <string.h>

#define SILENCE "none.wav" // The table is full of these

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

int GameSound_FindAll(const DataTable *table, const char *handle, GameSound *result, int max) {
    int count = 0;
    for (int i = 1; i <= max; i++) {
        char variant[96];
        snprintf(variant, sizeof(variant), "%s_%d", handle, i);
        const int row = DataTable_FindRowByText(table, "Handle", variant);
        if (row == DATA_TABLE_NOT_FOUND) {
            break;
        }
        if (strcmp(DataTable_GetString(table, row, "FileName"), SILENCE) != 0) {
            result[count++] = GameSound_Find(table, variant);
        }
    }
    if (count == 0 && DataTable_FindRowByText(table, "Handle", handle) != DATA_TABLE_NOT_FOUND) {
        result[count++] = GameSound_Find(table, handle);
    }
    return count;
}

bool GameSound_FindMusic(const DataTable *table, int environment, char *path, size_t size) {
    size_t     length;
    uint8_t   *data   = FileManager_ReadFile(TABLE_SOUND_PLACES, &length);
    DataTable *places = DataTable_Parse((const char *)data, length);
    FAIL_IF_NULL(places);
    free(data);
    const int song = DataTable_GetInt(places, DataTable_FindRow(places, "Index", environment), "Song");
    const int row  = DataTable_FindRow(table, "Index", song);
    DataTable_Destroy(&places);
    if (song <= 0 || row == DATA_TABLE_NOT_FOUND) {
        return false;
    }
    snprintf(path, size, MUSIC_PATH, DataTable_GetString(table, row, "FileName"));
    for (char *ch = path; *ch != '\0'; ch++) {
        *ch = *ch == '\\' ? '/' : *ch;
    }
    return FileManager_FileExists(path);
}

void GameSound_Play(const GameSound *sound) {
    if (sound->path[0] != '\0') {
        AudioManager_PlaySound(sound->path, sound->volume);
    }
}
