#ifndef ABYSS_GAME_PANELS_H
#define ABYSS_GAME_PANELS_H

#include "../common/Combat.h"
#include "../common/HeroSave.h"
#include <stdint.h>

// The control panel at the bottom of the screen, the inventory and the stash. Takes care of the items, the life and the
// experience of the hero.
typedef struct GamePanels GamePanels;

// New heroes get their first items. Changes are written to the file of the hero.
GamePanels *GamePanels_Create(const HeroSave *hero, const char *palette_name);
void        GamePanels_Destroy(GamePanels **panels); // Saves the items
void        GamePanels_Update(GamePanels *panels, uint64_t delta);
void        GamePanels_Draw(GamePanels *panels); // Call this last, it also draws the item in the hand

bool GamePanels_IsMouseOver(const GamePanels *panels); // The mouse is not over the map
void GamePanels_OpenStash(GamePanels *panels);
bool GamePanels_Close(GamePanels *panels);               // Returns false if nothing was open
int  GamePanels_GetViewCenter(const GamePanels *panels); // The middle of the visible part of the map
void GamePanels_ToggleRunning(GamePanels *panels);
bool GamePanels_IsRunning(const GamePanels *panels);

Fighter GamePanels_GetFighter(const GamePanels *panels); // The hero with everything that is equipped
void    GamePanels_TakeDamage(GamePanels *panels, int damage);
bool    GamePanels_IsDead(const GamePanels *panels);
int     GamePanels_GetMaxLife(const GamePanels *panels);
void    GamePanels_Revive(GamePanels *panels);
void    GamePanels_AddExperience(GamePanels *panels, int experience, int monster_level);

#endif // ABYSS_GAME_PANELS_H
