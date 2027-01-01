#ifndef ABYSS_DESERT_H
#define ABYSS_DESERT_H

#include "Wilderness.h"

// The wilderness of the second act. The levels follow each other from the gate of the town, and every hero finds the
// way on at another side.
typedef enum DesertKind {
    DESERT_ROCKY_WASTE, // The gate of the town is in the east
    DESERT_DRY_HILLS,
    DESERT_FAR_OASIS,
    DESERT_LOST_CITY,
    DESERT_VALLEY_OF_SNAKES,
    DESERT_CANYON, // Has no passes, only portals lead there
    DESERT_KIND_COUNT
} DesertKind;

// The first pass leads back, the second one onward. The waypoint of the result is where one can stand, and the goal is
// the most important place of the level. There are no roads.
void Desert_Generate(Wilderness *result, DesertKind kind, uint32_t seed);

WildernessSide Desert_GetWayOn(DesertKind kind, uint32_t seed); // The side with the second pass

#endif // ABYSS_DESERT_H
