#ifndef ABYSS_HERO_STAMP_H
#define ABYSS_HERO_STAMP_H

#include <stdbool.h>
#include <stdint.h>

#define HERO_STAMP_MAX_DEVICES 32

// How often each device has saved a hero. Clocks may be wrong, but this tells which of two copies goes on from the
// other one.
typedef struct HeroStamp {
    int      count;
    uint32_t devices[HERO_STAMP_MAX_DEVICES];
    uint32_t saves[HERO_STAMP_MAX_DEVICES];
} HeroStamp;

typedef enum HeroStampOrder {
    HERO_STAMP_SAME,
    HERO_STAMP_OLDER, // The second one goes on from the first one
    HERO_STAMP_NEWER,
    HERO_STAMP_SPLIT // Both have something that the other one does not have
} HeroStampOrder;

// One more save of that device. Without room for it the one with the fewest saves is forgotten, which at worst makes
// two copies look split.
void HeroStamp_Count(HeroStamp *stamp, uint32_t device);

// Sets the number of saves of a device. Returns false without room, or if the device is there already.
bool HeroStamp_Add(HeroStamp *stamp, uint32_t device, uint32_t saves);

HeroStampOrder HeroStamp_Compare(const HeroStamp *first, const HeroStamp *second);
HeroStamp      HeroStamp_Merge(const HeroStamp *first, const HeroStamp *second); // Is not older than any of both

#endif // ABYSS_HERO_STAMP_H
