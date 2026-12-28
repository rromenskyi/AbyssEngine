#undef NDEBUG
#include "../src/common/Wilderness.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define MAP_SIZE 256

// The piece on each tile, zero if there is none
static int map[MAP_SIZE][MAP_SIZE];

// Whether the corners of the tiles are on a road
static bool road[MAP_SIZE + 1][MAP_SIZE + 1];

static const PathPoint steps[WILDERNESS_SIDE_COUNT] = {
    {0,  -1},
    {1,  0 },
    {0,  1 },
    {-1, 0 }
};

static const WildernessPlan plans[] = {
    {WILDERNESS_CAMP,  true,  true, true,  true,  123},
    {WILDERNESS_CAIRN, true,  true, false, false, 456},
    {WILDERNESS_TREE,  false, true, true,  false, 789}
};

static void generate(Wilderness *w, const WildernessPlan *plan, WildernessSide side, uint32_t seed) {
    if (plan == NULL) {
        Wilderness_Generate(w, side, seed);
    } else {
        Wilderness_GenerateLevel(w, plan, side, seed);
    }
}

static bool is_same_point(PathPoint a, PathPoint b) { return a.x == b.x && a.y == b.y; }

// The bytes between the fields may differ, so the whole cannot be compared at once
static void check_same(const Wilderness *a, const Wilderness *b) {
    assert(a->piece_count == b->piece_count && a->road_length == b->road_length);
    assert(a->branch_length == b->branch_length && a->side_road_length == b->side_road_length);
    assert(a->pass_count == b->pass_count);
    for (int i = 0; i < a->piece_count; i++) {
        const WildernessPiece *p = &a->pieces[i];
        const WildernessPiece *q = &b->pieces[i];
        assert(p->preset == q->preset && p->file == q->file && p->x == q->x && p->y == q->y);
        assert(p->width == q->width && p->height == q->height && p->closed == q->closed);
    }
    for (int i = 0; i < a->road_length; i++) {
        assert(is_same_point(a->road[i], b->road[i]));
    }
    for (int i = 0; i < a->branch_length; i++) {
        assert(is_same_point(a->branch[i], b->branch[i]));
    }
    for (int i = 0; i < a->side_road_length; i++) {
        assert(is_same_point(a->side_road[i], b->side_road[i]));
    }
    for (int i = 0; i < a->pass_count; i++) {
        assert(a->passes[i].side == b->passes[i].side && a->passes[i].x == b->passes[i].x);
        assert(a->passes[i].y == b->passes[i].y && is_same_point(a->passes[i].arrival, b->passes[i].arrival));
    }
    assert(is_same_point(a->waypoint, b->waypoint) && is_same_point(a->goal, b->goal));
    assert(a->left == b->left && a->top == b->top && a->right == b->right && a->bottom == b->bottom);
}

