#ifndef ABYSS_WILDERNESS_H
#define ABYSS_WILDERNESS_H

#include "PathFinder.h"

#define WILDERNESS_TOWN_WIDTH      56 // In tiles
#define WILDERNESS_TOWN_HEIGHT     40
#define WILDERNESS_CHUNK_SIZE      8
#define WILDERNESS_MAX_PIECES      200
#define WILDERNESS_MAX_ROAD        24
#define WILDERNESS_OPEN            0  // Piece without a layout: open ground
#define WILDERNESS_DEN             52 // Layout with the entrance to the Den of Evil
#define WILDERNESS_CAMP            44 // Layout of the camp of Bishibosh
#define WILDERNESS_CAMP_OF_CARVERS 43
#define WILDERNESS_COTTAGE         47
#define WILDERNESS_TREE            161 // Layout of the tree of Inifuss
#define WILDERNESS_CAIRN           160 // Layout of the Cairn Stones
#define WILDERNESS_CAVE            51  // Layout with the entrance to a cave
#define WILDERNESS_GRAVEYARD       108 // Layout of the Burial Grounds
#define WILDERNESS_MAX_PASSES      3
#define WILDERNESS_BOOK            162 // Layout of the book that tells about the Countess
#define WILDERNESS_TOWER           163 // Layout with the way into her tower

// Sides of a map. For the Blood Moor it is the side of the town with the exit, in the order of the town layouts.
typedef enum WildernessSide {
    WILDERNESS_NORTH,
    WILDERNESS_EAST,
    WILDERNESS_SOUTH,
    WILDERNESS_WEST,
    WILDERNESS_SIDE_COUNT
} WildernessSide;

typedef struct WildernessPiece {
    int  preset; // Number of the layout in the table of level presets, or WILDERNESS_OPEN
    int  file;   // Which of its files to use, starts at 1
    int  x;      // In tiles
    int  y;
    int  width;
    int  height;
    bool closed; // Nobody can walk here, whatever the layout says
} WildernessPiece;

// A gap in the woods that leads to the next wilderness
typedef struct WildernessPass {
    WildernessSide side;
    int            x; // The chunk with the gap, in tiles
    int            y;
    int            width;   // Along the edge of the map, in tiles
    PathPoint      arrival; // Where those who come from the other side start, in tiles
} WildernessPass;

// The Blood Moor around the Act I town, or the Cold Plains. The town is at 0, 0, so positions may be negative.
typedef struct Wilderness {
    WildernessPiece pieces[WILDERNESS_MAX_PIECES]; // Later ones replace earlier ones where they overlap
    int             piece_count;
    PathPoint       road[WILDERNESS_MAX_ROAD]; // Corners of the road, in corners of tiles
    int             road_length;
    PathPoint       branch[WILDERNESS_MAX_ROAD]; // Another road, it connects the pass with the first one
    int             branch_length;
    PathPoint       side_road[2]; // A short one in front of the pass to the Burial Grounds
    int             side_road_length;
    WildernessPass  passes[WILDERNESS_MAX_PASSES]; // The first one of all but the Blood Moor leads back
    int             pass_count;
    PathPoint       portal;   // In front of a gate to hell, zero if there is none
    PathPoint       waypoint; // In the middle of the road of the Cold Plains, in tiles
    PathPoint       goal;     // The center of what the road leads to, in tiles
    int             left;     // Bounds of everything, with a margin for the woods around it
    int             top;
    int             right;
    int             bottom;
} Wilderness;

void Wilderness_Generate(Wilderness *wilderness, WildernessSide side, uint32_t seed);

// What makes the levels behind the Blood Moor different
typedef struct WildernessPlan {
    int      goal; // The layout the road leads to
    bool     back; // Has a pass to the level before, the road begins at the cave otherwise
    bool     cave;
    bool     onward; // Has another pass on the far side
    bool     beside; // Has a third one to the Burial Grounds
    uint32_t salt;   // Makes other random numbers of the same seed
    int      extra;  // A layout of one chunk that is there as well, or zero
} WildernessPlan;

// Creates a level behind a pass. The side is that of the town in the Blood Moor, all these levels go on in one line.
void Wilderness_GenerateLevel(Wilderness *wilderness, const WildernessPlan *plan, WildernessSide side, uint32_t seed);

// Creates the Burial Grounds, a small level with a single pass that leads back
void Wilderness_GenerateGraveyard(Wilderness *wilderness, WildernessSide side, uint32_t seed);

bool Wilderness_IsInPass(const WildernessPass *pass, double x, double y); // Whether somebody leaves there, in tiles

// How far it is from there to the edge of the map, in tiles. Below zero behind it, and a large number beside the pass.
double    Wilderness_GetDepth(const WildernessPass *pass, double x, double y);
PathPoint Wilderness_GetNext(const WildernessPass *pass);                // The chunk behind the edge, in tiles
bool      Wilderness_IsRoad(const Wilderness *wilderness, int x, int y); // Whether a corner of tiles is on a road

// Returns the sub index of the floor tile for a road that covers the given corners of the tile
int Wilderness_GetRoadTile(bool top_left, bool top_right, bool bottom_left, bool bottom_right);

#endif // ABYSS_WILDERNESS_H
