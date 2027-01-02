#ifndef ABYSS_HERO_PACE_H
#define ABYSS_HERO_PACE_H

#include "HeroSave.h"

#define HERO_WALK_SPEED 6 // Subtiles per second, our own choice
#define HERO_RUN_SPEED  11

// The speed on the map. The bonus of skills and items is in percent.
double HeroPace_GetSpeed(bool running, int bonus);

// How fast the images of somebody with this speed have to change, so that the feet do not slide. One is the speed of
// the game files.
double HeroPace_GetRate(HeroClass hero_class, bool running, double speed);

#endif // ABYSS_HERO_PACE_H
