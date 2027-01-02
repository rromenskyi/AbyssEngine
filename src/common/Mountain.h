#ifndef ABYSS_MOUNTAIN_H
#define ABYSS_MOUNTAIN_H

#include "Wilderness.h"

// The way up to Mount Arreat, between cliffs in the north and west and a ravine in the south and east
typedef enum MountainKind {
    MOUNTAIN_SIEGE, // A long battlefield, the town is in the east
    MOUNTAIN_HIGHLANDS,
    MOUNTAIN_PLATEAU, // A cave leads on
    MOUNTAIN_TUNDRA,  // Between two caves, covered with snow
    MOUNTAIN_KIND_COUNT
} MountainKind;

// The first pass leads back, the second one onward, as long as there is no cave instead
void Mountain_Generate(Wilderness *result, MountainKind kind, uint32_t seed);

WildernessSide Mountain_GetWayOn(MountainKind kind, uint32_t seed); // North or west, the siege always goes west

#endif // ABYSS_MOUNTAIN_H
