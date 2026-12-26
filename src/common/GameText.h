#ifndef ABYSS_GAME_TEXT_H
#define ABYSS_GAME_TEXT_H

// The names and texts of the game files
void GameText_CreateSingleton(void);
void GameText_DestroySingleton(void);

const char *GameText_Get(const char *key, const char *fallback); // Returns the fallback if there is no such text

#endif // ABYSS_GAME_TEXT_H
