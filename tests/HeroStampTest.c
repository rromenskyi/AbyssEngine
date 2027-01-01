#undef NDEBUG
#include "../src/common/HeroStamp.h"
#include <assert.h>

int main(void) {
    HeroStamp mac  = {0};
    HeroStamp ipad = {0};
    assert(HeroStamp_Compare(&mac, &ipad) == HERO_STAMP_SAME);
    HeroStamp_Count(&mac, 1);
    HeroStamp_Count(&mac, 1);
    assert(HeroStamp_Compare(&mac, &ipad) == HERO_STAMP_NEWER && HeroStamp_Compare(&ipad, &mac) == HERO_STAMP_OLDER);

    // The other device goes on
    ipad = mac;
    HeroStamp_Count(&ipad, 2);
    assert(HeroStamp_Compare(&mac, &ipad) == HERO_STAMP_OLDER);

    // Both were played
    HeroStamp_Count(&mac, 1);
    assert(HeroStamp_Compare(&mac, &ipad) == HERO_STAMP_SPLIT && HeroStamp_Compare(&ipad, &mac) == HERO_STAMP_SPLIT);
    HeroStamp chosen = HeroStamp_Merge(&mac, &ipad);
    HeroStamp_Count(&chosen, 2);
    assert(HeroStamp_Compare(&chosen, &mac) == HERO_STAMP_NEWER);
    assert(HeroStamp_Compare(&chosen, &ipad) == HERO_STAMP_NEWER);

    assert(!HeroStamp_Add(&mac, 1, 5) && !HeroStamp_Add(&mac, 9, 0) && HeroStamp_Add(&mac, 9, 4));

    // Too many devices never make an old copy look like a new one
    HeroStamp full = {0};
    for (uint32_t i = 1; i <= HERO_STAMP_MAX_DEVICES; i++) {
        assert(HeroStamp_Add(&full, i, 100 + i));
    }
    const HeroStamp before = full;
    assert(!HeroStamp_Add(&full, 99, 1));
    HeroStamp_Count(&full, 99);
    assert(full.count == HERO_STAMP_MAX_DEVICES && HeroStamp_Compare(&full, &before) == HERO_STAMP_SPLIT);
    return 0;
}
