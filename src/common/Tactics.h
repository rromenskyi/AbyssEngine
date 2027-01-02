#ifndef ABYSS_TACTICS_H
#define ABYSS_TACTICS_H

#define TACTICS_SIDES 8 // Places around a target

typedef struct TacticsPoint {
    double x;
    double y;
} TacticsPoint;

// The side of the target on which somebody stands. The arguments are the way from the target to them.
int Tactics_GetSide(double x, double y);

// The side to attack from: a near one that few others have chosen. The array tells how many are on each side.
int Tactics_ChooseSide(int own, const int taken[TACTICS_SIDES]);

// Where to go next to get to a side. Those who have to go around the target keep the distance until they are there.
TacticsPoint Tactics_GetStep(TacticsPoint target, int own, int side, double close, double distance);

#endif // ABYSS_TACTICS_H
