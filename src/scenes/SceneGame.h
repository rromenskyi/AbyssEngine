#ifndef ABYSS_SCENE_GAME_H
#define ABYSS_SCENE_GAME_H

#include "../common/HeroSave.h"
#include "../common/Network.h"
#include "../drawing/MapPanel.h"
#include "Scene.h"

DESCRIBE_SCENE_CALLBACKS(Game);

// Sets the hero to play with, call this before switching to the scene
void       Game_SetHero(const HeroSave *hero);
Difficulty Game_GetDifficulty(void);
bool       Game_SetDifficulty(Difficulty difficulty); // Of the hero. Returns false if it is not open yet

// Plays together with others, call this after setting the hero. The game destroys the network at its end. Without it
// the hero is alone.
void        Game_SetNetwork(Network *network);
SessionHero Game_GetSessionHero(void); // How the hero is introduced to others
uint32_t    Game_GetHeroSeed(void);    // Of the world of the hero

void *Game_Create(void);
void  Game_Render(void *scene_ref);
void  Game_Update(void *scene_ref, uint64_t delta);
void  Game_Free(void **scene_ref);

#endif // ABYSS_SCENE_GAME_H