// Without a plan it is the Blood Moor
static void check(WildernessSide side, uint32_t seed, const WildernessPlan *plan) {
    const bool plains = plan != NULL;
    Wilderness w;
    Wilderness again;
    generate(&w, plan, side, seed);
    generate(&again, plan, side, seed);
    check_same(&w, &again);
    assert(w.piece_count > 0 && w.piece_count < WILDERNESS_MAX_PIECES);
    assert(w.right - w.left <= MAP_SIZE && w.bottom - w.top <= MAP_SIZE);
    assert(w.left < 0 && w.top < 0);
    assert(plains || (w.right > WILDERNESS_TOWN_WIDTH && w.bottom > WILDERNESS_TOWN_HEIGHT));

    memset(map, 0, sizeof(map));
    int dens  = 0;
    int caves = 0;
    int den_x = 0;
    int den_y = 0;
    for (int i = 0; i < w.piece_count; i++) {
        const WildernessPiece *piece = &w.pieces[i];
        assert(piece->file >= 1 && piece->file <= 6);
        caves += piece->preset == WILDERNESS_CAVE;
        if (piece->preset == (plains ? plan->goal : WILDERNESS_DEN)) {
            dens++;
            den_x = piece->x + (WILDERNESS_CHUNK_SIZE / 2);
            den_y = piece->y + (WILDERNESS_CHUNK_SIZE / 2);
        }
        for (int y = piece->y; y < piece->y + piece->height; y++) {
            for (int x = piece->x; x < piece->x + piece->width; x++) {
                if (x < w.left || y < w.top || x >= w.right || y >= w.bottom) {
                    continue; // The river may leave the map
                }
                int *tile = &map[y - w.top][x - w.left];
                // Only the river, preset 26 and 27, is covered by others
                assert(*tile == 0 || w.pieces[*tile - 1].preset == 26 || w.pieces[*tile - 1].preset == 27);
                *tile = i + 1;
            }
        }
    }
    assert(caves == (plains && plan->cave ? 1 : 0));
    assert(dens == 1 && w.goal.x == den_x && w.goal.y == den_y);

    // The road is straight between its corners, stays on open ground and ends next to the den
    assert(w.road_length > 1);
    for (int i = 1; i < w.road_length; i++) {
        const PathPoint a = w.road[i - 1];
        const PathPoint b = w.road[i];
        assert(a.x == b.x || a.y == b.y);
        const int tile = map[b.y - w.top][b.x - w.left];
        assert(tile != 0 && w.pieces[tile - 1].preset == WILDERNESS_OPEN);
    }
    const PathPoint end = w.road[w.road_length - 1];
    assert(abs(end.x - den_x) + abs(end.y - den_y) == WILDERNESS_CHUNK_SIZE);

    // The passes are on the side away from the town or back to it, in open borders
    assert(w.pass_count == (plains ? plan->back + plan->onward + plan->beside : 1));
    for (int k = 0; k < w.pass_count; k++) {
        const WildernessPass *pass = &w.passes[k];
        const PathPoint       out  = steps[pass->side];
        const int             gap  = map[pass->y - w.top][pass->x - w.left];
        const int             turn = plains && plan->back && k == 0 ? 2 : (k == 2 ? 1 : 0);
        assert((int)pass->side == ((int)side + turn) % WILDERNESS_SIDE_COUNT);
        assert(w.pieces[gap - 1].file == 4 && w.pieces[gap - 1].preset >= 4 && w.pieces[gap - 1].preset <= 7);
        const int behind =
            map[pass->y + (out.y * WILDERNESS_CHUNK_SIZE) - w.top][pass->x + (out.x * WILDERNESS_CHUNK_SIZE) - w.left];
        assert(behind != 0 && w.pieces[behind - 1].closed);
        const double middle_x = pass->x + (WILDERNESS_CHUNK_SIZE / 2.0);
        const double middle_y = pass->y + (WILDERNESS_CHUNK_SIZE / 2.0);
        assert(Wilderness_IsInPass(pass, middle_x + (out.x * 3.5), middle_y + (out.y * 3.5)));
        assert(!Wilderness_IsInPass(pass, middle_x, middle_y));
        assert(!Wilderness_IsInPass(pass, middle_x + (out.x * 4.5), middle_y + (out.y * 4.5)));
        assert(!Wilderness_IsInPass(pass, pass->arrival.x + 0.5, pass->arrival.y + 0.5));
        assert(Wilderness_IsRoad(&w, pass->arrival.x, pass->arrival.y));
    }

    // The waypoint has a chunk of open ground for itself, away from the pass and the camp
    if (plains) {
        const int ground = map[w.waypoint.y - w.top][w.waypoint.x - w.left];
        assert(w.pieces[ground - 1].preset == WILDERNESS_OPEN && !w.pieces[ground - 1].closed);
        assert(Wilderness_IsRoad(&w, w.waypoint.x, w.waypoint.y));
        assert(abs(w.waypoint.x - w.goal.x) + abs(w.waypoint.y - w.goal.y) >= WILDERNESS_CHUNK_SIZE);
    }

    // The branch begins at the first road and leaves the map
    assert(plains && !plan->onward ? w.branch_length == 0 : w.branch_length > 1);
    for (int i = 1; i < w.branch_length; i++) {
        const PathPoint a = w.branch[i - 1];
        const PathPoint b = w.branch[i];
        assert(a.x == b.x || a.y == b.y);
        const int tile = map[a.y - w.top][a.x - w.left];
        assert(tile != 0 && w.pieces[tile - 1].preset == WILDERNESS_OPEN);
    }
    // There are no tiles for two roads that only touch at a corner
    for (int y = w.top; y <= w.bottom; y++) {
        for (int x = w.left; x <= w.right; x++) {
            road[y - w.top][x - w.left] = Wilderness_IsRoad(&w, x, y);
        }
    }
    for (int y = 0; y < w.bottom - w.top; y++) {
        for (int x = 0; x < w.right - w.left; x++) {
            assert(road[y][x] != road[y + 1][x + 1] || road[y][x + 1] != road[y + 1][x] ||
                   road[y][x] == road[y][x + 1]);
        }
    }
}

static void check_graveyard(WildernessSide side, uint32_t seed) {
    Wilderness plains;
    Wilderness w;
    Wilderness_GenerateLevel(&plains, &plans[0], side, seed);
    Wilderness_GenerateGraveyard(&w, side, seed);
    assert(w.pass_count == 1 && w.right - w.left == 56 && w.bottom - w.top == 64);
    // Both passes face each other
    assert((int)w.passes[0].side == ((int)plains.passes[2].side + 2) % WILDERNESS_SIDE_COUNT);
    bool seen[8][7] = {{false}};
    int  graves     = 0;
    for (int i = 0; i < w.piece_count; i++) {
        const WildernessPiece *piece  = &w.pieces[i];
        graves                       += piece->preset == WILDERNESS_GRAVEYARD;
        for (int y = piece->y; y < piece->y + piece->height; y += WILDERNESS_CHUNK_SIZE) {
            for (int x = piece->x; x < piece->x + piece->width; x += WILDERNESS_CHUNK_SIZE) {
                bool *chunk = &seen[(y - w.top) / WILDERNESS_CHUNK_SIZE][(x - w.left) / WILDERNESS_CHUNK_SIZE];
                assert(!*chunk);
                *chunk = true;
            }
        }
    }
    assert(graves == 1);
}

int main(void) {
    for (int side = 0; side < WILDERNESS_SIDE_COUNT; side++) {
        for (uint32_t seed = 0; seed < 700; seed++) {
            check((WildernessSide)side, seed * 7919U, NULL);
            check((WildernessSide)side, seed * 7919U, &plans[0]);
            check((WildernessSide)side, seed * 7919U, &plans[1]);
            check((WildernessSide)side, seed * 7919U, &plans[2]);
            check_graveyard((WildernessSide)side, seed * 7919U);
        }
    }

    // A road from the left to the right, its left end and a turn
    assert(Wilderness_GetRoadTile(false, false, true, true) == 17);
    assert(Wilderness_GetRoadTile(true, true, false, false) == 22);
    assert(Wilderness_GetRoadTile(false, false, false, true) == 23);
    assert(Wilderness_GetRoadTile(false, true, true, true) == 32);
    assert(Wilderness_GetRoadTile(false, false, false, false) == 0);
    return 0;
}
