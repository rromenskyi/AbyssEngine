#ifndef ABYSS_GAME_SOUND_H
#define ABYSS_GAME_SOUND_H

#include "../types/DataTable.h"
#include <stdbool.h>
#include <stddef.h>

// A short sound as described by the sound table of the game
typedef struct GameSound {
    char  path[128]; // Empty if there is no such sound
    float volume;
} GameSound;

DataTable *GameSound_LoadTable(void);
GameSound  GameSound_Find(const DataTable *table, const char *handle);

// Finds all variants of a sound, whose handles end with numbers from one on. Returns how many there are.
int GameSound_FindAll(const DataTable *table, const char *handle, GameSound *result, int max);
// Finds the file of the music for a row of the table of sound environments. Returns false if there is none.
bool GameSound_FindMusic(const DataTable *table, int environment, char *path, size_t size);
void GameSound_Play(const GameSound *sound);

#endif // ABYSS_GAME_SOUND_H
