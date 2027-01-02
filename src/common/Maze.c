#include "Maze.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define DIRECTIONS    4
#define THEME_ODDS    4 // One of this many rooms is special
#define MAX_ENTRANCES 4
#define NO_ROOM       (-1)
#define COURT_FILE    2 // The one that leads from south to north

#define WEST  ((unsigned)MAZE_EXIT_WEST)
#define EAST  ((unsigned)MAZE_EXIT_EAST)
#define SOUTH ((unsigned)MAZE_EXIT_SOUTH)
#define NORTH ((unsigned)MAZE_EXIT_NORTH)

// One entrance for each direction, the way most kinds have them
#define SINGLE_ENTRANCES {WEST, EAST, SOUTH, NORTH}

// Numbers of the layouts in the table of level presets
typedef struct MazeStyle {
    int      room; // The exits are added to these two
    int      layouts;
    int      theme;    // Zero if there are no such rooms
    int      entrance; // The number of its exits in the list is added
    int      entrance_layouts;
    unsigned entrances[MAX_ENTRANCES]; // The exits that the room with the way out can have
} MazeStyle;

#define RING_ROOMS 4

// Four rooms in a square, each one with an exit to both of its neighbors
typedef struct RingStyle {
    MazeKind kind;
    int      layouts;
    int      presets[RING_ROOMS];   // In the order of the places below
    int      waypoints[RING_ROOMS]; // Zero if the room is never like that
    int      nexts[RING_ROOMS];
} RingStyle;

static const RingStyle rings[] = {
    {MAZE_KIND_HAREM,  2, {355, 356, 354, 357},     {0},                      {0}                  },
    {MAZE_KIND_CELLAR, 2, {359, 360, 358, 361},     {0},                      {0}                  },
    {MAZE_KIND_SPIDER, 3, {660, 659, 662, 661},     {0},                      {0}                  },
    {MAZE_KIND_TEMPLE, 2, {1044, 1045, 1042, 1043}, {1051, 1052, 1049, 1050}, {0, 1048, 1046, 1047}},
};

// Top left, top right, bottom left and bottom right
static const unsigned ring_exits[RING_ROOMS] = {EAST | SOUTH, WEST | SOUTH, EAST | NORTH, WEST | NORTH};

static const MazeStyle styles[MAZE_KIND_COUNT] = {
    [MAZE_KIND_CAVE]      = {52,   2, 67,  83,   2, SINGLE_ENTRANCES                                                                      },
    [MAZE_KIND_CRYPT]     = {108,  2, 123, 139,  1, SINGLE_ENTRANCES                                                                      },
    [MAZE_KIND_BARRACKS]  = {167,  4, 182, 167,  1, {NORTH}                                                                               },
    [MAZE_KIND_JAIL]      = {205,  4, 220, 236,  1, SINGLE_ENTRANCES                                                                      },
    [MAZE_KIND_CATACOMBS] = {257,  4, 272, 288,  1, {WEST | EAST, SOUTH | NORTH, WEST | EAST | SOUTH | NORTH}                             },
    [MAZE_KIND_SEWER]     = {301,  2, 316, 332,  1, SINGLE_ENTRANCES                                                                      },
    [MAZE_KIND_TOMB] =
        {413,  3, 428, 444,  2, {WEST | EAST | SOUTH, WEST | EAST | NORTH, WEST | SOUTH | NORTH, EAST | SOUTH | NORTH}},
    [MAZE_KIND_LAIR]         = {481,  1, 0,   497,  1, SINGLE_ENTRANCES                                                                      },
    [MAZE_KIND_DUNGEON]      = {664,  3, 679, 695,  3, SINGLE_ENTRANCES                                                                      },
    [MAZE_KIND_KURAST_SEWER] = {704,  2, 719, 735,  1, {WEST | SOUTH, EAST | SOUTH, WEST | NORTH, EAST | NORTH}                              },
    [MAZE_KIND_DURANCE]      = {753,  2, 768, 784,  1, SINGLE_ENTRANCES                                                                      },
    [MAZE_KIND_LAVA]         = {836,  2, 0,   852,  2, {NORTH}                                                                               },
    [MAZE_KIND_KEEP] =
        {1058, 3, 0,   1074, 2, {WEST | EAST | NORTH, EAST | SOUTH | NORTH, WEST | SOUTH | NORTH, WEST | EAST | SOUTH}},
    [MAZE_KIND_ICE] = {1002, 3, 0,   1018, 1, SINGLE_ENTRANCES                                                                      },
};

