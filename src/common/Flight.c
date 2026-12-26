#include "Flight.h"
#include <math.h>

Flight Flight_Start(double x, double y, double direction_x, double direction_y, double range) {
    const double length = hypot(direction_x, direction_y);
    if (length <= 0) {
        return (Flight){x, y, 1, 0, range};
    }
    return (Flight){x, y, direction_x / length, direction_y / length, range};
}

bool Flight_Move(Flight *flight, const PathGrid *grid, double distance) {
    const double step = distance < flight->left ? distance : flight->left;
    const double x    = flight->x + (flight->direction_x * step);
    const double y    = flight->y + (flight->direction_y * step);
    if (step <= 0 || PathFinder_IsBlocked(grid, (int)floor(x), (int)floor(y))) {
        return false;
    }
    flight->x     = x;
    flight->y     = y;
    flight->left -= step;
    return true;
}
