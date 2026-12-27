#ifndef ABYSS_CAVE_H
#define ABYSS_CAVE_H

#include <stdint.h>

#define CAVE_ROOM_SIZE 24 // In tiles
#define CAVE_ROOMS     7

// The sides of a room that lead to others, in the order of the level presets
enum CaveExit { CAVE_EXIT_WEST = 1, CAVE_EXIT_EAST = 2, CAVE_EXIT_SOUTH = 4, CAVE_EXIT_NORTH = 8 };

typedef struct CaveRoom {
    int      column;
    int      row;
    unsigned exits;
    int      preset; // Number of the layout in the table of level presets
    int      file;   // Which of its files to use, starts at 1
} CaveRoom;

// Which special room it has, far from the entrance
typedef enum CaveKind { CAVE_DEN, CAVE_OF_COLDCROW } CaveKind;

// A cave with a single level. All rooms are connected.
typedef struct Cave {
    CaveRoom rooms[CAVE_ROOMS]; // Row by row
    int      entrance;          // Index of the room with the way out
    int      columns;
    int      rows;
} Cave;

void Cave_Generate(Cave *cave, uint32_t seed, CaveKind kind);

#endif // ABYSS_CAVE_H
