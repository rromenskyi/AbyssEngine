#undef NDEBUG
#include "../src/common/HeroPace.h"
#include <assert.h>
#include <math.h>

int main(void) {
    assert(HeroPace_GetSpeed(false, 0) == HERO_WALK_SPEED && HeroPace_GetSpeed(true, 0) == HERO_RUN_SPEED);
    assert(fabs(HeroPace_GetSpeed(true, 50) - (HERO_RUN_SPEED * 1.5)) < 0.001);
    assert(HeroPace_GetSpeed(true, -200) > 0); // Nobody goes backwards
    for (int i = 0; i < HERO_CLASS_COUNT; i++) {
        const HeroClass hero_class = (HeroClass)i;
        const double    slow       = HeroPace_GetRate(hero_class, true, HERO_RUN_SPEED);
        const double    fast       = HeroPace_GetRate(hero_class, true, HERO_RUN_SPEED * 1.4);
        const double    walk       = HeroPace_GetRate(hero_class, false, HERO_WALK_SPEED);
        assert(walk > 0.8 && walk < 2.5 && HeroPace_GetRate(hero_class, false, HERO_WALK_SPEED * 0.9) < walk);
        assert(slow > 0.5 && slow < 1.6);
        assert(fabs((fast / slow) - 1.4) < 0.001); // The feet follow the bonus
        assert(HeroPace_GetRate(hero_class, true, 1000) < 3 && HeroPace_GetRate(hero_class, true, 0) > 0);
    }
    assert(HeroPace_GetRate(HERO_CLASS_NECROMANCER, true, HERO_RUN_SPEED) < 0.7);
    assert(HeroPace_GetRate(HERO_CLASS_NECROMANCER, false, HERO_WALK_SPEED) > 1.4);
    return 0;
}
