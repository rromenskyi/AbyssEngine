#ifndef ABYSS_MESA_H
#define ABYSS_MESA_H

#include "Wilderness.h"

// The plains in front of hell, islands of rock between the fortress and the river of flame
typedef enum MesaKind {
    MESA_OUTER_STEPPES, // The stairs of the fortress are in the west
    MESA_PLAINS,
    MESA_CITY,
    MESA_SANCTUARY, // Of Diablo, behind the river. It is the same for everybody
    MESA_KIND_COUNT
} MesaKind;

// The first pass leads back, the second one onward. The goal is the most important place, and there are no roads.
void Mesa_Generate(Wilderness *result, MesaKind kind, uint32_t seed);

WildernessSide Mesa_GetWayOn(MesaKind kind, uint32_t seed); // The side with the second pass

#endif // ABYSS_MESA_H
