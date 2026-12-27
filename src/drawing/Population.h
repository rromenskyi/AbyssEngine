#ifndef ABYSS_POPULATION_H
#define ABYSS_POPULATION_H

#include "LevelMap.h"

#define NOBODY (-1)

// The people, animals and objects that belong to a level
typedef struct Population Population;

// What can be opened like a chest
typedef enum ContainerKind {
    CONTAINER_CHEST,
    CONTAINER_BODY, // Somebody who died there
    CONTAINER_STASH // Something hidden, for example below a rock
} ContainerKind;

// Also blocks the subtiles below solid objects
Population *Population_Create(LevelMap *map, const char *palette_name, uint32_t seed);
// Puts closed chests on a level, the same ones for the same seed. They are out of the way of heroes who come from the
// start.
void   Population_AddChests(Population *population, LevelMap *map, int level_id, PathPoint start,
                            const char *palette_name, uint32_t seed);
void   Population_Destroy(Population **population);
void   Population_Update(Population *population, uint64_t delta);
size_t Population_GetCount(const Population *population);
void   Population_GetMapObjects(Population *population, MapObject *result); // Has room for all of them

// Returns the index of whoever or whatever with a name is at a world position, or NOBODY. Also stores where to put the
// name.
int         Population_FindAt(Population *population, int world_x, int world_y, int *name_x, int *name_y);
const char *Population_GetName(const Population *population, int index);
bool        Population_IsLight(const Population *population, int index); // A torch or a fire
int         Population_FindWaypoint(const Population *population);       // NOBODY if there is none
void        Population_LightWaypoint(Population *population, int index);
bool        Population_IsStash(const Population *population, int index);
bool        Population_IsChest(const Population *population, int index);
void        Population_OpenChest(Population *population, int index); // It has no name anymore, so nobody finds it again
int         Population_GetLevel(const Population *population);       // Of the area with the chests

// Lets somebody stand still for a moment and look at a position, in subtiles
void      Population_Hold(Population *population, int index, double x, double y);
PathPoint Population_GetSubtile(const Population *population, int index);

ContainerKind Population_GetContainer(const Population *population, int index); // Of a chest

#endif // ABYSS_POPULATION_H
