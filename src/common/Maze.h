#ifndef ABYSS_MAZE_H
#define ABYSS_MAZE_H

#include <stdbool.h>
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
    MAZE_KIND_LAVA,
    MAZE_KIND_KEEP,  // Of Baal
    MAZE_KIND_HAREM, // This one and the following are rings of four rooms
    MAZE_KIND_CELLAR,
    MAZE_KIND_SPIDER,
    MAZE_KIND_TEMPLE,
    MAZE_KIND_ARCANE, // Four winding arms around a room in the middle
    MAZE_KIND_PIT,    // Three rooms in a line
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

// Rooms with a single way in that a level may have
typedef enum MazeSpecial {
    MAZE_SPECIAL_NEXT, // With a way to the next level
    MAZE_SPECIAL_DOWN, // With a way to the level below, or to a treasure
    MAZE_SPECIAL_WAYPOINT,
    MAZE_SPECIAL_DEN, // The rest belongs to single levels
    MAZE_SPECIAL_COLDCROW,
    MAZE_SPECIAL_BONEBREAK,
    MAZE_SPECIAL_TREASURE,
    MAZE_SPECIAL_FORGE,
    MAZE_SPECIAL_CATHEDRAL,
    MAZE_SPECIAL_RADAMENT,
    MAZE_SPECIAL_CUBE,
    MAZE_SPECIAL_ORIFICE,
    MAZE_SPECIAL_CHEST,
    MAZE_SPECIAL_ALTAR,  // The only room of its level
    MAZE_SPECIAL_EYE,    // The last room of a cave of spiders with one of the relics
    MAZE_SPECIAL_PORTAL, // To the Arcane Sanctuary, without stairs down
    MAZE_SPECIAL_COUNT
} MazeSpecial;

typedef struct MazePlan {
    MazeKind    kind;
    int         rooms;
    uint32_t    seed;
    MazeSpecial specials[MAZE_MAX_SPECIALS];
    int         special_count;
} MazePlan;

// All rooms are connected.
typedef struct Maze {
    MazeRoom rooms[MAZE_MAX_ROOMS]; // Row by row
    int      room_count;
    int      entrance; // Index of the room with the way out
    int      columns;
    int      rows;
} Maze;

// Not every kind has rooms for everything
bool Maze_HasSpecial(MazeKind kind, MazeSpecial special);

// The special rooms are never next to each other and never lead to other rooms. There are always enough rooms for them.
void Maze_Generate(Maze *maze, const MazePlan *plan);

#endif // ABYSS_MAZE_H
