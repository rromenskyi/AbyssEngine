#ifndef ABYSS_WILDERNESS_H
#define ABYSS_WILDERNESS_H

#include "PathFinder.h"

#define WILDERNESS_TOWN_WIDTH  56 // In tiles
#define WILDERNESS_TOWN_HEIGHT 40
#define WILDERNESS_CHUNK_SIZE  8
#define WILDERNESS_MAX_PIECES  200
#define WILDERNESS_MAX_ROAD    24
#define WILDERNESS_OPEN        0  // Piece without a layout: open ground
#define WILDERNESS_DEN         52 // Layout with the entrance to the Den of Evil

// The side of the town with the exit, in the order of the town layouts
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

// The Blood Moor around the Act I town. The town is at 0, 0, so positions may be negative.
typedef struct Wilderness {
    WildernessPiece pieces[WILDERNESS_MAX_PIECES]; // Later ones replace earlier ones where they overlap
    int             piece_count;
    PathPoint       road[WILDERNESS_MAX_ROAD]; // Corners of the road, in corners of tiles
    int             road_length;
    int             left; // Bounds of everything, with a margin for the woods around it
    int             top;
    int             right;
    int             bottom;
} Wilderness;

void Wilderness_Generate(Wilderness *wilderness, WildernessSide side, uint32_t seed);

// Returns the sub index of the floor tile for a road that covers the given corners of the tile
int Wilderness_GetRoadTile(bool top_left, bool top_right, bool bottom_left, bool bottom_right);

#endif // ABYSS_WILDERNESS_H
