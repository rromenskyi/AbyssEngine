#include "Jungle.h"
#include <stdbool.h>
#include <string.h>

#define CHUNK         WILDERNESS_CHUNK_SIZE
#define BLOCK         32 // Size of a layout of the jungle in tiles
#define COLUMNS       2
#define ROWS          6
#define CLEARINGS     3  // Files of each clearing. Only the first two have ways to other levels
#define SHIFT_ODDS    4  // The river changes its side in one of this many rows
#define CITY_COLUMNS  10 // Of the city, in chunks
#define CITY_ROWS     8
#define PLACE_TRIES   80
#define MAX_PLACES    5
#define ARRIVAL_DEPTH 4

// Sides to which the river goes, as in the order of the layouts
enum River { RIVER_WEST = 1, RIVER_EAST = 2, RIVER_SOUTH = 4, RIVER_NORTH = 8 };

// Numbers of the layouts in the table of level presets
enum Preset {
    PRESET_RIVER        = 529, // The sides are added
    PRESET_STRAIGHT_W   = 569, // From south to north, with a path to the west
    PRESET_STRAIGHT_E   = 570,
    PRESET_HEAD         = 573, // In front of the town
    PRESET_TAIL         = 574, // In front of the city
    PRESET_SPIDERS      = 575, // Clearings with a path to the west, those to the east follow
    PRESET_MARSH        = 585,
    PRESET_FLAYERS      = 595,
    PRESET_BRIDGE       = 652,
    PRESET_TRAVINCAL_NW = 653
};

typedef struct Place {
    int preset;
    int file;
    int width; // In chunks
    int height;
} Place;

// Numbers of the layouts of a quarter of the city
typedef struct City {
    int   border; // North, south, east, west, and the corners
    int   border_files[4];
    int   gate;        // The one in the north, that in the south follows
    int   south_width; // Of the gate in chunks
    int   houses;      // One chunk, tall, wide, and large ones
    int   house_files[4];
    Place places[MAX_PLACES]; // That are always there
} City;

static const City cities[] = {
    {605, {2, 2, 2, 2}, 613, 2, 615, {4, 2, 3, 3}, {{0}}                                                           },
    {619,
     {2, 2, 2, 2},
     627,                    1,
     632,                            {5, 4, 4, 4},
     {{630, 1, 2, 2}, {630, 2, 2, 2}, {629, 1, 1, 1}, {629, 2, 1, 1}, {631, 1, 1, 1}}                              },
    {636, {2, 3, 2, 2}, 644, 1, 648, {5, 3, 2, 4}, {{647, 1, 2, 2}, {647, 2, 2, 2}, {646, 1, 1, 1}, {646, 2, 1, 1}}},
};

#define GATE_COLUMN 4 // Of all gates of the city, so that the levels fit together

typedef struct Generator {
    Wilderness *result;
    uint32_t    random;
    bool        used[CITY_ROWS][CITY_COLUMNS];
} Generator;

static uint32_t Jungle__Mix(uint32_t value) {
    value ^= value >> 16;
    value *= 0x45D9F3BU;
    value ^= value >> 15;
    value *= 0x2C1B3C6DU;
    return value ^ (value >> 14);
}

static int Jungle__Random(Generator *generator, int limit) {
    generator->random ^= generator->random << 13;
    generator->random ^= generator->random >> 17;
    generator->random ^= generator->random << 5;
    return (int)(generator->random % (uint32_t)limit);
}

int Jungle_GetRiver(JungleKind kind, uint32_t seed) {
    return (int)(Jungle__Mix(seed ^ (0x21FE2U + (uint32_t)kind)) % COLUMNS);
}

// All positions and sizes are in tiles
static void Jungle__Add(Generator *generator, int preset, int file, int x, int y, int width, int height, bool closed) {
    Wilderness *result = generator->result;
    if (result->piece_count < WILDERNESS_MAX_PIECES) {
        result->pieces[result->piece_count++] = (WildernessPiece){preset, file, x, y, width, height, closed};
    }
}

