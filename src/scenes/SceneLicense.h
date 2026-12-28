#ifndef ABYSS_SCENE_LICENSE_H
#define ABYSS_SCENE_LICENSE_H

#include "Scene.h"

void *License_Create(void);
void  License_Render(void *scene_ref);
void  License_Update(void *scene_ref, uint64_t delta);
void  License_Free(void **scene_ref);

DESCRIBE_SCENE_CALLBACKS(License);

void License_SetNext(Scene *scene); // Shown afterwards

#endif // ABYSS_SCENE_LICENSE_H
