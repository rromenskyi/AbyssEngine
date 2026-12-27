#ifndef ABYSS_GAME_MENU_H
#define ABYSS_GAME_MENU_H

#include <stdbool.h>
#include <stdint.h>

typedef enum GameMenuChoice { GAME_MENU_NOTHING, GAME_MENU_EXIT, GAME_MENU_RETURN } GameMenuChoice;

// Asks whether to save and leave the game or to go on
typedef struct GameMenu GameMenu;

GameMenu      *GameMenu_Create(const char *palette_name);
void           GameMenu_Destroy(GameMenu **menu);
bool           GameMenu_IsOpen(const GameMenu *menu); // The menu may be NULL
void           GameMenu_SetOpen(GameMenu *menu, bool open);
GameMenuChoice GameMenu_Update(GameMenu *menu, uint64_t delta); // Returns what was chosen just now
void           GameMenu_Draw(const GameMenu *menu);

#endif // ABYSS_GAME_MENU_H
