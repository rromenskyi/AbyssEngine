#undef NDEBUG
#include "../src/common/Cave.h"
#include <assert.h>
#include <stdbool.h>
#include <string.h>

static int find(const Cave *cave, int column, int row) {
    for (int i = 0; i < cave->room_count; i++) {
        if (cave->rooms[i].column == column && cave->rooms[i].row == row) {
            return i;
        }
    }
    return -1;
}

static void visit(const Cave *cave, int index, int *seen) {
    static const int steps[4][3] = {
        {-1, 0,  CAVE_EXIT_EAST },
        {1,  0,  CAVE_EXIT_WEST },
        {0,  1,  CAVE_EXIT_NORTH},
        {0,  -1, CAVE_EXIT_SOUTH}
    };
    if (seen[index]++ > 0) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        if ((cave->rooms[index].exits & (1U << i)) != 0) {
            const int next = find(cave, cave->rooms[index].column + steps[i][0], cave->rooms[index].row + steps[i][1]);
            assert(next >= 0 && (cave->rooms[next].exits & (unsigned)steps[i][2]) != 0); // Leads back
            visit(cave, next, seen);
        }
    }
}

int main(void) {
    for (uint32_t seed = 0; seed < 2000; seed++) {
        Cave             cave;
        Cave             same;
        int              seen[CAVE_MAX_ROOMS] = {0};
        int              entrances            = 0;
        int              lasts                = 0;
        static const int all[]                = {CAVE_SPECIAL_COLDCROW, CAVE_SPECIAL_NEXT, CAVE_SPECIAL_DOWN};
        static const int den[]                = {CAVE_SPECIAL_DEN};
        const bool       plain                = seed % 2 == 0;
        Cave_Generate(&cave, CAVE_KIND_CAVE, seed, plain ? den : all, plain ? 1 : 3);
        Cave_Generate(&same, CAVE_KIND_CAVE, seed, plain ? den : all, plain ? 1 : 3);
        assert(memcmp(&cave, &same, sizeof(cave)) == 0);
        visit(&cave, cave.entrance, seen);
        for (int i = 0; i < cave.room_count; i++) {
            const CaveRoom *room = &cave.rooms[i];
            assert(seen[i] > 0 && find(&cave, room->column, room->row) == i);
            assert(room->column >= 0 && room->row >= 0 && room->column < cave.columns && room->row < cave.rows);
            assert(i == 0 || room->row > room[-1].row || (room->row == room[-1].row && room->column > room[-1].column));
            assert(room->preset >= 53 && room->preset <= 102 && room->file >= 1 && room->file <= 2);
            entrances += room->preset >= 83 && room->preset <= 86;
            if (room->preset >= CAVE_SPECIAL_NEXT) {
                lasts++;
                assert((room->exits & (room->exits - 1)) == 0); // Leads nowhere
            }
        }
        assert(entrances == 1 && lasts == (plain ? 1 : 3));
        assert(cave.rooms[cave.entrance].preset >= 83 && cave.rooms[cave.entrance].preset <= 86);
    }

    // Crypts have more and smaller rooms with their own layouts
    for (uint32_t seed = 0; seed < 2000; seed++) {
        Cave      crypt;
        int       seen[CAVE_MAX_ROOMS] = {0};
        const int special              = CAVE_SPECIAL_BONEBREAK;
        int       specials             = 0;
        Cave_Generate(&crypt, CAVE_KIND_CRYPT, seed, &special, 1);
        assert(crypt.room_count == CAVE_MAX_ROOMS && crypt.room_size == 8);
        visit(&crypt, crypt.entrance, seen);
        for (int i = 0; i < crypt.room_count; i++) {
            const CaveRoom *room = &crypt.rooms[i];
            assert(seen[i] > 0 && room->preset >= 109 && room->preset <= 150);
            assert(room->preset <= 123 || room->file == 1);
            specials += room->preset >= CAVE_SPECIAL_BONEBREAK;
        }
        assert(specials == 1 && crypt.rooms[crypt.entrance].preset >= 139 && crypt.rooms[crypt.entrance].preset <= 142);
    }
    return 0;
}