typedef struct SpecialRoom {
    MazeKind    kind;
    MazeSpecial special;
    int         preset; // The direction is added
    int         layouts;
    bool        reversed;   // The directions are in the order north, south, east, west
    unsigned    directions; // The only ones that exist, zero for all
} SpecialRoom;

static const SpecialRoom special_rooms[] = {
    {MAZE_KIND_CAVE,         MAZE_SPECIAL_NEXT,      87,   2, false, 0          },
    {MAZE_KIND_CAVE,         MAZE_SPECIAL_DOWN,      91,   2, false, 0          },
    {MAZE_KIND_CAVE,         MAZE_SPECIAL_DEN,       95,   1, false, 0          },
    {MAZE_KIND_CAVE,         MAZE_SPECIAL_COLDCROW,  99,   1, false, 0          },
    {MAZE_KIND_CRYPT,        MAZE_SPECIAL_NEXT,      143,  1, false, 0          },
    {MAZE_KIND_CRYPT,        MAZE_SPECIAL_BONEBREAK, 147,  1, false, 0          },
    {MAZE_KIND_CRYPT,        MAZE_SPECIAL_TREASURE,  151,  1, false, 0          },
    {MAZE_KIND_BARRACKS,     MAZE_SPECIAL_NEXT,      198,  1, false, 0          },
    {MAZE_KIND_BARRACKS,     MAZE_SPECIAL_FORGE,     202,  1, false, 0          },
    {MAZE_KIND_JAIL,         MAZE_SPECIAL_NEXT,      240,  1, false, 0          },
    {MAZE_KIND_JAIL,         MAZE_SPECIAL_CATHEDRAL, 244,  1, false, 0          },
    {MAZE_KIND_JAIL,         MAZE_SPECIAL_WAYPOINT,  248,  1, false, 0          },
    {MAZE_KIND_CATACOMBS,    MAZE_SPECIAL_NEXT,      291,  2, false, 0          },
    {MAZE_KIND_CATACOMBS,    MAZE_SPECIAL_WAYPOINT,  295,  1, false, 0          },
    {MAZE_KIND_SEWER,        MAZE_SPECIAL_NEXT,      337,  1, false, 0          },
    {MAZE_KIND_SEWER,        MAZE_SPECIAL_RADAMENT,  341,  1, false, 0          },
    {MAZE_KIND_SEWER,        MAZE_SPECIAL_WAYPOINT,  345,  1, false, 0          },
    {MAZE_KIND_SEWER,        MAZE_SPECIAL_CHEST,     349,  1, false, 0          },
    {MAZE_KIND_TOMB,         MAZE_SPECIAL_NEXT,      448,  2, false, 0          },
    {MAZE_KIND_TOMB,         MAZE_SPECIAL_TREASURE,  452,  1, false, 0          },
    {MAZE_KIND_TOMB,         MAZE_SPECIAL_CUBE,      456,  1, false, 0          },
    {MAZE_KIND_TOMB,         MAZE_SPECIAL_ORIFICE,   460,  1, false, 0          },
    {MAZE_KIND_TOMB,         MAZE_SPECIAL_CHEST,     472,  1, false, 0          },
    {MAZE_KIND_TOMB,         MAZE_SPECIAL_WAYPOINT,  476,  1, false, 0          },
    {MAZE_KIND_LAIR,         MAZE_SPECIAL_NEXT,      501,  1, false, 0          },
    {MAZE_KIND_LAIR,         MAZE_SPECIAL_TREASURE,  507,  1, false, SOUTH      },
    {MAZE_KIND_DUNGEON,      MAZE_SPECIAL_NEXT,      699,  3, false, 0          },
    {MAZE_KIND_KURAST_SEWER, MAZE_SPECIAL_DOWN,      739,  1, false, 0          },
    {MAZE_KIND_KURAST_SEWER, MAZE_SPECIAL_CHEST,     743,  1, false, 0          },
    {MAZE_KIND_DURANCE,      MAZE_SPECIAL_NEXT,      788,  1, false, 0          },
    {MAZE_KIND_DURANCE,      MAZE_SPECIAL_WAYPOINT,  792,  1, false, 0          },
    {MAZE_KIND_ICE,          MAZE_SPECIAL_NEXT,      1022, 1, false, 0          },
    {MAZE_KIND_ICE,          MAZE_SPECIAL_DOWN,      1026, 1, false, 0          },
    {MAZE_KIND_LAVA,         MAZE_SPECIAL_FORGE,     853,  1, false, WEST | EAST},
    {MAZE_KIND_LAVA,         MAZE_SPECIAL_NEXT,      853,  1, false, SOUTH      }, // The bridge to Diablo
    {MAZE_KIND_KEEP,         MAZE_SPECIAL_NEXT,      1078, 2, true,  0          },
    {MAZE_KIND_KEEP,         MAZE_SPECIAL_WAYPOINT,  1082, 1, true,  0          },
    {MAZE_KIND_ICE,          MAZE_SPECIAL_WAYPOINT,  1034, 1, true,  0          },
};

