#ifndef ABYSS_PATH_FINDER_H
#define ABYSS_PATH_FINDER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct PathPoint {
    int x;
    int y;
} PathPoint;

// Cells are stored row by row, everything that is not zero blocks the way
typedef struct PathGrid {
    int            width;
    int            height;
    const uint8_t *blocked;
} PathGrid;

bool PathFinder_IsBlocked(const PathGrid *grid, int x, int y); // Cells outside of the grid are blocked

// Marks all cells that can be reached from the start, one entry per cell. Returns NULL if out of memory. Free the
// result with free().
bool *PathFinder_FindReachable(const PathGrid *grid, PathPoint start);

// Finds the shortest way to the target, or to the reachable cell closest to it. The points are the corners of the way,
// without the start. Returns NULL if there is nowhere to go. Free the result with free().
PathPoint *PathFinder_Find(const PathGrid *grid, PathPoint start, PathPoint target, size_t *count);

#endif // ABYSS_PATH_FINDER_H
