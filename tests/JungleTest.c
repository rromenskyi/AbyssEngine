#undef NDEBUG
#include "../src/common/Jungle.h"
#include <assert.h>
#include <string.h>

#define CHUNK  WILDERNESS_CHUNK_SIZE
#define LIMIT  220
#define RIVERS 15 // Layouts with every mixture of sides

static int count(const Wilderness *level, int preset, int file) {
    int result = 0;
    for (int i = 0; i < level->piece_count; i++) {
        result += !level->pieces[i].closed && level->pieces[i].preset == preset && level->pieces[i].file == file;
    }
    return result;
}

// The sides to which the river goes in a block, or zero
static unsigned get_river(const Wilderness *level, int column, int row) {
    for (int i = 0; i < level->piece_count; i++) {
        const WildernessPiece *piece = &level->pieces[i];
        if (piece->closed || piece->x != column * 32 || piece->y != row * 32) {
            continue;
        }
        if (piece->preset > 529 && piece->preset <= 529 + RIVERS) {
            return (unsigned)(piece->preset - 529);
        }
        return piece->preset == 569 || piece->preset == 570 ? 12U : 0U;
    }
    return 0;
}

static void check_river(const Wilderness *level, JungleKind kind, uint32_t seed) {
    const int first = kind == JUNGLE_FLAYER ? 1 : 0;
    const int last  = kind == JUNGLE_SPIDER_FOREST ? 4 : 5;
    for (int row = first; row <= last; row++) {
        const unsigned west = get_river(level, 0, row);
        const unsigned east = get_river(level, 1, row);
        assert(((west & 2U) != 0) == ((east & 1U) != 0) && (west & 1U) == 0 && (east & 2U) == 0);
        assert(((west & 8U) != 0) != ((east & 8U) != 0)); // One river
        if (row > first) {
            assert(((west & 8U) != 0) == ((get_river(level, 0, row - 1) & 4U) != 0));
            assert(((east & 8U) != 0) == ((get_river(level, 1, row - 1) & 4U) != 0));
        }
    }
    assert((get_river(level, Jungle_GetRiver(kind, seed), first) & 8U) != 0);
    if (kind != JUNGLE_SPIDER_FOREST) { // It goes on where the level before ends
        assert((get_river(level, Jungle_GetRiver((JungleKind)(kind - 1), seed), last) & 4U) != 0);
    }
    const int clearing = 575 + ((int)kind * 10);
    for (int file = 1; file <= 3; file++) {
        assert(count(level, clearing, file) + count(level, clearing + 1, file) == 1);
    }
}

static void check(JungleKind kind, uint32_t seed) {
    static Wilderness level;
    static bool       covered[LIMIT][LIMIT];
    Jungle_Generate(&level, kind, seed);
    assert(level.piece_count < WILDERNESS_MAX_PIECES);
    memset(covered, 0, sizeof(covered));
    for (int i = 0; i < level.piece_count; i++) {
        const WildernessPiece *piece = &level.pieces[i];
        for (int y = piece->y; y < piece->y + piece->height; y++) {
            for (int x = piece->x; x < piece->x + piece->width; x++) {
                assert(x >= level.left && y >= level.top && x < level.right && y < level.bottom);
                assert(!covered[y + CHUNK][x + CHUNK]);
                covered[y + CHUNK][x + CHUNK] = true;
            }
        }
    }
    for (int y = CHUNK; y < level.bottom; y++) {
        for (int x = CHUNK; x < level.right; x++) {
            assert(covered[y][x]);
        }
    }
    assert(level.pass_count == (kind == JUNGLE_TRAVINCAL ? 1 : 2));
    for (int i = 0; i < level.pass_count; i++) {
        const WildernessPass *pass = &level.passes[i];
        assert(pass->side == (i == 0 ? WILDERNESS_SOUTH : WILDERNESS_NORTH));
        assert(!Wilderness_IsInPass(pass, pass->arrival.x, pass->arrival.y)); // Nobody goes back at once
    }
    if (kind <= JUNGLE_FLAYER) {
        check_river(&level, kind, seed);
    }
    if (kind == JUNGLE_BAZAAR) {
        assert(count(&level, 629, 1) == 1 && count(&level, 629, 2) == 1 && count(&level, 631, 1) == 1);
        assert(count(&level, 630, 1) == 1 && count(&level, 630, 2) == 1);
    }
    if (kind == JUNGLE_UPPER_KURAST) {
        assert(count(&level, 646, 1) == 1 && count(&level, 646, 2) == 1);
        assert(count(&level, 647, 1) == 1 && count(&level, 647, 2) == 1);
    }
    // Both sides of a pass have the same width
    if (kind != JUNGLE_TRAVINCAL) {
        static Wilderness next;
        Jungle_Generate(&next, (JungleKind)(kind + 1), seed);
        assert(level.passes[1].width == next.passes[0].width);
    }
}

int main(void) {
    for (uint32_t seed = 0; seed < 400; seed++) {
        for (int kind = 0; kind < JUNGLE_KIND_COUNT; kind++) {
            check((JungleKind)kind, seed * 7919U);
        }
    }
    return 0;
}
