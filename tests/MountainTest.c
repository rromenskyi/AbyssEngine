#undef NDEBUG
#include "../src/common/Mountain.h"
#include <assert.h>
#include <stdbool.h>
#include <string.h>

#define CHUNK WILDERNESS_CHUNK_SIZE
#define LIMIT 240

static void check(MountainKind kind, uint32_t seed) {
    static Wilderness mountain;
    static bool       covered[LIMIT][LIMIT];
    Mountain_Generate(&mountain, kind, seed);
    assert(mountain.piece_count < WILDERNESS_MAX_PIECES);
    memset(covered, 0, sizeof(covered));
    int prisons   = 0;
    int waypoints = 0;
    int lines     = 0;
    for (int i = 0; i < mountain.piece_count; i++) {
        const WildernessPiece *piece  = &mountain.pieces[i];
        prisons                      += piece->preset >= 931 && piece->preset <= 938;
        waypoints                    += piece->preset == 953 || piece->preset == 954;
        lines                        += piece->preset == 923 || piece->preset == 924 || piece->preset == 927 ||
                 piece->preset == 928 || piece->preset == 995 || piece->preset == 996 || piece->preset == 999 ||
                 piece->preset == 1000;
        for (int y = piece->y; y < piece->y + piece->height; y++) {
            for (int x = piece->x; x < piece->x + piece->width; x++) {
                assert(x >= 0 && y >= 0 && x < LIMIT && y < LIMIT && !covered[y][x]);
                covered[y][x] = true;
            }
        }
    }
    const int width  = mountain.right - CHUNK;
    const int height = mountain.bottom - CHUNK;
    for (int i = 0; i < width * height; i++) {
        assert(covered[i / width][i % width]);
    }
    assert(prisons == (kind == MOUNTAIN_HIGHLANDS ? 3 : 0));
    assert(waypoints == (kind == MOUNTAIN_SIEGE ? 0 : 1));
    assert(kind == MOUNTAIN_SIEGE || lines > 0);
    static const int passes[MOUNTAIN_KIND_COUNT] = {2, 2, 1, 0};
    assert(mountain.pass_count == passes[kind]);
    for (int i = 0; i < mountain.pass_count; i++) {
        assert(!Wilderness_IsInPass(&mountain.passes[i], mountain.passes[i].arrival.x, mountain.passes[i].arrival.y));
    }
    // Both sides of a pass fit together
    if (kind == MOUNTAIN_HIGHLANDS || kind == MOUNTAIN_PLATEAU) {
        static Wilderness before;
        Mountain_Generate(&before, (MountainKind)(kind - 1), seed);
        assert(before.passes[1].side == Mountain_GetWayOn((MountainKind)(kind - 1), seed));
        assert(mountain.passes[0].side == (WildernessSide)((before.passes[1].side + 2) % WILDERNESS_SIDE_COUNT));
        assert(mountain.passes[0].width == before.passes[1].width);
    }
}

int main(void) {
    for (uint32_t seed = 0; seed < 500; seed++) {
        for (int kind = 0; kind < MOUNTAIN_KIND_COUNT; kind++) {
            check((MountainKind)kind, seed * 7919U);
        }
    }
    return 0;
}
