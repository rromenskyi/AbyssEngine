#include "Mesa.h"
#include <stdbool.h>
#include <string.h>

#define CHUNK          WILDERNESS_CHUNK_SIZE
#define MAX_COLUMNS    10 // Chunks
#define MAX_ROWS       10
#define GATE_ROWS      3  // Of the stairs to the fortress
#define GATE_ENTRANCE  16 // In the layout of the stairs, in tiles
#define ARRIVAL_DEPTH  3
#define PLACE_ATTEMPTS 80
#define BORDER_FILES   3
#define BORDER_PASS    4 // The file with a path to the next level
#define SIZE_COUNT     5
#define SANCTUARY_PART 24 // Tiles

// Numbers of the layouts in the table of level presets
enum Preset {
    PRESET_GATE         = 798,
    PRESET_BORDER_SOUTH = 799,
    PRESET_BORDER_WEST  = 800,
    PRESET_BORDER_NORTH = 801,
    PRESET_BORDER_EAST  = 802,
    PRESET_CORNER_SW    = 803,
    PRESET_CORNER_NW    = 804,
    PRESET_CORNER_NE    = 805,
    PRESET_CORNER_SE    = 806,
    PRESET_STAIRS       = 811,
    PRESET_IZUAL        = 822,
    PRESET_ENTRY        = 857, // Of the sanctuary
    PRESET_ARM_WEST     = 858,
    PRESET_ARM_EAST     = 859,
    PRESET_ARM_SOUTH    = 860,
    PRESET_ARM_NORTH    = 861,
    PRESET_HEART        = 862
};

// In chunks, from the largest to the smallest
static const int sizes[SIZE_COUNT][2] = {
    {3, 3},
    {2, 2},
    {2, 1},
    {1, 2},
    {1, 1}
};

static const struct {
    int columns;
    int rows;
    int goal;              // The layout that is always there, one chunk, or zero
    int first;             // Layouts in the order of the sizes
    int files[SIZE_COUNT]; // How many there are of each
    int pits;              // The same without the largest size, or zero
} kinds[MESA_KIND_COUNT] = {
    [MESA_OUTER_STEPPES] = {10, 8, 0, 812, {5, 5, 5, 5, 5}, 828},
    [MESA_PLAINS]        = {8, 10, PRESET_IZUAL, 817, {5, 5, 5, 5, 5}, 832},
    [MESA_CITY]          = {10, 8, PRESET_STAIRS, 823, {4, 4, 4, 4, 5}, 0},
    [MESA_SANCTUARY]     = {0},
};

#define PIT_ODDS  4 // One of this many places
#define PIT_FILES 3

typedef struct Generator {
    Wilderness *result;
    uint32_t    random;
    int         columns;
    int         rows;
    bool        used[MAX_ROWS][MAX_COLUMNS];
} Generator;

static uint32_t Mesa__Mix(uint32_t value) {
    value ^= value >> 16;
    value *= 0x45D9F3BU;
    value ^= value >> 15;
    value *= 0x2C1B3C6DU;
    return value ^ (value >> 14);
}

static int Mesa__Random(Generator *generator, int limit) {
    generator->random ^= generator->random << 13;
    generator->random ^= generator->random >> 17;
    generator->random ^= generator->random << 5;
    return (int)(generator->random % (uint32_t)limit);
}

static WildernessSide Mesa__GetOpposite(WildernessSide side) {
    return (WildernessSide)((side + (WILDERNESS_SIDE_COUNT / 2)) % WILDERNESS_SIDE_COUNT);
}

WildernessSide Mesa_GetWayOn(MesaKind kind, uint32_t seed) {
    WildernessSide result = WILDERNESS_EAST;
    WildernessSide back   = WILDERNESS_WEST;
    for (int i = 0; i <= (int)kind; i++) { // Any side but the one where the hero comes from
        result = (WildernessSide)((back + 1 + (Mesa__Mix(seed + 77 + (uint32_t)i) % (WILDERNESS_SIDE_COUNT - 1))) %
                                  WILDERNESS_SIDE_COUNT);
        back   = Mesa__GetOpposite(result);
    }
    return result;
}

static void Mesa__Add(Generator *generator, int preset, int file, int x, int y, int width, int height, bool closed) {
    Wilderness *result = generator->result;
    if (result->piece_count < WILDERNESS_MAX_PIECES) {
        result->pieces[result->piece_count++] = (WildernessPiece){preset, file, x, y, width, height, closed};
    }
}

