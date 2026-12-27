#undef NDEBUG
#include "../src/common/Cave.h"
#include <assert.h>
#include <string.h>

static int find(const Cave *cave, int column, int row) {
    for (int i = 0; i < CAVE_ROOMS; i++) {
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
        Cave           cave;
        Cave           same;
        int            seen[CAVE_ROOMS] = {0};
        int            entrances        = 0;
        int            lasts            = 0;
        const CaveKind kind             = seed % 2 == 0 ? CAVE_DEN : CAVE_OF_COLDCROW;
        Cave_Generate(&cave, seed, kind);
        Cave_Generate(&same, seed, kind);
        assert(memcmp(&cave, &same, sizeof(cave)) == 0);
        visit(&cave, cave.entrance, seen);
        for (int i = 0; i < CAVE_ROOMS; i++) {
            const CaveRoom *room = &cave.rooms[i];
            assert(seen[i] > 0 && find(&cave, room->column, room->row) == i);
            assert(room->column >= 0 && room->row >= 0 && room->column < cave.columns && room->row < cave.rows);
            assert(i == 0 || room->row > room[-1].row || (room->row == room[-1].row && room->column > room[-1].column));
            assert(room->preset >= 53 && room->preset <= 102 && room->file >= 1 && room->file <= 2);
            entrances += room->preset >= 83 && room->preset <= 86;
            lasts     += kind == CAVE_DEN ? room->preset >= 95 && room->preset <= 98 : room->preset >= 99;
        }
        assert(entrances == 1 && lasts == 1);
        assert(cave.rooms[cave.entrance].preset >= 83 && cave.rooms[cave.entrance].preset <= 86);
    }
    return 0;
}