static const int steps[DIRECTIONS][2] = {
    {-1, 0 },
    {1,  0 },
    {0,  1 },
    {0,  -1}
};

// The first room of the barracks opens to the courtyard in the south
static bool Maze__IsCourt(const MazeStyle *style) { return style == &styles[MAZE_KIND_BARRACKS]; }

static int Maze__Random(uint32_t *random, int limit) {
    *random ^= *random << 13;
    *random ^= *random >> 17;
    *random ^= *random << 5;
    return (int)(*random % (uint32_t)limit);
}

static int Maze__FindRoom(const Maze *maze, int count, int column, int row) {
    for (int i = 0; i < count; i++) {
        if (maze->rooms[i].column == column && maze->rooms[i].row == row) {
            return i;
        }
    }
    return NO_ROOM;
}

static int Maze__CompareRooms(const void *left, const void *right) {
    const MazeRoom *a = left;
    const MazeRoom *b = right;
    return a->row != b->row ? a->row - b->row : a->column - b->column;
}

static bool Maze__AddRoom(Maze *maze, int count, int from, int direction, bool court) {
    const int column = maze->rooms[from].column + steps[direction][0];
    const int row    = maze->rooms[from].row + steps[direction][1];
    // The first room is at 0, 0
    if (Maze__FindRoom(maze, count, column, row) != NO_ROOM || (court && column == 0 && row == 1)) {
        return false;
    }
    maze->rooms[from].exits |= 1U << direction;
    // Directions come in pairs of opposites
    maze->rooms[count] = (MazeRoom){.column = column, .row = row, .exits = 1U << (direction ^ 1)};
    return true;
}

static int Maze__CountEntrances(const MazeStyle *style) {
    int count = 0;
    while (count < MAX_ENTRANCES && style->entrances[count] != 0) {
        count++;
    }
    return count;
}

// Gives the first room all of its exits. Returns the number of rooms.
static int Maze__Begin(Maze *maze, const MazeStyle *style, uint32_t *random) {
    const unsigned exits = style->entrances[Maze__Random(random, Maze__CountEntrances(style))];
    int            count = 1;
    for (int i = 0; i < DIRECTIONS; i++) {
        count += (exits & (1U << i)) != 0 && Maze__AddRoom(maze, count, 0, i, Maze__IsCourt(style));
    }
    return count;
}

static int Maze__GetDirection(const MazeRoom *room) {
    int result = 0;
    while ((room->exits & (1U << result)) == 0) {
        result++;
    }
    return result;
}

static int Maze__FindEntrance(const MazeStyle *style, unsigned exits) {
    int result = 0;
    while (style->entrances[result] != exits) {
        result++;
    }
    return result;
}

static const SpecialRoom *Maze__FindSpecial(MazeKind kind, MazeSpecial special) {
    for (size_t i = 0; i < sizeof(special_rooms) / sizeof(special_rooms[0]); i++) {
        if (special_rooms[i].kind == kind && special_rooms[i].special == special) {
            return &special_rooms[i];
        }
    }
    return NULL;
}

static const RingStyle *Maze__FindRing(MazeKind kind) {
    for (size_t i = 0; i < sizeof(rings) / sizeof(rings[0]); i++) {
        if (rings[i].kind == kind) {
            return &rings[i];
        }
    }
    return NULL;
}

