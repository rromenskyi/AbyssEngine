#include "HeroPace.h"

#define MIN_SPEED 1.0
#define MIN_RATE  0.5
#define MAX_RATE  2.5

// Subtiles per second at which those who walk move as fast as in the game files. Their steps are so short that feet
// which never slide would have to hurry, so this is for about five calm steps per second, whatever the class.
static const double walk_speeds[HERO_CLASS_COUNT] = {
    [HERO_CLASS_AMAZON] = 7.5,    [HERO_CLASS_ASSASSIN] = 7.5, [HERO_CLASS_NECROMANCER] = 7.5,
    [HERO_CLASS_BARBARIAN] = 7.5, [HERO_CLASS_PALADIN] = 6.7,  [HERO_CLASS_SORCERESS] = 7.5,
    [HERO_CLASS_DRUID] = 3.75};

// Subtiles per second at which the feet of those who run stay where they touch the ground, measured on the images
static const double run_speeds[HERO_CLASS_COUNT] = {
    [HERO_CLASS_AMAZON] = 15.2,    [HERO_CLASS_ASSASSIN] = 15.7, [HERO_CLASS_NECROMANCER] = 16.3,
    [HERO_CLASS_BARBARIAN] = 10.7, [HERO_CLASS_PALADIN] = 11.0,  [HERO_CLASS_SORCERESS] = 13.3,
    [HERO_CLASS_DRUID] = 7.4};

double HeroPace_GetSpeed(bool running, int bonus) {
    const double speed = (running ? HERO_RUN_SPEED : HERO_WALK_SPEED) * (100 + bonus) / 100.0;
    return speed < MIN_SPEED ? MIN_SPEED : speed;
}

double HeroPace_GetRate(HeroClass hero_class, bool running, double speed) {
    const double rate = speed / (running ? run_speeds : walk_speeds)[hero_class];
    return rate < MIN_RATE ? MIN_RATE : (rate > MAX_RATE ? MAX_RATE : rate);
}