static void Jungle__AddPass(Wilderness *result, WildernessSide side, int x, int width) {
    const bool north                     = side == WILDERNESS_NORTH;
    const int  y                         = north ? 0 : result->bottom - CHUNK;
    const int  arrival                   = north ? ARRIVAL_DEPTH + 1 : result->bottom - ARRIVAL_DEPTH - 2;
    result->passes[result->pass_count++] = (WildernessPass){
        side, x, y, width, {x + (width / 2), arrival}
    };
}

static void Jungle__PlaceBlock(Generator *generator, int preset, int file, int column, int row) {
    Jungle__Add(generator, preset, file, column * BLOCK, row * BLOCK, BLOCK, BLOCK, false);
}

static void Jungle__PlaceRiver(Generator *generator, unsigned sides, int column, int row) {
    Jungle__PlaceBlock(generator, PRESET_RIVER + (int)sides, 1 + Jungle__Random(generator, 3), column, row);
}

// Fills the rows of a level with the river and the clearings beside it. Rows are counted from the south.
static void Jungle__FillRows(Generator *generator, JungleKind kind, int first, int last, int from, int to) {
    static const int clearings[]  = {PRESET_SPIDERS, PRESET_MARSH, PRESET_FLAYERS};
    bool             shifts[ROWS] = {false};
    int              straight     = last - first + 1;
    // It has to end on the right side, and at least as many rows as there are clearings stay straight
    for (int row = first, side = from; row <= last; row++) {
        const bool chance  = straight > CLEARINGS + 1 && Jungle__Random(generator, SHIFT_ODDS) == 0;
        const bool needed  = row == last && side != to;
        shifts[row]        = row == last ? needed : chance;
        straight          -= shifts[row];
        side               = shifts[row] ? 1 - side : side;
    }
    int order[CLEARINGS] = {1, 2, 3};
    for (int i = CLEARINGS - 1; i > 0; i--) {
        const int other = Jungle__Random(generator, i + 1);
        const int file  = order[i];
        order[i]        = order[other];
        order[other]    = file;
    }
    int placed = 0;
    for (int row = first, side = from; row <= last; row++) {
        const int      y     = ROWS - 1 - row;
        const int      other = 1 - side;
        const unsigned way   = side == 0 ? RIVER_EAST : RIVER_WEST;
        const unsigned back  = side == 0 ? RIVER_WEST : RIVER_EAST;
        if (shifts[row]) {
            Jungle__PlaceRiver(generator, RIVER_SOUTH | way, side, y);
            Jungle__PlaceRiver(generator, RIVER_NORTH | back, other, y);
            side = other;
        } else if (placed < CLEARINGS) {
            const int file = order[placed++];
            Jungle__PlaceBlock(generator, side == 0 ? PRESET_STRAIGHT_E : PRESET_STRAIGHT_W, 1, side, y);
            Jungle__PlaceBlock(generator, clearings[kind] + (side == 0 ? 0 : 1), file, other, y);
            if (file == 1) {
                generator->result->goal = (PathPoint){(other * BLOCK) + (BLOCK / 2), (y * BLOCK) + (BLOCK / 2)};
            }
        } else { // An arm of the river
            Jungle__PlaceRiver(generator, RIVER_SOUTH | RIVER_NORTH | way, side, y);
            Jungle__PlaceRiver(generator, back, other, y);
        }
    }
}

