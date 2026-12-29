#ifndef ABYSS_MAZE_H
#define ABYSS_MAZE_H

#include <stdint.h>

#define MAZE_MAX_ROOMS    64
#define MAZE_MAX_SPECIALS 6

// The sides of a room that lead to others, in the order of the level presets
enum MazeExit { MAZE_EXIT_WEST = 1, MAZE_EXIT_EAST = 2, MAZE_EXIT_SOUTH = 4, MAZE_EXIT_NORTH = 8 };

// What the rooms look like
typedef enum MazeKind {
    MAZE_KIND_CAVE,
    MAZE_KIND_CRYPT,
    MAZE_KIND_BARRACKS,
    MAZE_KIND_JAIL,
    MAZE_KIND_CATACOMBS,
    MAZE_KIND_SEWER,
    MAZE_KIND_TOMB,
    MAZE_KIND_LAIR,
    MAZE_KIND_DUNGEON,
    MAZE_KIND_KURAST_SEWER,
    MAZE_KIND_DURANCE,
    MAZE_KIND_ICE,
    MAZE_KIND_COUNT,
    NO_MAZE_KIND
} MazeKind;

typedef struct MazeRoom {
    int      column;
    int      row;
    unsigned exits;
    int      preset; // Number of the layout in the table of level presets
    int      file;   // Which of its files to use, starts at 1
} MazeRoom;

// Special rooms with a single way in. The direction is added to these numbers of layouts.
enum MazeSpecial {
    MAZE_SPECIAL_NEXT      = 87, // With a way to the next level
    MAZE_SPECIAL_DOWN      = 91, // With a way to the level below
    MAZE_SPECIAL_DEN       = 95,
    MAZE_SPECIAL_COLDCROW  = 99,
    MAZE_SPECIAL_BONEBREAK = 147, // The rest belongs to crypts
    MAZE_SPECIAL_TREASURE  = 151
};

typedef struct MazePlan {
    MazeKind kind;
    int      rooms;
    uint32_t seed;
    int      specials[MAZE_MAX_SPECIALS];
    int      special_count;
} MazePlan;

// All rooms are connected.
typedef struct Maze {
    MazeRoom rooms[MAZE_MAX_ROOMS]; // Row by row
    int      room_count;
    int      entrance; // Index of the room with the way out
    int      columns;
    int      rows;
} Maze;

// The special rooms are never next to each other and never lead to other rooms. There are always enough rooms for them.
void Maze_Generate(Maze *maze, const MazePlan *plan);

#endif // ABYSS_MAZE_H
