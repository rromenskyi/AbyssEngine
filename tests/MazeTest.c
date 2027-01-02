#undef NDEBUG
#include "../src/common/Maze.h"
#include <assert.h>
#include <stdbool.h>
#include <string.h>

static int find(const Maze *cave, int column, int row) {
    for (int i = 0; i < cave->room_count; i++) {
        if (cave->rooms[i].column == column && cave->rooms[i].row == row) {
            return i;
        }
    }
    return -1;
}

static void visit(const Maze *cave, int index, int *seen) {
    static const int steps[4][3] = {
        {-1, 0,  MAZE_EXIT_EAST },
        {1,  0,  MAZE_EXIT_WEST },
        {0,  1,  MAZE_EXIT_NORTH},
        {0,  -1, MAZE_EXIT_SOUTH}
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

static void generate(Maze *maze, MazeKind kind, int rooms, uint32_t seed, const MazeSpecial *specials, int count) {
    MazePlan plan = {.kind = kind, .rooms = rooms, .seed = seed, .special_count = count};
    for (int i = 0; i < count; i++) {
        plan.specials[i] = specials[i];
    }
    Maze_Generate(maze, &plan);
}

int main(void) {
    int pads = 0;
    for (uint32_t seed = 0; seed < 2000; seed++) {
        Maze                     cave;
        Maze                     same;
        int                      seen[MAZE_MAX_ROOMS] = {0};
        int                      entrances            = 0;
        int                      lasts                = 0;
        static const MazeSpecial all[]                = {MAZE_SPECIAL_COLDCROW, MAZE_SPECIAL_NEXT, MAZE_SPECIAL_DOWN};
        static const MazeSpecial den[]                = {MAZE_SPECIAL_DEN};
        const bool               plain                = seed % 2 == 0;
        generate(&cave, MAZE_KIND_CAVE, 7, seed, plain ? den : all, plain ? 1 : 3);
        generate(&same, MAZE_KIND_CAVE, 7, seed, plain ? den : all, plain ? 1 : 3);
        assert(memcmp(&cave, &same, sizeof(cave)) == 0);
        visit(&cave, cave.entrance, seen);
        for (int i = 0; i < cave.room_count; i++) {
            const MazeRoom *room = &cave.rooms[i];
            assert(seen[i] > 0 && find(&cave, room->column, room->row) == i);
            assert(room->column >= 0 && room->row >= 0 && room->column < cave.columns && room->row < cave.rows);
            assert(i == 0 || room->row > room[-1].row || (room->row == room[-1].row && room->column > room[-1].column));
            assert(room->preset >= 53 && room->preset <= 102 && room->file >= 1 && room->file <= 2);
            entrances += room->preset >= 83 && room->preset <= 86;
            if (room->preset >= 87) {
                lasts++;
                assert((room->exits & (room->exits - 1)) == 0); // Leads nowhere
            }
        }
        assert(entrances == 1 && lasts == (plain ? 1 : 3));
        assert(cave.rooms[cave.entrance].preset >= 83 && cave.rooms[cave.entrance].preset <= 86);
    }

    for (uint32_t seed = 0; seed < 1000; seed++) {
        Maze              sewer;
        const MazeSpecial special    = MAZE_SPECIAL_DOWN;
        int               corners[4] = {0};
        generate(&sewer, MAZE_KIND_KURAST_SEWER, 12, seed, &special, 1);
        for (int i = 0; i < sewer.room_count; i++) {
            if (sewer.rooms[i].preset >= 735 && sewer.rooms[i].preset <= 738) {
                corners[sewer.rooms[i].preset - 735]++;
            }
        }
        assert(corners[0] == 1 && corners[1] == 1 && corners[2] == 1 && corners[3] == 1);
    }

    // Crypts have more and smaller rooms with their own layouts
    for (uint32_t seed = 0; seed < 2000; seed++) {
        Maze              crypt;
        int               seen[MAZE_MAX_ROOMS] = {0};
        const MazeSpecial special              = MAZE_SPECIAL_BONEBREAK;
        int               specials             = 0;
        generate(&crypt, MAZE_KIND_CRYPT, 12, seed, &special, 1);
        assert(crypt.room_count == 12);
        visit(&crypt, crypt.entrance, seen);
        for (int i = 0; i < crypt.room_count; i++) {
            const MazeRoom *room = &crypt.rooms[i];
            assert(seen[i] > 0 && room->preset >= 109 && room->preset <= 150);
            assert(room->preset <= 123 || room->file == 1);
            specials += room->preset >= 147;
        }
        assert(specials == 1 && crypt.rooms[crypt.entrance].preset >= 139 && crypt.rooms[crypt.entrance].preset <= 142);
    }

    // All kinds are connected, also those whose entrance has several exits, and with more specials than rooms
    for (int kind = 0; kind < MAZE_KIND_COUNT; kind++) {
        for (uint32_t seed = 0; seed < 300; seed++) {
            static const int sizes[]              = {1, 8, 32, 100};
            const int        rooms                = sizes[seed % 4];
            int              seen[MAZE_MAX_ROOMS] = {0};
            int              lasts                = 0;
            MazeSpecial      specials[MAZE_MAX_SPECIALS];
            int              count = 0;
            for (int i = 0; i < MAZE_SPECIAL_COUNT && count < 3; i++) {
                if (Maze_HasSpecial((MazeKind)kind, (MazeSpecial)i)) {
                    specials[count++] = (MazeSpecial)i;
                }
            }
            Maze maze;
            generate(&maze, (MazeKind)kind, rooms, seed, specials, count);
            visit(&maze, maze.entrance, seen);
            if (kind >= MAZE_KIND_ARCANE) {
                for (int i = 0; i < maze.room_count; i++) {
                    assert(seen[i] > 0);
                }
                continue;
            }
            if (kind >= MAZE_KIND_HAREM) {
                assert(maze.room_count == 4 && maze.columns == 2 && maze.rows == 2);
                assert(seen[0] > 0 && seen[1] > 0 && seen[2] > 0 && seen[3] > 0);
                continue;
            }
            memset(seen, 0, sizeof(seen));
            assert(maze.room_count >= 2 + count && maze.room_count <= MAZE_MAX_ROOMS);
            assert(rooms < 8 || kind == MAZE_KIND_KURAST_SEWER || kind == MAZE_KIND_LAVA || maze.room_count == (rooms < MAZE_MAX_ROOMS ? rooms : MAZE_MAX_ROOMS));
            visit(&maze, maze.entrance, seen);
            for (int i = 0; i < maze.room_count; i++) {
                assert(seen[i] > 0 && maze.rooms[i].file >= 1);
                lasts += (maze.rooms[i].exits & (maze.rooms[i].exits - 1)) == 0;
            }
            assert(lasts >= count);
        }
    }

    // Rooms of the second act
    for (uint32_t seed = 0; seed < 300; seed++) {
        static const MazeSpecial altar = MAZE_SPECIAL_ALTAR;
        static const MazeSpecial queen = MAZE_SPECIAL_TREASURE;
        static const MazeSpecial last  = MAZE_SPECIAL_PORTAL;
        Maze                     maze;
        int                      queens = 0;
        generate(&maze, MAZE_KIND_TOMB, 12, seed, &altar, 1);
        assert(maze.room_count == 1 && maze.rooms[0].preset == 480 && maze.rooms[0].file == 1);
        generate(&maze, MAZE_KIND_LAIR, 12, seed, &queen, 1);
        for (int i = 0; i < maze.room_count; i++) {
            queens += maze.rooms[i].preset == 509 && maze.rooms[i].exits == MAZE_EXIT_SOUTH;
            assert(maze.rooms[i].preset <= 500 || maze.rooms[i].preset == 509);
        }
        assert(queens == 1);
        static const MazeSpecial crowd[] = {MAZE_SPECIAL_NEXT, MAZE_SPECIAL_RADAMENT, MAZE_SPECIAL_WAYPOINT,
                                            MAZE_SPECIAL_CHEST};
        generate(&maze, MAZE_KIND_SEWER, 1, seed, crowd, 4); // Needs more rooms than it asks for
        assert(maze.room_count > 6 && maze.room_count < 12);
        generate(&maze, MAZE_KIND_CELLAR, 4, seed, &last, 1);
        assert(maze.rooms[0].file == 4 && maze.rooms[3].file == 4 && maze.rooms[1].file < 3);
        generate(&maze, MAZE_KIND_ARCANE, 21, seed, NULL, 0);
        assert(maze.rooms[maze.entrance].file == 5);
        for (int i = 0; i < maze.room_count; i++) {
            pads += maze.rooms[i].file == 3; // Those with teleporters
        }
    }
    assert(pads > 0);
    return 0;
}
