#ifndef ABYSS_SCENE_DEVICES_H
#define ABYSS_SCENE_DEVICES_H

#include "Scene.h"

// Connects the devices of the player, so that they have the same heroes, and brings back deleted ones
void *Devices_Create(void);
void  Devices_Render(void *scene_ref);
void  Devices_Update(void *scene_ref, uint64_t delta);
void  Devices_Free(void **scene_ref);

DESCRIBE_SCENE_CALLBACKS(Devices);

#endif // ABYSS_SCENE_DEVICES_H