static bool Mesa__IsFree(const Generator *generator, int column, int row, const int size[2]) {
    bool free = column + size[0] <= generator->columns && row + size[1] <= generator->rows;
    for (int i = 0; free && i < size[0] * size[1]; i++) {
        free = !generator->used[row + (i / size[0])][column + (i % size[0])];
    }
    return free;
}

// Positions and sizes are in chunks
static void Mesa__Place(Generator *generator, int preset, int file, int column, int row, const int size[2]) {
    for (int i = 0; i < size[0] * size[1]; i++) {
        generator->used[row + (i / size[0])][column + (i % size[0])] = true;
    }
    Mesa__Add(generator, preset, file, column * CHUNK, row * CHUNK, size[0] * CHUNK, size[1] * CHUNK, false);
}

// The stairs of the fortress take a part of the border in the west
static void Mesa__PlaceGate(Generator *generator) {
    const int size[2] = {1, GATE_ROWS};
    const int row     = 2 + Mesa__Random(generator, generator->rows - GATE_ROWS - 3);
    const int y       = (row * CHUNK) + GATE_ENTRANCE;
    Mesa__Place(generator, PRESET_GATE, 1, 0, row, size);
    generator->result->passes[generator->result->pass_count++] = (WildernessPass){
        WILDERNESS_WEST, 0, y, CHUNK, {ARRIVAL_DEPTH + 2, y + 2}
    };
}

static void Mesa__OpenPass(Generator *generator, WildernessSide side) {
    static const int borders[WILDERNESS_SIDE_COUNT] = {PRESET_BORDER_NORTH, PRESET_BORDER_EAST, PRESET_BORDER_SOUTH,
                                                       PRESET_BORDER_WEST};
    const bool       across                         = side == WILDERNESS_NORTH || side == WILDERNESS_SOUTH;
    const int        place    = 2 + Mesa__Random(generator, (across ? generator->columns : generator->rows) - 4);
    const int        column   = across ? place : (side == WILDERNESS_WEST ? 0 : generator->columns - 1);
    const int        row      = across ? (side == WILDERNESS_NORTH ? 0 : generator->rows - 1) : place;
    const int        x        = column * CHUNK;
    const int        y        = row * CHUNK;
    PathPoint        arrival  = {x + (CHUNK / 2), y + (CHUNK / 2)}; // One chunk further inside
    arrival.x                += across ? 0 : (side == WILDERNESS_WEST ? ARRIVAL_DEPTH : -ARRIVAL_DEPTH);
    arrival.y                += across ? (side == WILDERNESS_NORTH ? ARRIVAL_DEPTH : -ARRIVAL_DEPTH) : 0;
    Mesa__Place(generator, borders[side], BORDER_PASS, column, row, sizes[SIZE_COUNT - 1]);
    generator->result->passes[generator->result->pass_count++] = (WildernessPass){side, x, y, CHUNK, arrival};
}

static void Mesa__PlaceBorders(Generator *generator) {
    const int last = generator->columns - 1;
    const int end  = generator->rows - 1;
    for (int i = 0; i < generator->columns * generator->rows; i++) {
        const int  column = i % generator->columns;
        const int  row    = i / generator->columns;
        const bool west   = column == 0;
        const bool east   = column == last;
        int        preset = 0;
        if (row == 0) {
            preset = west ? PRESET_CORNER_NW : (east ? PRESET_CORNER_NE : PRESET_BORDER_NORTH);
        } else if (row == end) {
            preset = west ? PRESET_CORNER_SW : (east ? PRESET_CORNER_SE : PRESET_BORDER_SOUTH);
        } else if (west || east) {
            preset = west ? PRESET_BORDER_WEST : PRESET_BORDER_EAST;
        }
        if (preset != 0 && !generator->used[row][column]) {
            Mesa__Place(generator, preset, 1 + Mesa__Random(generator, BORDER_FILES), column, row,
                        sizes[SIZE_COUNT - 1]);
        }
    }
}

