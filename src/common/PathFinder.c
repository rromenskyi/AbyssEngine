#include "PathFinder.h"
#include <stdlib.h>

#define COST_STRAIGHT 5
#define COST_DIAGONAL 7
#define NO_PARENT     (-1)

typedef struct HeapEntry {
    uint32_t estimate;
    int      cell;
} HeapEntry;

typedef struct Search {
    uint32_t  *costs; // Zero if the cell was not reached, otherwise the cost plus one
    int       *parents;
    bool      *closed;
    HeapEntry *heap;
    size_t     heap_size;
} Search;

bool PathFinder_IsBlocked(const PathGrid *grid, int x, int y) {
    return x < 0 || y < 0 || x >= grid->width || y >= grid->height || grid->blocked[(y * grid->width) + x] != 0;
}

static void PathFinder__Push(Search *search, HeapEntry entry) {
    size_t index = search->heap_size++;
    while (index > 0 && search->heap[(index - 1) / 2].estimate > entry.estimate) {
        search->heap[index] = search->heap[(index - 1) / 2];
        index               = (index - 1) / 2;
    }
    search->heap[index] = entry;
}

static HeapEntry PathFinder__Pop(Search *search) {
    const HeapEntry result = search->heap[0];
    const HeapEntry last   = search->heap[--search->heap_size];
    size_t          index  = 0;
    for (;;) {
        size_t child = (index * 2) + 1;
        if (child >= search->heap_size) {
            break;
        }
        if (child + 1 < search->heap_size && search->heap[child + 1].estimate < search->heap[child].estimate) {
            child++;
        }
        if (search->heap[child].estimate >= last.estimate) {
            break;
        }
        search->heap[index] = search->heap[child];
        index               = child;
    }
    search->heap[index] = last;
    return result;
}

static uint32_t PathFinder__Estimate(int x, int y, PathPoint target) {
    const uint32_t dx = (uint32_t)abs(target.x - x);
    const uint32_t dy = (uint32_t)abs(target.y - y);
    return dx > dy ? (dy * COST_DIAGONAL) + ((dx - dy) * COST_STRAIGHT)
                   : (dx * COST_DIAGONAL) + ((dy - dx) * COST_STRAIGHT);
}

// Returns the target or the reachable cell closest to it
static int PathFinder__Search(const PathGrid *grid, Search *search, PathPoint start, PathPoint target) {
    int     best          = (start.y * grid->width) + start.x;
    int64_t best_distance = INT64_MAX;

    search->costs[best]   = 1;
    search->parents[best] = NO_PARENT;
    PathFinder__Push(search, (HeapEntry){0, best});
    while (search->heap_size > 0) {
        const int cell = PathFinder__Pop(search).cell;
        if (search->closed[cell]) {
            continue;
        }
        search->closed[cell] = true;

        const int     x        = cell % grid->width;
        const int     y        = cell / grid->width;
        const int64_t dx       = (int64_t)target.x - x;
        const int64_t dy       = (int64_t)target.y - y;
        const int64_t distance = (dx * dx) + (dy * dy);
        if (distance < best_distance) {
            best          = cell;
            best_distance = distance;
        }
        if (distance == 0) {
            break;
        }

        for (int i = 0; i < 9; i++) {
            const int  step_x   = (i % 3) - 1;
            const int  step_y   = (i / 3) - 1;
            const bool diagonal = step_x != 0 && step_y != 0;
            if ((step_x == 0 && step_y == 0) || PathFinder_IsBlocked(grid, x + step_x, y + step_y)) {
                continue;
            }
            // Do not cut corners
            if (diagonal && (PathFinder_IsBlocked(grid, x + step_x, y) || PathFinder_IsBlocked(grid, x, y + step_y))) {
                continue;
            }
            const int      next = ((y + step_y) * grid->width) + x + step_x;
            const uint32_t cost = search->costs[cell] + (diagonal ? COST_DIAGONAL : COST_STRAIGHT);
            if (!search->closed[next] && (search->costs[next] == 0 || cost < search->costs[next])) {
                search->costs[next]   = cost;
                search->parents[next] = cell;
                PathFinder__Push(search,
                                 (HeapEntry){cost + PathFinder__Estimate(x + step_x, y + step_y, target), next});
            }
        }
    }
    return best;
}

