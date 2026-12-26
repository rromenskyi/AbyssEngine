#ifndef ABYSS_POPULATION_H
#define ABYSS_POPULATION_H

#include "LevelMap.h"

// The people, animals and objects that belong to a level
typedef struct Population Population;

// Also blocks the subtiles below solid objects
Population *Population_Create(LevelMap *map, const char *palette_name, uint32_t seed);
void        Population_Destroy(Population **population);
void        Population_Update(Population *population, uint64_t delta);
size_t      Population_GetCount(const Population *population);
void        Population_GetMapObjects(Population *population, MapObject *result); // Has room for all of them

// Returns the name of whoever is at a world position, or NULL. Also stores where to put the name.
const char *Population_FindName(Population *population, int world_x, int world_y, int *name_x, int *name_y);

#endif // ABYSS_POPULATION_H
