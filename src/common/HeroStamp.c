#include "HeroStamp.h"

static uint32_t HeroStamp__Get(const HeroStamp *stamp, uint32_t device) {
    for (int i = 0; i < stamp->count; i++) {
        if (stamp->devices[i] == device) {
            return stamp->saves[i];
        }
    }
    return 0;
}

static void HeroStamp__Set(HeroStamp *stamp, uint32_t device, uint32_t saves) {
    int index = 0;
    while (index < stamp->count && stamp->devices[index] != device) {
        index++;
    }
    if (index == HERO_STAMP_MAX_DEVICES) {
        index = 0;
        for (int i = 1; i < HERO_STAMP_MAX_DEVICES; i++) {
            index = stamp->saves[i] < stamp->saves[index] ? i : index;
        }
    } else if (index == stamp->count) {
        stamp->count++;
    }
    stamp->devices[index] = device;
    stamp->saves[index]   = saves;
}

void HeroStamp_Count(HeroStamp *stamp, uint32_t device) {
    HeroStamp__Set(stamp, device, HeroStamp__Get(stamp, device) + 1);
}

bool HeroStamp_Add(HeroStamp *stamp, uint32_t device, uint32_t saves) {
    if (stamp->count >= HERO_STAMP_MAX_DEVICES || saves == 0 || HeroStamp__Get(stamp, device) != 0) {
        return false;
    }
    HeroStamp__Set(stamp, device, saves);
    return true;
}

// Whether the first one has saves that the second one does not know
static bool HeroStamp__HasMore(const HeroStamp *first, const HeroStamp *second) {
    for (int i = 0; i < first->count; i++) {
        if (first->saves[i] > HeroStamp__Get(second, first->devices[i])) {
            return true;
        }
    }
    return false;
}

HeroStampOrder HeroStamp_Compare(const HeroStamp *first, const HeroStamp *second) {
    const bool newer = HeroStamp__HasMore(first, second);
    const bool older = HeroStamp__HasMore(second, first);
    return newer ? (older ? HERO_STAMP_SPLIT : HERO_STAMP_NEWER) : (older ? HERO_STAMP_OLDER : HERO_STAMP_SAME);
}

HeroStamp HeroStamp_Merge(const HeroStamp *first, const HeroStamp *second) {
    HeroStamp result = *first;
    for (int i = 0; i < second->count; i++) {
        if (second->saves[i] > HeroStamp__Get(&result, second->devices[i])) {
            HeroStamp__Set(&result, second->devices[i], second->saves[i]);
        }
    }
    return result;
}