// As far as possible from where heroes arrive
static void Mesa__PlaceGoal(Generator *generator, int preset) {
    const WildernessPass *from     = &generator->result->passes[0];
    PathPoint             best     = {generator->columns / 2, generator->rows / 2};
    int                   farthest = -1;
    for (int i = 0; i < PLACE_ATTEMPTS; i++) {
        const int column   = 1 + Mesa__Random(generator, generator->columns - 2);
        const int row      = 1 + Mesa__Random(generator, generator->rows - 2);
        const int x        = column - (from->x / CHUNK);
        const int y        = row - (from->y / CHUNK);
        const int distance = (x * x) + (y * y);
        if (distance > farthest && Mesa__IsFree(generator, column, row, sizes[SIZE_COUNT - 1])) {
            farthest = distance;
            best     = (PathPoint){column, row};
        }
    }
    const int file          = preset == PRESET_STAIRS ? 1 + Mesa__Random(generator, 2) : 1;
    generator->result->goal = (PathPoint){(best.x * CHUNK) + (CHUNK / 2), (best.y * CHUNK) + (CHUNK / 2)};
    Mesa__Place(generator, preset, file, best.x, best.y, sizes[SIZE_COUNT - 1]);
}

// A cross with the star of Diablo in the middle
static void Mesa__PlaceSanctuary(Generator *generator) {
    static const int parts[][4] = {
        {PRESET_ARM_NORTH, 1, 0, 2},
        {PRESET_ARM_WEST,  0, 1, 2},
        {PRESET_HEART,     1, 1, 1},
        {PRESET_ARM_EAST,  2, 1, 2},
        {PRESET_ARM_SOUTH, 1, 2, 2},
        {PRESET_ENTRY,     1, 3, 1}
    };
    Wilderness *result = generator->result;
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        Mesa__Add(generator, parts[i][0], 1 + Mesa__Random(generator, parts[i][3]), parts[i][1] * SANCTUARY_PART,
                  parts[i][2] * SANCTUARY_PART, SANCTUARY_PART, SANCTUARY_PART, false);
    }
    const int bottom                     = 4 * SANCTUARY_PART;
    const int x                          = SANCTUARY_PART + CHUNK;
    result->passes[result->pass_count++] = (WildernessPass){
        WILDERNESS_SOUTH, x, bottom - CHUNK, CHUNK, {x + 3, bottom - ARRIVAL_DEPTH - 3}
    };
    result->goal = (PathPoint){SANCTUARY_PART + 10, SANCTUARY_PART + 10};
}

static void Mesa__Fill(Generator *generator, MesaKind kind) {
    for (int i = 0; i < generator->columns * generator->rows; i++) {
        const int column = i % generator->columns;
        const int row    = i / generator->columns;
        if (generator->used[row][column]) {
            continue;
        }
        int size = Mesa__Random(generator, SIZE_COUNT);
        while (size < SIZE_COUNT - 1 && !Mesa__IsFree(generator, column, row, sizes[size])) {
            size++;
        }
        const bool pit    = kinds[kind].pits != 0 && size > 0 && Mesa__Random(generator, PIT_ODDS) == 0;
        const int  preset = pit ? kinds[kind].pits + size - 1 : kinds[kind].first + size;
        const int  files  = pit ? PIT_FILES : kinds[kind].files[size];
        Mesa__Place(generator, preset, 1 + Mesa__Random(generator, files), column, row, sizes[size]);
    }
}

void Mesa_Generate(Wilderness *result, MesaKind kind, uint32_t seed) {
    Generator generator = {.result  = result,
                           .random  = Mesa__Mix(seed ^ (0x3E5AU + (uint32_t)kind)),
                           .columns = kinds[kind].columns,
                           .rows    = kinds[kind].rows};
    memset(result, 0, sizeof(*result));
    generator.random += generator.random == 0;
    if (kind == MESA_SANCTUARY) {
        Mesa__PlaceSanctuary(&generator);
        result->left   = -CHUNK;
        result->top    = -CHUNK;
        result->right  = (3 * SANCTUARY_PART) + CHUNK;
        result->bottom = (4 * SANCTUARY_PART) + CHUNK;
        return;
    }
    if (kind == MESA_OUTER_STEPPES) {
        Mesa__PlaceGate(&generator);
    } else {
        Mesa__OpenPass(&generator, Mesa__GetOpposite(Mesa_GetWayOn((MesaKind)(kind - 1), seed)));
    }
    if (kind != MESA_CITY) {
        Mesa__OpenPass(&generator, Mesa_GetWayOn(kind, seed));
    }
    Mesa__PlaceBorders(&generator);
    result->goal = (PathPoint){generator.columns * CHUNK / 2, generator.rows * CHUNK / 2};
    if (kinds[kind].goal != 0) {
        Mesa__PlaceGoal(&generator, kinds[kind].goal);
    }
    Mesa__Fill(&generator, kind);
    result->left   = -CHUNK;
    result->top    = -CHUNK;
    result->right  = (generator.columns + 1) * CHUNK;
    result->bottom = (generator.rows + 1) * CHUNK;
}