bool Maze_HasSpecial(MazeKind kind, MazeSpecial special) {
    const RingStyle *ring = Maze__FindRing(kind);
    if (ring != NULL) {
        return ((special == MAZE_SPECIAL_WAYPOINT || special == MAZE_SPECIAL_PORTAL) && kind == MAZE_KIND_CELLAR) ||
               (special == MAZE_SPECIAL_WAYPOINT && ring->waypoints[1] != 0) ||
               (special == MAZE_SPECIAL_NEXT && ring->nexts[1] != 0) ||
               (kind == MAZE_KIND_SPIDER && (special == MAZE_SPECIAL_EYE || special == MAZE_SPECIAL_TREASURE));
    }
    return Maze__FindSpecial(kind, special) != NULL || (kind == MAZE_KIND_TOMB && special == MAZE_SPECIAL_ALTAR);
}

#define CELLAR_WAYPOINT_FILE 3
#define SPIDER_EYE_ROOM      3
#define SPIDER_EYE           663
#define SPIDER_TREASURE_ROOM 2
#define SPIDER_TREASURE      664
#define CELLAR_LAST_FILE     4 // Of the first and the last room, which have the stairs down otherwise

// The layouts of the cellars have files for everything
static void Maze__ChangeCellar(Maze *maze, MazeSpecial special, int room) {
    if (special == MAZE_SPECIAL_WAYPOINT) {
        maze->rooms[room].file = CELLAR_WAYPOINT_FILE;
    } else if (special == MAZE_SPECIAL_PORTAL) {
        maze->rooms[0].file              = CELLAR_LAST_FILE;
        maze->rooms[RING_ROOMS - 1].file = CELLAR_LAST_FILE;
    }
}

// The first room keeps the way out, every special takes one of the others
static void Maze__GenerateRing(Maze *maze, const RingStyle *ring, const MazePlan *plan, uint32_t *random) {
    const int first  = 1 + Maze__Random(random, RING_ROOMS - 1);
    maze->room_count = RING_ROOMS;
    maze->columns    = 2;
    maze->rows       = 2;
    for (int i = 0; i < RING_ROOMS; i++) {
        maze->rooms[i] = (MazeRoom){.column = i % 2,
                                    .row    = i / 2,
                                    .exits  = ring_exits[i],
                                    .preset = ring->presets[i],
                                    .file   = 1 + Maze__Random(random, ring->layouts)};
    }
    for (int i = 0; i < plan->special_count && i < RING_ROOMS - 1; i++) {
        const int room = 1 + ((first - 1 + i) % (RING_ROOMS - 1));
        if (ring->kind == MAZE_KIND_CELLAR) {
            Maze__ChangeCellar(maze, plan->specials[i], room);
            continue;
        }
        if (ring->kind == MAZE_KIND_SPIDER) { // The layouts are the same with a chest
            const bool eye                                                   = plan->specials[i] == MAZE_SPECIAL_EYE;
            maze->rooms[eye ? SPIDER_EYE_ROOM : SPIDER_TREASURE_ROOM].preset = eye ? SPIDER_EYE : SPIDER_TREASURE;
            continue;
        }
        const int preset = plan->specials[i] == MAZE_SPECIAL_WAYPOINT ? ring->waypoints[room] : ring->nexts[room];
        if (preset != 0) {
            maze->rooms[room].preset = preset;
            maze->rooms[room].file   = 1;
        }
    }
}

// The sewers of Kurast have a way out in all four corners, each one leads to another place of the city
static bool Maze__PlaceCorners(Maze *maze, const MazeStyle *style, int common, bool place) {
    int found = 0;
    for (int corner = 0; corner < MAX_ENTRANCES; corner++) {
        for (int i = 0; i < common; i++) {
            if (maze->rooms[i].exits == style->entrances[corner]) {
                maze->rooms[i].preset = place ? style->entrance + corner : maze->rooms[i].preset;
                maze->rooms[i].file   = place ? 1 : maze->rooms[i].file;
                found++;
                break;
            }
        }
    }
    return found == MAX_ENTRANCES;
}

// Two of the rooms at the river have a waypoint in their second file. Only one of them keeps it.
static bool Maze__PlaceRiverWaypoint(Maze *maze, int common, bool place) {
    bool found = false;
    for (int i = 1; i < common; i++) {
        MazeRoom *room = &maze->rooms[i];
        if (room->exits == EAST || room->exits == (NORTH | EAST)) {
            room->file = place ? (found ? 1 : 2) : room->file;
            found      = true;
        }
    }
    return found;
}

