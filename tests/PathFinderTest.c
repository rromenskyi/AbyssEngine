#undef NDEBUG
#include "../src/common/PathFinder.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH  7
#define HEIGHT 5

static uint8_t blocked[WIDTH * HEIGHT];

static const PathGrid grid = {WIDTH, HEIGHT, blocked};

static void set_map(const char *map) {
    assert(strlen(map) == sizeof(blocked));
    for (size_t i = 0; i < sizeof(blocked); i++) {
        blocked[i] = map[i] == '#';
    }
}

// Returns the last point of the way
static PathPoint find(PathPoint start, PathPoint target, size_t expected_count) {
    size_t     count;
    PathPoint *path = PathFinder_Find(&grid, start, target, &count);
    assert(count == expected_count && (path == NULL) == (count == 0));
    PathPoint result = start;
    for (size_t i = 0; i < count; i++) {
        assert(!PathFinder_IsBlocked(&grid, path[i].x, path[i].y));
        result = path[i];
    }
    free(path);
    return result;
}

int main(void) {
    const PathPoint start = {0, 2};

    // Open ground is crossed in a straight line
    set_map("......."
            "......."
            "......."
            "......."
            ".......");
    PathPoint end = find(start, (PathPoint){6, 4}, 1);
    assert(end.x == 6 && end.y == 4);
    end = find(start, (PathPoint){100, 2}, 1);
    assert(end.x == 6 && end.y == 2);
    find(start, start, 0);
    find((PathPoint){-1, 0}, start, 0);

    // Around a wall, without cutting its corners
    set_map("...#..."
            "...#..."
            "...#..."
            "...#..."
            ".......");
    end = find(start, (PathPoint){6, 2}, 2);
    assert(end.x == 6 && end.y == 2);

    // As close as possible if there is no way
    set_map("...#..."
            "...#..."
            "...#..."
            "...#..."
            "...#...");
    end = find(start, (PathPoint){6, 2}, 1);
    assert(end.x == 2 && end.y == 2);

    // No way between diagonal neighbors
    set_map(".#....."
            "#......"
            "......."
            "......."
            ".......");
    find((PathPoint){0, 0}, (PathPoint){6, 4}, 0);

    // A wall splits the grid
    const uint8_t  walls[] = {0, 1, 0, 0, 1, 0};
    const PathGrid split   = {3, 2, walls};
    bool          *reached = PathFinder_FindReachable(&split, (PathPoint){0, 0});
    assert(reached != NULL && reached[0] && !reached[1] && !reached[2] && reached[3] && !reached[4] && !reached[5]);
    free(reached);
    reached = PathFinder_FindReachable(&split, (PathPoint){1, 0});
    assert(reached != NULL && !reached[0] && !reached[1]);
    free(reached);
    return 0;
}
