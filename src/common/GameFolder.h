#ifndef ABYSS_GAME_FOLDER_H
#define ABYSS_GAME_FOLDER_H

#include <stdbool.h>
#include <stddef.h>

#define GAME_ARCHIVE_COUNT  10
#define GAME_ARCHIVE_LENGTH 32

typedef enum GameFolderState {
    GAME_FOLDER_STATE_COMPLETE,
    GAME_FOLDER_STATE_EMPTY,        // Nothing of the game
    GAME_FOLDER_STATE_NO_EXPANSION, // Only the first game
    GAME_FOLDER_STATE_REMASTER,     // Diablo II: Resurrected, whose files are different
    GAME_FOLDER_STATE_INCOMPLETE    // Some archives are missing or damaged
} GameFolderState;

// What a folder contains. The archives have the names they really have, in the order in which files are looked for;
// those that are missing have the usual name.
typedef struct GameFolder {
    GameFolderState state;
    char            archives[GAME_ARCHIVE_COUNT][GAME_ARCHIVE_LENGTH];
    bool            found[GAME_ARCHIVE_COUNT];
} GameFolder;

void GameFolder_Read(GameFolder *result, const char *path);

// Fills the place of the game into a template of the configuration file. The caller frees the text. Returns NULL if the
// path cannot be written into such a file.
char *GameFolder_CreateConfiguration(const GameFolder *folder, const char *path, const char *template_text);

#endif // ABYSS_GAME_FOLDER_H
