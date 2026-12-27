#include "Cave.h"
#include <stdbool.h>
#include <stdlib.h>

#define DIRECTIONS      4
#define THEME_ODDS      4 // One of this many rooms is special
#define LAYOUTS         2 // Files of each normal room and each entrance
#define NO_ROOM         (-1)
#define PRESET_ROOM     52 // The exits are added to these two
#define PRESET_THEME    67
#define PRESET_ENTRANCE 83 // The direction of the only exit is added to these two

static const int steps[DIRECTIONS][2] = {
    {-1, 0 },
    {1,  0 },
    {0,  1 },
    {0,  -1}
};

static int Cave__Random(uint32_t *random, int limit) {
    *random ^= *random << 13;
    *random ^= *random >> 17;
    *random ^= *random << 5;
    return (int)(*random % (uint32_t)limit);
}

static int Cave__FindRoom(const Cave *cave, int count, int column, int row) {
    for (int i = 0; i < count; i++) {
        if (cave->rooms[i].column == column && cave->rooms[i].row == row) {
            return i;
        }
    }
    return NO_ROOM;
}

static int Cave__CompareRooms(const void *left, const void *right) {
    const CaveRoom *a = left;
    const CaveRoom *b = right;
    return a->row != b->row ? a->row - b->row : a->column - b->column;
}

void Cave_Generate(Cave *cave, uint32_t seed, const int *specials, int special_count) {
    const int common = CAVE_ROOMS - special_count;
    uint32_t  random = seed == 0 ? 1 : seed;
    for (int i = 0; i < 8; i++) {
        Cave__Random(&random, 1); // Similar seeds start with similar numbers
    }
    *cave = (Cave){0};
    for (int count = 1; count < CAVE_ROOMS;) {
        // The entrance has a single exit
        const int others    = count < common ? count : common;
        const int from      = count == 1 ? 0 : 1 + Cave__Random(&random, others - 1);
        const int direction = Cave__Random(&random, DIRECTIONS);
        const int column    = cave->rooms[from].column + steps[direction][0];
        const int row       = cave->rooms[from].row + steps[direction][1];
        if (Cave__FindRoom(cave, count, column, row) == NO_ROOM) {
            cave->rooms[from].exits |= 1U << direction;
            // Directions come in pairs of opposites
            cave->rooms[count] = (CaveRoom){.column = column, .row = row, .exits = 1U << (direction ^ 1)};
            count++;
        }
    }

    int left = 0;
    int top  = 0;
    for (int i = 0; i < CAVE_ROOMS; i++) {
        CaveRoom *room      = &cave->rooms[i];
        int       direction = 0;
        while ((room->exits & (1U << direction)) == 0) {
            direction++;
        }
        const bool theme = Cave__Random(&random, THEME_ODDS) == 0;
        room->file       = 1 + Cave__Random(&random, LAYOUTS);
        if (i == 0) {
            room->preset = PRESET_ENTRANCE + direction;
        } else if (i >= common) {
            const int special = specials[i - common];
            room->preset      = special + direction;
            // There are two of those with a way
            room->file = special == CAVE_SPECIAL_NEXT || special == CAVE_SPECIAL_DOWN ? room->file : 1;
        } else if (theme) {
            room->preset = PRESET_THEME + (int)room->exits;
            room->file   = 1;
        } else {
            room->preset = PRESET_ROOM + (int)room->exits;
        }
        left = room->column < left ? room->column : left;
        top  = room->row < top ? room->row : top;
    }

    const int entrance = cave->rooms[0].preset;
    for (int i = 0; i < CAVE_ROOMS; i++) {
        CaveRoom *room  = &cave->rooms[i];
        room->column   -= left;
        room->row      -= top;
        cave->columns   = room->column >= cave->columns ? room->column + 1 : cave->columns;
        cave->rows      = room->row >= cave->rows ? room->row + 1 : cave->rows;
    }
    qsort(cave->rooms, CAVE_ROOMS, sizeof(CaveRoom), Cave__CompareRooms);
    while (cave->rooms[cave->entrance].preset != entrance) {
        cave->entrance++;
    }
}
