#undef NDEBUG
#include "../src/common/Desert.h"
#include <assert.h>
#include <stdbool.h>
#include <string.h>

#define CHUNK WILDERNESS_CHUNK_SIZE

static void check(DesertKind kind, uint32_t seed) {
    static Wilderness desert;
    static int        covered[12 * CHUNK][12 * CHUNK]; // The number of the last piece there
    Desert_Generate(&desert, kind, seed);
    assert(desert.piece_count < WILDERNESS_MAX_PIECES && desert.left == -CHUNK && desert.right <= 11 * CHUNK);
    memset(covered, 0, sizeof(covered));
    int tombs = 0;
    for (int i = 0; i < desert.piece_count; i++) {
        const WildernessPiece *piece  = &desert.pieces[i];
        tombs                        += piece->preset == 383 || piece->preset == 385 || piece->preset == 387;
        for (int y = piece->y; y < piece->y + piece->height; y++) {
            for (int x = piece->x; x < piece->x + piece->width; x++) {
                assert(x >= desert.left && y >= desert.top && x < desert.right && y < desert.bottom);
                covered[y + CHUNK][x + CHUNK] = piece->closed ? -1 : i + 1;
            }
        }
    }
    // There are no holes, and something in the middle that is worth the way
    const int size = desert.right - CHUNK;
    for (int i = 0; i < size * size; i++) {
        assert(covered[(i / size) + CHUNK][(i % size) + CHUNK] > 0);
    }
    assert(desert.goal.x > 0 && desert.goal.y > 0 && desert.goal.x < size && desert.goal.y < size);
    assert(tombs == (kind == DESERT_CANYON ? 7 : 0));
    assert((desert.waypoint.x != 0) ==
           (kind == DESERT_DRY_HILLS || kind == DESERT_FAR_OASIS || kind == DESERT_LOST_CITY));

    const int passes = kind == DESERT_CANYON ? 0 : (kind == DESERT_VALLEY_OF_SNAKES ? 1 : 2);
    assert(desert.pass_count == passes);
    for (int i = 0; i < passes; i++) {
        const WildernessPass *pass = &desert.passes[i];
        assert(!Wilderness_IsInPass(pass, pass->arrival.x, pass->arrival.y)); // Nobody goes back at once
        assert(pass->arrival.x >= 0 && pass->arrival.y >= 0 && pass->arrival.x < size && pass->arrival.y < size);
    }
    // Both sides of a pass fit together
    if (kind == DESERT_ROCKY_WASTE) {
        assert(desert.passes[0].side == WILDERNESS_EAST && desert.passes[1].side != WILDERNESS_EAST);
    } else if (passes > 0) {
        const WildernessSide before = Desert_GetWayOn((DesertKind)(kind - 1), seed);
        assert(desert.passes[0].side == (WildernessSide)((before + 2) % WILDERNESS_SIDE_COUNT));
        assert(passes == 1 || (desert.passes[1].side == Desert_GetWayOn(kind, seed) &&
                               desert.passes[1].side != desert.passes[0].side));
    }
}

int main(void) {
    for (uint32_t seed = 0; seed < 300; seed++) {
        for (int kind = 0; kind < DESERT_KIND_COUNT; kind++) {
            check((DesertKind)kind, seed * 7919U);
        }
    }
    return 0;
}
