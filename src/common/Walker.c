#include "Walker.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define CHECKS_PER_CELL 20

void Walker_Place(Walker *walker, PathPoint cell) {
    Walker_Stop(walker);
    walker->x = cell.x + 0.5;
    walker->y = cell.y + 0.5;
}

void Walker_Stop(Walker *walker) {
    free(walker->path);
    walker->path        = NULL;
    walker->path_length = 0;
    walker->path_index  = 0;
}

// Whether the walker can go straight to the center of a cell
static bool Walker__IsWayFree(const Walker *walker, const PathGrid *grid, PathPoint target) {
    const double move_x = target.x + 0.5 - walker->x;
    const double move_y = target.y + 0.5 - walker->y;
    const int    steps  = (int)ceil(sqrt((move_x * move_x) + (move_y * move_y)) * CHECKS_PER_CELL);
    for (int i = 1; i <= steps; i++) {
        const double x = walker->x + (move_x * i / steps);
        const double y = walker->y + (move_y * i / steps);
        if (PathFinder_IsBlocked(grid, (int)floor(x), (int)floor(y))) {
            return false;
        }
    }
    return true;
}

void Walker_GoTo(Walker *walker, const PathGrid *grid, PathPoint target) {
    const PathPoint start = {(int)floor(walker->x), (int)floor(walker->y)};
    Walker_Stop(walker);
    walker->path = PathFinder_Find(grid, start, target, &walker->path_length);
    if (walker->path == NULL || Walker__IsWayFree(walker, grid, walker->path[0])) {
        return;
    }

    // Paths begin at the center of a cell, go there first if a corner is in the way
    PathPoint *path = realloc(walker->path, (walker->path_length + 1) * sizeof(PathPoint));
    if (path == NULL) {
        Walker_Stop(walker);
        return;
    }
    memmove(path + 1, path, walker->path_length * sizeof(PathPoint));
    path[0]      = start;
    walker->path = path;
    walker->path_length++;
}

bool Walker_Move(Walker *walker, double distance, double *direction_x, double *direction_y) {
    if (walker->path == NULL) {
        return false;
    }
    while (walker->path != NULL && distance > 0) {
        const double move_x = walker->path[walker->path_index].x + 0.5 - walker->x;
        const double move_y = walker->path[walker->path_index].y + 0.5 - walker->y;
        const double length = sqrt((move_x * move_x) + (move_y * move_y));
        *direction_x        = move_x;
        *direction_y        = move_y;
        if (length > distance) {
            walker->x += move_x * distance / length;
            walker->y += move_y * distance / length;
            break;
        }

        walker->x += move_x;
        walker->y += move_y;
        distance  -= length;
        if (++walker->path_index == walker->path_length) {
            Walker_Stop(walker);
        }
    }
    return true;
}
