#ifndef ABYSS_WALKER_H
#define ABYSS_WALKER_H

#include "PathFinder.h"

// Something that walks around on a grid. Positions are in cells, the center of the first cell is at 0.5.
typedef struct Walker {
    double     x;
    double     y;
    PathPoint *path; // NULL while standing still
    size_t     path_length;
    size_t     path_index;
} Walker;

void Walker_Place(Walker *walker, PathPoint cell); // Also stops it
void Walker_Stop(Walker *walker);                  // Frees the path
void Walker_GoTo(Walker *walker, const PathGrid *grid, PathPoint target);

// Whether the walker can go straight to the center of a cell
bool Walker_IsWayFree(const Walker *walker, const PathGrid *grid, PathPoint target);

// Moves along the path. Returns false if there was nowhere to go, otherwise the direction of the last step is stored.
bool Walker_Move(Walker *walker, double distance, double *direction_x, double *direction_y);

#endif // ABYSS_WALKER_H