// Picks the layouts of all rooms
static void Maze__Furnish(Maze *maze, const MazePlan *plan, const MazeStyle *style, int common, uint32_t *random) {
    for (int i = 0; i < maze->room_count; i++) {
        MazeRoom  *room  = &maze->rooms[i];
        const bool theme = Maze__Random(random, THEME_ODDS) == 0;
        room->file       = 1 + Maze__Random(random, style->layouts);
        if (i == 0) {
            const int entrance = Maze__FindEntrance(style, room->exits);
            room->preset       = style->entrance + (Maze__IsCourt(style) ? 0 : entrance);
            room->file         = room->file <= style->entrance_layouts ? room->file : 1;
            room->file         = Maze__IsCourt(style) ? COURT_FILE : room->file;
        } else if (i >= common) {
            const SpecialRoom *special   = Maze__FindSpecial(plan->kind, plan->specials[i - common]);
            const int          direction = Maze__GetDirection(room);
            room->preset = special->preset + (special->reversed ? DIRECTIONS - 1 - direction : direction);
            room->file   = room->file <= special->layouts ? room->file : 1;
        } else if (theme && style->theme != 0) {
            room->preset = style->theme + (int)room->exits;
            room->file   = 1;
        } else {
            room->preset = style->room + (int)room->exits;
        }
    }
}

// Moves the rooms so that none has a negative place, and sorts them. The first one is the entrance.
static void Maze__Arrange(Maze *maze) {
    int left = 0;
    int top  = 0;
    for (int i = 0; i < maze->room_count; i++) {
        left = maze->rooms[i].column < left ? maze->rooms[i].column : left;
        top  = maze->rooms[i].row < top ? maze->rooms[i].row : top;
    }
    const int column = -left;
    const int row    = -top;
    for (int i = 0; i < maze->room_count; i++) {
        MazeRoom *room  = &maze->rooms[i];
        room->column   -= left;
        room->row      -= top;
        maze->columns   = room->column >= maze->columns ? room->column + 1 : maze->columns;
        maze->rows      = room->row >= maze->rows ? room->row + 1 : maze->rows;
    }
    qsort(maze->rooms, (size_t)maze->room_count, sizeof(MazeRoom), Maze__CompareRooms);
    maze->entrance = Maze__FindRoom(maze, maze->room_count, column, row); // It was the first one, at 0, 0
}

#define ARMS           4
#define ARCANE_ROOMS   509 // The exits are added to these
#define ARCANE_LAYOUTS 4
#define ARCANE_CENTER  5   // The file with the waypoint and the portal
#define ARCANE_LAST    525 // The end of the arm with the summoner, the direction is added

// Every arm only goes outwards and to one side, so they never meet
static void Maze__GenerateArms(Maze *maze, const MazePlan *plan, uint32_t *random) {
    static const int sides[DIRECTIONS] = {2, 3, 1, 0};
    static const int files[]           = {1, 2, 3, 4}; // The third one has gaps with teleporters
    const int        rooms             = plan->rooms > MAZE_MAX_ROOMS ? MAZE_MAX_ROOMS : plan->rooms;
    const int        length            = rooms > ARMS ? (rooms - 1) / ARMS : 1;
    const int        last              = Maze__Random(random, ARMS);
    int              count             = 1;
    for (int arm = 0; arm < ARMS; arm++) {
        int from = 0;
        for (int i = 0; i < length; i++) {
            const int direction  = i > 0 && Maze__Random(random, 2) == 0 ? sides[arm] : arm;
            count               += Maze__AddRoom(maze, count, from, direction, false);
            from                 = count - 1;
        }
    }
    maze->room_count = count;
    for (int i = 0; i < count; i++) {
        MazeRoom  *room = &maze->rooms[i];
        const bool end  = (room->exits & (room->exits - 1)) == 0;
        room->preset    = ARCANE_ROOMS + (int)room->exits;
        room->file      = end ? 1 : files[Maze__Random(random, ARCANE_LAYOUTS)];
        room->file      = i == 0 ? ARCANE_CENTER : room->file;
        if (i == (last + 1) * length) {
            room->preset = ARCANE_LAST + Maze__GetDirection(room);
        }
    }
    Maze__Arrange(maze);
}

#define PIT_ROOMS   3
#define PIT_LAYOUTS 2