static void Jungle__GrowJungle(Generator *generator, JungleKind kind, uint32_t seed) {
    Wilderness *result = generator->result;
    const int   to     = Jungle_GetRiver(kind, seed);
    const int   from   = kind == JUNGLE_SPIDER_FOREST ? 1 - to : Jungle_GetRiver((JungleKind)(kind - 1), seed);
    result->right      = COLUMNS * BLOCK;
    result->bottom     = ROWS * BLOCK;
    const bool head    = kind == JUNGLE_SPIDER_FOREST;
    const bool tail    = kind == JUNGLE_FLAYER;
    Jungle__FillRows(generator, kind, head ? 1 : 0, tail ? ROWS - 2 : ROWS - 1, from, to);
    if (head) {
        Jungle__Add(generator, PRESET_HEAD, 2 - from, 0, (ROWS - 1) * BLOCK, COLUMNS * BLOCK, BLOCK, false);
    }
    if (tail) {
        Jungle__Add(generator, PRESET_TAIL, 2 - to, 0, 0, COLUMNS * BLOCK, BLOCK, false);
    }
    // More of the jungle on both sides, without ways
    for (int i = 0; i < ROWS * COLUMNS; i++) {
        Jungle__Add(generator, PRESET_RIVER + RIVER_NORTH, 1, i % COLUMNS == 0 ? -CHUNK : result->right,
                    i / COLUMNS * BLOCK, CHUNK, BLOCK, true);
    }
    if (head) {
        Jungle__AddPass(result, WILDERNESS_SOUTH, 3 * CHUNK, CHUNK);
    } else {
        Jungle__AddPass(result, WILDERNESS_SOUTH, 0, COLUMNS * BLOCK);
    }
    Jungle__AddPass(result, WILDERNESS_NORTH, tail ? GATE_COLUMN * CHUNK : 0, tail ? 2 * CHUNK : COLUMNS * BLOCK);
}

static bool Jungle__IsFree(const Generator *generator, int column, int row, int width, int height) {
    bool free = column + width <= CITY_COLUMNS && row + height <= CITY_ROWS;
    for (int i = 0; free && i < width * height; i++) {
        free = !generator->used[row + (i / width)][column + (i % width)];
    }
    return free;
}

// Positions and sizes are in chunks
static void Jungle__PlaceHouse(Generator *generator, const Place *place, int column, int row) {
    for (int i = 0; i < place->width * place->height; i++) {
        generator->used[row + (i / place->width)][column + (i % place->width)] = true;
    }
    Jungle__Add(generator, place->preset, place->file, column * CHUNK, row * CHUNK, place->width * CHUNK,
                place->height * CHUNK, false);
}

static void Jungle__PlaceWalls(Generator *generator, const City *city) {
    const bool large = city->gate == cities[2].gate; // The last gate is a building
    const int  last  = CITY_COLUMNS - 1;
    const int  end   = CITY_ROWS - 1;
    Jungle__PlaceHouse(generator, &(Place){city->gate, 1, large ? 2 : 1, large ? 2 : 1}, GATE_COLUMN, 0);
    Jungle__PlaceHouse(generator, &(Place){city->gate + 1, 1, city->south_width, 1}, GATE_COLUMN, end);
    for (int i = 0; i < CITY_COLUMNS * CITY_ROWS; i++) {
        const int column = i % CITY_COLUMNS;
        const int row    = i / CITY_COLUMNS;
        int       kind   = -1;
        if (column == 0 || column == last) {
            const bool west = column == 0;
            kind            = row == 0 ? (west ? 5 : 4) : (row == end ? (west ? 7 : 6) : (west ? 3 : 2));
        } else if (row == 0 || row == end) {
            kind = row == 0 ? 0 : 1;
        }
        if (kind >= 0 && !generator->used[row][column]) {
            const int file = kind < 4 ? 1 + Jungle__Random(generator, city->border_files[kind]) : 1;
            Jungle__PlaceHouse(generator, &(Place){city->border + kind, file, 1, 1}, column, row);
        }
    }
}

