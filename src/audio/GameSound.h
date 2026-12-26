#ifndef ABYSS_GAME_SOUND_H
#define ABYSS_GAME_SOUND_H

#include "../types/DataTable.h"

// A short sound as described by the sound table of the game
typedef struct GameSound {
    char  path[128]; // Empty if there is no such sound
    float volume;
} GameSound;

DataTable *GameSound_LoadTable(void);
GameSound  GameSound_Find(const DataTable *table, const char *handle);
void       GameSound_Play(const GameSound *sound);

#endif // ABYSS_GAME_SOUND_H
