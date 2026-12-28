#ifndef ABYSS_SCENE_MULTIPLAYER_H
#define ABYSS_SCENE_MULTIPLAYER_H

#include "Scene.h"

// Starts a game for others, or finds the game of somebody else. The hero was set before with Game_SetHero.
void *Multiplayer_Create(void);
void  Multiplayer_Render(void *scene_ref);
void  Multiplayer_Update(void *scene_ref, uint64_t delta);
void  Multiplayer_Free(void **scene_ref);

DESCRIBE_SCENE_CALLBACKS(Multiplayer);

// Does it at once when the scene is shown for the first time, without asking. The address is NULL for a new game.
void Multiplayer_SetRequest(const char *address);

#endif // ABYSS_SCENE_MULTIPLAYER_H
