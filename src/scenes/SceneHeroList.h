#ifndef ABYSS_SCENE_HEROLIST_H
#define ABYSS_SCENE_HEROLIST_H

#include "Scene.h"

DESCRIBE_SCENE_CALLBACKS(HeroList);

void *HeroList_Create(void);
void  HeroList_Render(void *scene_ref);
void  HeroList_Update(void *scene_ref, uint64_t delta);
void  HeroList_Free(void **scene_ref);

void HeroList_SetNext(Scene *scene); // Shown after a hero was chosen

#endif // ABYSS_SCENE_HEROLIST_H