// Whether a straight line between the centers of two cells touches no blocked cell
static bool PathFinder__IsLineFree(const PathGrid *grid, PathPoint from, PathPoint to) {
    const int step_x = to.x > from.x ? 1 : -1;
    const int step_y = to.y > from.y ? 1 : -1;
    const int dx     = abs(to.x - from.x);
    const int dy     = abs(to.y - from.y);
    int       error  = dx - dy;
    int       x      = from.x;
    int       y      = from.y;
    while (x != to.x || y != to.y) {
        if (error > 0) {
            x     += step_x;
            error -= dy * 2;
        } else if (error < 0) {
            y     += step_y;
            error += dx * 2;
        } else {
            if (PathFinder_IsBlocked(grid, x + step_x, y) || PathFinder_IsBlocked(grid, x, y + step_y)) {
                return false;
            }
            x     += step_x;
            y     += step_y;
            error += (dx - dy) * 2;
        }
        if (PathFinder_IsBlocked(grid, x, y)) {
            return false;
        }
    }
    return true;
}

static PathPoint *PathFinder__CreatePath(const PathGrid *grid, const Search *search, PathPoint start, int end,
                                         size_t *count) {
    size_t length = 0;
    for (int cell = end; search->parents[cell] != NO_PARENT; cell = search->parents[cell]) {
        length++;
    }
    if (length == 0) {
        return NULL;
    }
    PathPoint *result = malloc(length * sizeof(PathPoint));
    if (result == NULL) {
        return NULL;
    }
    size_t index = length;
    for (int cell = end; search->parents[cell] != NO_PARENT; cell = search->parents[cell]) {
        result[--index] = (PathPoint){cell % grid->width, cell / grid->width};
    }

    // Leave out the points that can be skipped by walking straight ahead
    PathPoint anchor = start;
    size_t    kept   = 0;
    for (size_t i = 0; i < length; i++) {
        if (i + 1 == length || !PathFinder__IsLineFree(grid, anchor, result[i + 1])) {
            anchor         = result[i];
            result[kept++] = anchor;
        }
    }
    *count = kept;
    return result;
}

PathPoint *PathFinder_Find(const PathGrid *grid, PathPoint start, PathPoint target, size_t *count) {
    *count = 0;
    if (start.x < 0 || start.y < 0 || start.x >= grid->width || start.y >= grid->height) {
        return NULL;
    }
    // Targets far outside only matter for their direction; this also keeps the estimates small
    target.x = target.x < 0 ? 0 : (target.x >= grid->width ? grid->width - 1 : target.x);
    target.y = target.y < 0 ? 0 : (target.y >= grid->height ? grid->height - 1 : target.y);

    const size_t cells  = (size_t)grid->width * (size_t)grid->height;
    Search       search = {0};
    search.costs        = calloc(cells, sizeof(uint32_t));
    search.parents      = malloc(cells * sizeof(int));
    search.closed       = calloc(cells, sizeof(bool));
    search.heap         = malloc(((cells * 8) + 1) * sizeof(HeapEntry)); // Each cell is added once per neighbor at most

    PathPoint *result = NULL;
    if (search.costs != NULL && search.parents != NULL && search.closed != NULL && search.heap != NULL) {
        const int end = PathFinder__Search(grid, &search, start, target);
        result        = PathFinder__CreatePath(grid, &search, start, end, count);
    }

    free(search.costs);
    free(search.parents);
    free(search.closed);
    free(search.heap);
    return result;
}

bool *PathFinder_FindReachable(const PathGrid *grid, PathPoint start) {
    const size_t cells  = (size_t)grid->width * (size_t)grid->height;
    bool        *result = calloc(cells + 1, sizeof(bool));
    int         *queue  = malloc((cells + 1) * sizeof(int));
    if (result == NULL || queue == NULL) {
        free(result);
        free(queue);
        return NULL;
    }
    size_t count = 0;
    if (!PathFinder_IsBlocked(grid, start.x, start.y)) {
        queue[count++]                            = (start.y * grid->width) + start.x;
        result[(start.y * grid->width) + start.x] = true;
    }
    // Diagonal steps need both neighbors to be free, so the straight ones are enough
    static const int steps[][2] = {
        {1,  0 },
        {-1, 0 },
        {0,  1 },
        {0,  -1}
    };
    for (size_t i = 0; i < count; i++) {
        for (int step = 0; step < 4; step++) {
            const int x = (queue[i] % grid->width) + steps[step][0];
            const int y = (queue[i] / grid->width) + steps[step][1];
            if (!PathFinder_IsBlocked(grid, x, y) && !result[(y * grid->width) + x]) {
                result[(y * grid->width) + x] = true;
                queue[count++]                = (y * grid->width) + x;
            }
        }
    }
    free(queue);
    return result;
}
