#undef NDEBUG
#include "../src/common/Walker.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

#define SIZE 8

int main(void) {
    uint8_t blocked[SIZE * SIZE] = {0};
    for (int y = 0; y < SIZE - 1; y++) {
        blocked[(y * SIZE) + 4] = 1; // A wall with a gap at the bottom
    }
    const PathGrid grid   = {SIZE, SIZE, blocked};
    Walker         walker = {0};
    double         x      = 0;
    double         y      = 0;

    Walker_Place(&walker, (PathPoint){1, 1});
    assert(walker.x == 1.5 && walker.y == 1.5 && walker.path == NULL);
    assert(!Walker_Move(&walker, 1, &x, &y));

    Walker_GoTo(&walker, &grid, (PathPoint){3, 1});
    assert(Walker_Move(&walker, 0.5, &x, &y));
    assert(fabs(walker.x - 2) < 1e-9 && walker.y == 1.5 && x > 0 && y == 0);

    assert(Walker_IsWayFree(&walker, &grid, (PathPoint){3, 5}) && !Walker_IsWayFree(&walker, &grid, (PathPoint){6, 1}));

    // Around the wall, never through it
    Walker_GoTo(&walker, &grid, (PathPoint){6, 1});
    int steps = 0;
    while (Walker_Move(&walker, 0.1, &x, &y)) {
        assert(!PathFinder_IsBlocked(&grid, (int)floor(walker.x), (int)floor(walker.y)));
        assert(++steps < 1000);
    }
    assert(walker.path == NULL && walker.x == 6.5 && walker.y == 1.5);

    // A long step ends at the target
    Walker_GoTo(&walker, &grid, (PathPoint){6, 5});
    assert(Walker_Move(&walker, 100, &x, &y));
    assert(walker.path == NULL && walker.y == 5.5);

    Walker_GoTo(&walker, &grid, (PathPoint){6, 1});
    Walker_Stop(&walker);
    assert(walker.path == NULL && !Walker_Move(&walker, 1, &x, &y));
    return 0;
}
