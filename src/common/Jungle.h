#ifndef ABYSS_JUNGLE_H
#define ABYSS_JUNGLE_H

#include "Wilderness.h"

// The way from the docks of Kurast to the temple of Travincal, always to the north
typedef enum JungleKind {
    JUNGLE_SPIDER_FOREST, // The gate of the town is in the south
    JUNGLE_GREAT_MARSH,
    JUNGLE_FLAYER,
    JUNGLE_LOWER_KURAST, // The city begins
    JUNGLE_BAZAAR,
    JUNGLE_UPPER_KURAST,
    JUNGLE_CAUSEWAY,
    JUNGLE_TRAVINCAL,
    JUNGLE_KIND_COUNT
} JungleKind;

// The first pass leads back to the south, the second one onward. The waypoint is only set if no layout has one.
void Jungle_Generate(Wilderness *result, JungleKind kind, uint32_t seed);

// The column where the river leaves a level of the jungle in the north, zero or one
int Jungle_GetRiver(JungleKind kind, uint32_t seed);

#endif // ABYSS_JUNGLE_H
