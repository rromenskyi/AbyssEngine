#ifndef ABYSS_SCENE_GAME_H
#define ABYSS_SCENE_GAME_H

#include "../common/HeroSave.h"
#include "../drawing/MapPanel.h"
#include "Scene.h"

DESCRIBE_SCENE_CALLBACKS(Game);

// Sets the hero to play with, call this before switching to the scene
void Game_SetHero(const HeroSave *hero);

void *Game_Create(void);
void  Game_Render(void *scene_ref);
void  Game_Update(void *scene_ref, uint64_t delta);
void  Game_Free(void **scene_ref);

#endif // ABYSS_SCENE_GAME_H