static void Maze__GenerateLine(Maze *maze, uint32_t *random) {
    // The first, the middle and the last room of a line from north to south and one from west to east
    static const int presets[2][PIT_ROOMS] = {
        {1054, 1058, 1053},
        {1055, 1057, 1056}
    };
    const int across = Maze__Random(random, 2);
    for (int i = 0; i < PIT_ROOMS; i++) {
        if (i > 0) {
            Maze__AddRoom(maze, i, i - 1, across == 0 ? 2 : 1, false);
        }
        maze->rooms[i].preset = presets[across][i];
        maze->rooms[i].file   = 1 + Maze__Random(random, PIT_LAYOUTS);
    }
    maze->room_count = PIT_ROOMS;
    Maze__Arrange(maze);
}

#define MAX_TRIES 10000

// Connects all rooms and some more, the special ones come last. Returns the number of the others, or zero if it got
// stuck.
static int Maze__Grow(Maze *maze, const MazeStyle *style, const MazePlan *plan, int more, uint32_t *random) {
    int       count  = Maze__Begin(maze, style, random);
    const int least  = count + plan->special_count;
    const int rooms  = (plan->rooms < least ? least : plan->rooms) + more;
    maze->room_count = rooms > MAZE_MAX_ROOMS ? MAZE_MAX_ROOMS : rooms;
    const int common = maze->room_count - plan->special_count;
    for (int tries = 0; tries < MAX_TRIES && count < maze->room_count; tries++) {
        // The entrance keeps its exits
        const int          others    = count < common ? count : common;
        const int          from      = 1 + Maze__Random(random, others - 1);
        const int          direction = Maze__Random(random, DIRECTIONS);
        const SpecialRoom *special =
            count < common ? NULL : Maze__FindSpecial(plan->kind, plan->specials[count - common]);
        if (special == NULL || special->directions == 0 || (special->directions & (1U << (direction ^ 1))) != 0) {
            count += Maze__AddRoom(maze, count, from, direction, Maze__IsCourt(style));
        }
    }
    const bool whole = count == maze->room_count &&
                       (plan->kind != MAZE_KIND_KURAST_SEWER || Maze__PlaceCorners(maze, style, common, false)) &&
                       (plan->kind != MAZE_KIND_LAVA || Maze__PlaceRiverWaypoint(maze, common, false));
    return whole ? common : 0;
}

#define ALTAR_ROOM 480

static bool Maze__IsAltar(const MazePlan *plan) {
    for (int i = 0; i < plan->special_count; i++) {
        if (plan->specials[i] == MAZE_SPECIAL_ALTAR) {
            return true;
        }
    }
    return false;
}

void Maze_Generate(Maze *maze, const MazePlan *plan) {
    const MazeStyle *style  = &styles[plan->kind];
    uint32_t         random = plan->seed == 0 ? 1 : plan->seed;
    for (int i = 0; i < 8; i++) {
        Maze__Random(&random, 1); // Similar seeds start with similar numbers
    }
    memset(maze, 0, sizeof(*maze));
    const RingStyle *ring = Maze__FindRing(plan->kind);
    if (ring != NULL) {
        Maze__GenerateRing(maze, ring, plan, &random);
        return;
    }
    if (plan->kind == MAZE_KIND_ARCANE) {
        Maze__GenerateArms(maze, plan, &random);
        return;
    }
    if (plan->kind == MAZE_KIND_PIT) {
        Maze__GenerateLine(maze, &random);
        return;
    }
    if (Maze__IsAltar(plan)) {
        *maze = (Maze){.rooms = {{.preset = ALTAR_ROOM, .file = 1}}, .room_count = 1, .columns = 1, .rows = 1};
        return;
    }
    int common = Maze__Grow(maze, style, plan, 0, &random);
    for (int tries = 1; common == 0; tries++) { // There was no room for everything, in the end it needs more
        memset(maze, 0, sizeof(*maze));
        common = Maze__Grow(maze, style, plan, tries / 10, &random);
    }
    Maze__Furnish(maze, plan, style, common, &random);
    if (plan->kind == MAZE_KIND_KURAST_SEWER) {
        Maze__PlaceCorners(maze, style, common, true);
    } else if (plan->kind == MAZE_KIND_LAVA) {
        Maze__PlaceRiverWaypoint(maze, common, true);
    }
    Maze__Arrange(maze);
}
