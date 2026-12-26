#ifndef ABYSS_SCENE_SELECTHERO_H
#define ABYSS_SCENE_SELECTHERO_H

#include "Scene.h"

DESCRIBE_SCENE_CALLBACKS(SelectHero);

void *SelectHero_Create(void);
void  SelectHero_Render(void *scene_ref);
void  SelectHero_Update(void *scene_ref, uint64_t delta);
void  SelectHero_Free(void **scene_ref);

#endif // ABYSS_SCENE_SELECTHERO_H
