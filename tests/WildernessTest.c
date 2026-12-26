#undef NDEBUG
#include "../src/common/Wilderness.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define MAP_SIZE 256

// The piece on each tile, zero if there is none
static int map[MAP_SIZE][MAP_SIZE];

static void check(WildernessSide side, uint32_t seed) {
    Wilderness w;
    Wilderness again;
    Wilderness_Generate(&w, side, seed);
    Wilderness_Generate(&again, side, seed);
    assert(memcmp(&w, &again, sizeof(w)) == 0);
    assert(w.piece_count > 0 && w.piece_count < WILDERNESS_MAX_PIECES);
    assert(w.right - w.left <= MAP_SIZE && w.bottom - w.top <= MAP_SIZE);
    assert(w.left < 0 && w.top < 0 && w.right > WILDERNESS_TOWN_WIDTH && w.bottom > WILDERNESS_TOWN_HEIGHT);

    memset(map, 0, sizeof(map));
    int dens  = 0;
    int den_x = 0;
    int den_y = 0;
    for (int i = 0; i < w.piece_count; i++) {
        const WildernessPiece *piece = &w.pieces[i];
        assert(piece->file >= 1 && piece->file <= 6);
        if (piece->preset == WILDERNESS_DEN) {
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
    assert(dens == 1);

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
}

int main(void) {
    for (int side = 0; side < WILDERNESS_SIDE_COUNT; side++) {
        for (uint32_t seed = 0; seed < 2000; seed++) {
            check((WildernessSide)side, seed * 7919U);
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
