#include "Tactics.h"
#include <math.h>

#define PI        3.14159265358979323846
#define SIDE_COST 1.5 // Of everybody who is already there, compared to the way to the next side

int Tactics_GetSide(double x, double y) {
    const int side = (int)lround(atan2(y, x) * TACTICS_SIDES / (2 * PI));
    return (side + TACTICS_SIDES) % TACTICS_SIDES;
}

// How many sides to go, negative for the other direction
static int Tactics__GetWay(int from, int to) {
    const int way = (to - from + TACTICS_SIDES) % TACTICS_SIDES;
    return way > TACTICS_SIDES / 2 ? way - TACTICS_SIDES : way;
}

int Tactics_ChooseSide(int own, const int taken[TACTICS_SIDES]) {
    int    result = own;
    double best   = taken[own] * SIDE_COST;
    for (int side = 0; side < TACTICS_SIDES; side++) {
        const int    way  = Tactics__GetWay(own, side);
        const double cost = (way < 0 ? -way : way) + (taken[side] * SIDE_COST);
        if (cost < best) {
            result = side;
            best   = cost;
        }
    }
    return result;
}

TacticsPoint Tactics_GetStep(TacticsPoint target, int own, int side, double close, double distance) {
    const int    way    = Tactics__GetWay(own, side);
    const int    next   = own + (way > 0) - (way < 0);
    const double angle  = next * 2 * PI / TACTICS_SIDES;
    const double radius = way == 0 ? close : distance;
    return (TacticsPoint){target.x + (cos(angle) * radius), target.y + (sin(angle) * radius)};
}
