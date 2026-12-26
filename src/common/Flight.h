#ifndef ABYSS_FLIGHT_H
#define ABYSS_FLIGHT_H

#include "PathFinder.h"

// Something that flies straight ahead over a grid, in cells
typedef struct Flight {
    double x;
    double y;
    double direction_x; // Of length one
    double direction_y;
    double left; // How far it still goes
} Flight;

Flight Flight_Start(double x, double y, double direction_x, double direction_y, double range);

// Moves by a small step, never further than the given distance. Returns false and stays where it is if the way ends.
bool Flight_Move(Flight *flight, const PathGrid *grid, double distance);

#endif // ABYSS_FLIGHT_H