static void Jungle__BuildCity(Generator *generator, JungleKind kind) {
    static const int sizes[4][2] = {
        {1, 1},
        {1, 2},
        {2, 1},
        {2, 2}
    };
    const City *city   = &cities[kind - JUNGLE_LOWER_KURAST];
    Wilderness *result = generator->result;
    result->right      = CITY_COLUMNS * CHUNK;
    result->bottom     = CITY_ROWS * CHUNK;
    Jungle__PlaceWalls(generator, city);
    for (int i = 0; i < MAX_PLACES && city->places[i].preset != 0; i++) {
        const Place *place = &city->places[i];
        for (int tries = 0; tries < PLACE_TRIES; tries++) {
            const int column = 1 + Jungle__Random(generator, CITY_COLUMNS - 2);
            const int row    = 1 + Jungle__Random(generator, CITY_ROWS - 2);
            if (Jungle__IsFree(generator, column, row, place->width, place->height)) {
                Jungle__PlaceHouse(generator, place, column, row);
                break;
            }
        }
    }
    for (int i = 0; i < CITY_COLUMNS * CITY_ROWS; i++) {
        const int column = i % CITY_COLUMNS;
        const int row    = i / CITY_COLUMNS;
        int       size   = Jungle__Random(generator, 4);
        while (size > 0 && !Jungle__IsFree(generator, column, row, sizes[size][0], sizes[size][1])) {
            size--;
        }
        if (!generator->used[row][column]) {
            const int file = 1 + Jungle__Random(generator, city->house_files[size]);
            Jungle__PlaceHouse(generator, &(Place){city->houses + size, file, sizes[size][0], sizes[size][1]}, column,
                               row);
        }
    }
    const int gate = GATE_COLUMN * CHUNK;
    Jungle__AddPass(result, WILDERNESS_SOUTH, gate, city->south_width * CHUNK);
    Jungle__AddPass(result, WILDERNESS_NORTH, kind == JUNGLE_UPPER_KURAST ? gate + (CHUNK / 2) : gate, CHUNK);
    result->goal = (PathPoint){result->right / 2, result->bottom / 2};
    if (kind == JUNGLE_LOWER_KURAST) { // These two have no layout with a waypoint
        result->waypoint = (PathPoint){gate + CHUNK, result->bottom - CHUNK - 1};
    } else if (kind == JUNGLE_UPPER_KURAST) {
        result->waypoint = (PathPoint){gate + CHUNK + 2, result->bottom - CHUNK + 1};
    }
}

static void Jungle__PlaceTemple(Generator *generator) {
    Wilderness *result = generator->result;
    result->right      = 64;
    result->bottom     = 64;
    for (int i = 0; i < 6; i++) {
        static const int columns[] = {0, 16, 48, 64};
        Jungle__Add(generator, PRESET_TRAVINCAL_NW + i, 1, columns[i % 3], i / 3 * BLOCK,
                    columns[(i % 3) + 1] - columns[i % 3], BLOCK, false);
    }
    Jungle__AddPass(result, WILDERNESS_SOUTH, 28, CHUNK);
    result->goal = (PathPoint){32, 20};
}

void Jungle_Generate(Wilderness *result, JungleKind kind, uint32_t seed) {
    Generator generator = {.result = result, .random = Jungle__Mix(seed ^ (0x106E1U + (uint32_t)kind))};
    memset(result, 0, sizeof(*result));
    generator.random += generator.random == 0;
    if (kind <= JUNGLE_FLAYER) {
        Jungle__GrowJungle(&generator, kind, seed);
    } else if (kind <= JUNGLE_UPPER_KURAST) {
        Jungle__BuildCity(&generator, kind);
    } else if (kind == JUNGLE_TRAVINCAL) {
        Jungle__PlaceTemple(&generator);
    } else {
        result->right  = 48;
        result->bottom = 16;
        Jungle__Add(&generator, PRESET_BRIDGE, 1, 0, 0, result->right, result->bottom, false);
        Jungle__AddPass(result, WILDERNESS_SOUTH, 20, CHUNK);
        Jungle__AddPass(result, WILDERNESS_NORTH, 20, CHUNK);
        result->goal = (PathPoint){result->right / 2, result->bottom / 2};
    }
    result->left    = -CHUNK;
    result->top     = -CHUNK;
    result->right  += CHUNK;
    result->bottom += CHUNK;
}
