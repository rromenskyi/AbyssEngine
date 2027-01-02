#undef NDEBUG
#include "../src/common/Mesa.h"
#include <assert.h>
#include <stdbool.h>
#include <string.h>

#define CHUNK WILDERNESS_CHUNK_SIZE
#define LIMIT 100

static void check(MesaKind kind, uint32_t seed) {
    static Wilderness mesa;
    static bool       covered[LIMIT][LIMIT];
    Mesa_Generate(&mesa, kind, seed);
    assert(mesa.piece_count < WILDERNESS_MAX_PIECES);
    memset(covered, 0, sizeof(covered));
    int goals = 0;
    for (int i = 0; i < mesa.piece_count; i++) {
        const WildernessPiece *piece  = &mesa.pieces[i];
        goals                        += piece->preset == 811 || piece->preset == 822;
        for (int y = piece->y; y < piece->y + piece->height; y++) {
            for (int x = piece->x; x < piece->x + piece->width; x++) {
                assert(x >= 0 && y >= 0 && x < LIMIT && y < LIMIT && !covered[y][x]);
                covered[y][x] = true;
            }
        }
    }
    const int width  = mesa.right - CHUNK;
    const int height = mesa.bottom - CHUNK;
    for (int i = 0; i < width * height; i++) {
        assert(covered[i / width][i % width]);
    }
    assert(goals == (kind == MESA_OUTER_STEPPES ? 0 : 1));
    assert(mesa.pass_count == (kind == MESA_CITY ? 1 : 2));
    for (int i = 0; i < mesa.pass_count; i++) {
        assert(!Wilderness_IsInPass(&mesa.passes[i], mesa.passes[i].arrival.x, mesa.passes[i].arrival.y));
    }
    // Both sides of a pass fit together
    if (kind == MESA_OUTER_STEPPES) {
        assert(mesa.passes[0].side == WILDERNESS_WEST && mesa.passes[1].side != WILDERNESS_WEST);
    } else {
        const WildernessSide before = Mesa_GetWayOn((MesaKind)(kind - 1), seed);
        assert(mesa.passes[0].side == (WildernessSide)((before + 2) % WILDERNESS_SIDE_COUNT));
    }
}

int main(void) {
    for (uint32_t seed = 0; seed < 500; seed++) {
        for (int kind = 0; kind <= MESA_CITY; kind++) {
            check((MesaKind)kind, seed * 7919U);
        }
    }
    static Wilderness sanctuary;
    Mesa_Generate(&sanctuary, MESA_SANCTUARY, 5);
    assert(sanctuary.piece_count == 6 && sanctuary.pass_count == 1);
    assert(!Wilderness_IsInPass(&sanctuary.passes[0], sanctuary.passes[0].arrival.x, sanctuary.passes[0].arrival.y));
    return 0;
}
