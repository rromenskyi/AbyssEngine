#ifndef ABYSS_CAVE_H
#define ABYSS_CAVE_H

#include <stdint.h>

#define CAVE_MAX_ROOMS 12

// What the rooms look like
typedef enum CaveKind { CAVE_KIND_CAVE, CAVE_KIND_CRYPT } CaveKind;

// The sides of a room that lead to others, in the order of the level presets
enum CaveExit { CAVE_EXIT_WEST = 1, CAVE_EXIT_EAST = 2, CAVE_EXIT_SOUTH = 4, CAVE_EXIT_NORTH = 8 };

typedef struct CaveRoom {
    int      column;
    int      row;
    unsigned exits;
    int      preset; // Number of the layout in the table of level presets
    int      file;   // Which of its files to use, starts at 1
} CaveRoom;

#define CAVE_MAX_SPECIALS 3

// Special rooms with a single way in. The direction is added to these numbers of layouts.
enum CaveSpecial {
    CAVE_SPECIAL_NEXT      = 87, // With a way to the next level
    CAVE_SPECIAL_DOWN      = 91, // With a way to the level below
    CAVE_SPECIAL_DEN       = 95,
    CAVE_SPECIAL_COLDCROW  = 99,
    CAVE_SPECIAL_BONEBREAK = 147, // The rest belongs to crypts
    CAVE_SPECIAL_TREASURE  = 151
};

// All rooms are connected.
typedef struct Cave {
    CaveRoom rooms[CAVE_MAX_ROOMS]; // Row by row
    int      room_count;
    int      room_size; // In tiles
    int      entrance;  // Index of the room with the way out
    int      columns;
    int      rows;
} Cave;

// The special rooms are never next to each other and never lead to other rooms.
void Cave_Generate(Cave *cave, CaveKind kind, uint32_t seed, const int *specials, int special_count);

#endif // ABYSS_CAVE_H
