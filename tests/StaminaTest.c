#undef NDEBUG
#include "../src/common/Stamina.h"
#include <assert.h>

static double run_until_tired(Stamina *stamina, double max) {
    double time = 0;
    while (!stamina->tired) {
        Stamina_Update(stamina, max, 20, STAMINA_USE_RUN, 0.1);
        time += 0.1;
        assert(time < 1000);
    }
    return time;
}

int main(void) {
    Stamina stamina;
    Stamina_Fill(&stamina, 80);
    assert(stamina.amount == 80 && !stamina.tired);
    const double time = run_until_tired(&stamina, 80);
    assert(time > 20 && time < 60 && stamina.amount == 0);

    // It takes a moment until running is possible again, and rest is faster than walking
    Stamina walker = stamina;
    Stamina_Update(&stamina, 80, 20, STAMINA_USE_REST, 1);
    Stamina_Update(&walker, 80, 20, STAMINA_USE_WALK, 1);
    assert(stamina.tired && walker.tired && stamina.amount > walker.amount && walker.amount > 0);
    Stamina_Update(&stamina, 80, 20, STAMINA_USE_REST, 2);
    assert(!stamina.tired);
    Stamina_Update(&stamina, 80, 20, STAMINA_USE_REST, 1000);
    assert(stamina.amount == 80);

    // Strong heroes run longer, and nobody gets tired for a while after a potion
    Stamina_Fill(&stamina, 160);
    assert(run_until_tired(&stamina, 160) > time * 1.9);
    Stamina_Drink(&stamina, 80);
    Stamina_Update(&stamina, 80, 20, STAMINA_USE_RUN, 10);
    assert(stamina.amount == 80 && !stamina.tired);
    assert(run_until_tired(&stamina, 80) > time + 15);

    // Only the time after the potion counts, however long a step is
    Stamina_Drink(&stamina, 80);
    Stamina_Update(&stamina, 80, 20, STAMINA_USE_RUN, 40);
    assert(stamina.amount > 50 && stamina.amount < 60);

    // Less room after something was taken off
    Stamina_Fill(&stamina, 80);
    Stamina_Update(&stamina, 40, 20, STAMINA_USE_REST, 0.1);
    assert(stamina.amount == 40);
    return 0;
}
