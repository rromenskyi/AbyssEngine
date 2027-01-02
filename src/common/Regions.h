#ifndef ABYSS_REGIONS_H
#define ABYSS_REGIONS_H

#include "HeroSave.h"
#include "Wilderness.h"
#include <stdbool.h>

#define REGION_GUARDS 3

// What the tables of the game do not tell about a level
typedef struct Region {
    int         level;
    const char *unique;                        // A monster everybody finds there, or NULL
    bool        has_home;                      // It lives where the road ends
    int         passes[WILDERNESS_MAX_PASSES]; // The levels behind the edges of the map, in the order of the passes
    const char *guards[REGION_GUARDS];         // More unique monsters around the place where the first one lives
    unsigned    inhabitant; // The number of the unique monster in the layouts, it lives there. Or zero
    const char *boss;       // Or a class in the table of monsters, for those that are not in the one of unique monsters
    int         quest;      // One more than the quest that is done after all of them died, or zero
} Region;

// Levels without an entry have no unique monster and no passes. Never returns NULL.
const Region *Regions_Find(int level);

// Where levels with a single layout touch others, in the order of their passes. Returns NULL without such an edge.
const WildernessPass *Regions_GetEdge(int level, int pass);

// The number of the pass that leads from one level to another, or -1
int Regions_FindPass(int level, int other);

#endif // ABYSS_REGIONS_H
