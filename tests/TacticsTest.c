#undef NDEBUG
#include "../src/common/Tactics.h"
#include <assert.h>
#include <math.h>

static void test_sides(void) {
    assert(Tactics_GetSide(1, 0) == 0 && Tactics_GetSide(0, 1) == 2);
    assert(Tactics_GetSide(-1, 0) == 4 && Tactics_GetSide(0, -1) == 6);
    assert(Tactics_GetSide(-1, -0.001) == 4 && Tactics_GetSide(1, -0.001) == 0);
    assert(Tactics_GetSide(0, 0) >= 0 && Tactics_GetSide(0, 0) < TACTICS_SIDES);
}

static void test_choice(void) {
    int taken[TACTICS_SIDES] = {0};
    assert(Tactics_ChooseSide(3, taken) == 3); // The shortest way, if nobody is there
    // A pack that comes from one direction surrounds the target
    for (int i = 0; i < TACTICS_SIDES; i++) {
        taken[Tactics_ChooseSide(0, taken)]++;
    }
    int used = 0;
    for (int i = 0; i < TACTICS_SIDES; i++) {
        assert(taken[i] <= 3);
        used += taken[i] > 0;
    }
    assert(used >= 4 && taken[1] > 0 && taken[7] > 0);
}

static void test_steps(void) {
    const TacticsPoint target = {10, 20};
    const TacticsPoint close  = Tactics_GetStep(target, 0, 0, 1.5, 4);
    assert(fabs(close.x - 11.5) < 0.001 && fabs(close.y - 20) < 0.001);
    // Nobody runs through the target to get behind it
    for (int side = 1; side < TACTICS_SIDES; side++) {
        int own = 0;
        for (int step = 0; own != side; step++) {
            const TacticsPoint next = Tactics_GetStep(target, own, side, 1.5, 4);
            assert(step < TACTICS_SIDES / 2 && fabs(hypot(next.x - target.x, next.y - target.y) - 4) < 0.001);
            own = Tactics_GetSide(next.x - target.x, next.y - target.y);
        }
    }
}

int main(void) {
    test_sides();
    test_choice();
    test_steps();
    return 0;
}
