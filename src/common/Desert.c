#include "Desert.h"
#include <string.h>

#define CHUNK            WILDERNESS_CHUNK_SIZE
#define MAX_SIZE         10 // Chunks
#define VALLEY_SIZE      6
#define GATE_HEIGHT      7 // Of the layout in front of the town, in chunks
#define GATE_Y           8 // The gap in the wall of the town, in tiles
#define GATE_WIDTH       12
#define ARRIVAL_DEPTH    3
#define FEATURE_ATTEMPTS 60
#define TOMB_COUNT       3 // Files of each of the walls with tombs
#define NO_CHUNK         (-1)

// Numbers of the layouts in the table of level presets
enum Preset {
    PRESET_GATE         = 362,
    PRESET_BORDER_SOUTH = 364,
    PRESET_BORDER_WEST  = 365,
    PRESET_BORDER_NORTH = 366,
    PRESET_BORDER_EAST  = 367,
    PRESET_CORNER_SW    = 368,
    PRESET_CORNER_NW    = 369,
    PRESET_CORNER_NE    = 370,
    PRESET_CORNER_SE    = 371,
    PRESET_END_SW       = 372, // The rock only covers this corner, next to a gap in the border
    PRESET_END_NW       = 373,
    PRESET_END_NE       = 374,
    PRESET_END_SE       = 375,
    PRESET_TOMBS_NORTH  = 383,
    PRESET_CLIFF_EAST   = 384,
    PRESET_TOMBS_WEST   = 385,
    PRESET_CLIFF_SOUTH  = 386,
    PRESET_TOMB_CORNER  = 387,
    PRESET_TOMB         = 388,
    PRESET_VIPER_TEMPLE = 389,
    PRESET_MAGGOT_LAIR  = 390,
    PRESET_CANYON_STONE = 394,
    PRESET_OASIS        = 396,
    PRESET_TUNNEL       = 412,
    PRESET_DARK_ELDER   = 413
};

typedef struct Feature {
    int preset;
    int files;
    int width; // In chunks
    int height;
} Feature;

static const Feature dunes[] = {
    {398, 1, 1, 1}, // Rocks
    {399, 1, 1, 1}, // Heads of statues
    {400, 1, 1, 1}, //
    {401, 1, 1, 1}, // Bones
    {402, 1, 1, 1}, //
    {403, 1, 1, 1}, // A wagon
    {404, 5, 1, 1}, // Dunes
    {405, 5, 1, 1}, //
    {406, 4, 1, 1}, //
    {407, 3, 1, 1}, //
    {0,   0, 0, 0}
};
static const Feature oases[] = {
    {395, 4, 1, 1},
    {397, 4, 2, 2},
    {401, 1, 1, 1},
    {404, 5, 1, 1},
    {406, 4, 1, 1},
    {0,   0, 0, 0}
};
static const Feature ruins[] = {
    {408, 1, 2, 2},
    {409, 1, 2, 1},
    {410, 1, 1, 2},
    {411, 4, 1, 1},
    {411, 4, 1, 1},
    {399, 1, 1, 1},
    {405, 5, 1, 1},
    {0,   0, 0, 0}
};
static const Feature canyon[] = {
    {392, 6, 1, 1},
    {393, 5, 1, 1},
    {404, 5, 1, 1},
    {407, 3, 1, 1},
    {0,   0, 0, 0}
};

static const struct {
    const Feature *features;
    int            feature_count; // At most
    Feature        places[2];     // That are always there, the first one is the goal
    bool           waypoint;
} kinds[DESERT_KIND_COUNT] = {
    [DESERT_ROCKY_WASTE]      = {dunes,  22, {{PRESET_TOMB, 4, 1, 1}},                                 false},
    [DESERT_DRY_HILLS]        = {dunes,  24, {{PRESET_TOMB, 4, 1, 1}},                                 true },
    [DESERT_FAR_OASIS]        = {oases,  14, {{PRESET_MAGGOT_LAIR, 1, 1, 1}, {PRESET_OASIS, 4, 2, 2}}, true },
    [DESERT_LOST_CITY]        = {ruins,  20, {{PRESET_TUNNEL, 1, 1, 1}, {PRESET_DARK_ELDER, 1, 2, 2}}, true },
    [DESERT_VALLEY_OF_SNAKES] = {dunes,  0,  {{PRESET_VIPER_TEMPLE, 1, 2, 2}},                         false},
    [DESERT_CANYON]           = {canyon, 16, {{PRESET_CANYON_STONE, 1, 1, 1}},                         false}, // It has one
};

typedef struct Generator {
    Wilderness *result;
    uint32_t    random;
    int         size;                     // Of the grid in chunks
    bool        used[MAX_SIZE][MAX_SIZE]; // By row and column
} Generator;

static uint32_t Desert__Mix(uint32_t value) {
    value ^= value >> 16;
    value *= 0x45D9F3BU;
    value ^= value >> 15;
    value *= 0x2C1B3C6DU;
    return value ^ (value >> 14);
}

static int Desert__Random(Generator *generator, int limit) {
    generator->random ^= generator->random << 13;
    generator->random ^= generator->random >> 17;
    generator->random ^= generator->random << 5;
    return (int)(generator->random % (uint32_t)limit);
}

static PathPoint Desert__GetStep(WildernessSide side) {
    static const PathPoint steps[WILDERNESS_SIDE_COUNT] = {
        {0,  -1},
        {1,  0 },
        {0,  1 },
        {-1, 0 }
    };
    return steps[side];
}

static WildernessSide Desert__GetOpposite(WildernessSide side) {
    return (WildernessSide)((side + (WILDERNESS_SIDE_COUNT / 2)) % WILDERNESS_SIDE_COUNT);
}

static WildernessSide Desert__GetWayBack(DesertKind kind, uint32_t seed) {
    return kind == DESERT_ROCKY_WASTE ? WILDERNESS_EAST
                                      : Desert__GetOpposite(Desert_GetWayOn((DesertKind)(kind - 1), seed));
}

WildernessSide Desert_GetWayOn(DesertKind kind, uint32_t seed) {
    WildernessSide result = WILDERNESS_WEST;
    WildernessSide back   = WILDERNESS_EAST;
    for (int i = 0; i <= (int)kind; i++) {
        // Any side but the one where the hero comes from
        result = (WildernessSide)((back + 1 + (Desert__Mix(seed + (uint32_t)i + 1) % (WILDERNESS_SIDE_COUNT - 1))) %
                                  WILDERNESS_SIDE_COUNT);
        back   = Desert__GetOpposite(result);
    }
    return result;
}

static WildernessPiece *Desert__Add(Generator *generator, int preset, int file, int x, int y, int width, int height) {
    Wilderness *result = generator->result;
    if (result->piece_count == WILDERNESS_MAX_PIECES) {
        return NULL;
    }
    WildernessPiece *piece = &result->pieces[result->piece_count++];
    *piece                 = (WildernessPiece){preset, file, x, y, width, height, false};
    return piece;
}

// Sizes are in chunks
static void Desert__Place(Generator *generator, int preset, int file, int column, int row, int width, int height) {
    for (int y = row; y < row + height; y++) {
        for (int x = column; x < column + width; x++) {
            generator->used[y][x] = true;
        }
    }
    Desert__Add(generator, preset, file, column * CHUNK, row * CHUNK, width * CHUNK, height * CHUNK);
}

static bool Desert__IsFree(const Generator *generator, int column, int row, int width, int height) {
    bool free = column >= 0 && row >= 0 && column + width <= generator->size && row + height <= generator->size;
    for (int y = row; free && y < row + height; y++) {
        for (int x = column; x < column + width; x++) {
            free = free && !generator->used[y][x];
        }
    }
    return free;
}

// The ground goes on there, but nobody can walk on it
static void Desert__AddOutside(Generator *generator, int column, int row) {
    WildernessPiece *piece = Desert__Add(generator, WILDERNESS_OPEN, 1, column * CHUNK, row * CHUNK, CHUNK, CHUNK);
    if (piece != NULL) {
        piece->closed = true;
    }
}

// A gap in the border between two ends of the rock
static void Desert__OpenPass(Generator *generator, WildernessSide side) {
    static const int ends[WILDERNESS_SIDE_COUNT][2] = {
        {PRESET_END_NW, PRESET_END_NE}, // West and east of the gap
        {PRESET_END_NE, PRESET_END_SE}, // North and south of it
        {PRESET_END_SW, PRESET_END_SE},
        {PRESET_END_NW, PRESET_END_SW}
    };
    const PathPoint out    = Desert__GetStep(side);
    const int       last   = generator->size - 1;
    const int       place  = 2 + Desert__Random(generator, generator->size - 4); // The corners stay whole
    const int       column = out.x == 0 ? place : (out.x < 0 ? 0 : last);
    const int       row    = out.y == 0 ? place : (out.y < 0 ? 0 : last);
    const PathPoint along  = {out.x == 0 ? 1 : 0, out.y == 0 ? 1 : 0};
    Desert__Place(generator, ends[side][0], 1, column - along.x, row - along.y, 1, 1);
    Desert__Place(generator, ends[side][1], 1, column + along.x, row + along.y, 1, 1);
    Desert__Place(generator, WILDERNESS_OPEN, 1, column, row, 1, 1);
    generator->used[row - out.y][column - out.x] = true; // Nothing stands in the way
    Desert__Add(generator, WILDERNESS_OPEN, 1, (column - out.x) * CHUNK, (row - out.y) * CHUNK, CHUNK, CHUNK);
    for (int i = -1; i <= 1; i++) {
        Desert__AddOutside(generator, column + out.x + (along.x * i), row + out.y + (along.y * i));
    }
    const int   inward                   = (CHUNK / 2) - ARRIVAL_DEPTH;
    Wilderness *result                   = generator->result;
    result->passes[result->pass_count++] = (WildernessPass){
        side,
        column * CHUNK,
        row * CHUNK,
        CHUNK,
        {(column * CHUNK) + (CHUNK / 2) + (out.x * inward), (row * CHUNK) + (CHUNK / 2) + (out.y * inward)}
    };
}

static void Desert__PlaceBorders(Generator *generator) {
    const int last = generator->size - 1;
    for (int i = 0; i < generator->size * generator->size; i++) {
        const int  column = i % generator->size;
        const int  row    = i / generator->size;
        const bool west   = column == 0;
        const bool east   = column == last;
        int        preset = 0;
        if (row == 0) {
            preset = west ? PRESET_CORNER_NW : (east ? PRESET_CORNER_NE : PRESET_BORDER_NORTH);
        } else if (row == last) {
            preset = west ? PRESET_CORNER_SW : (east ? PRESET_CORNER_SE : PRESET_BORDER_SOUTH);
        } else if (west || east) {
            preset = west ? PRESET_BORDER_WEST : PRESET_BORDER_EAST;
        }
        if (preset != 0 && !generator->used[row][column]) {
            Desert__Place(generator, preset, 1, column, row, 1, 1);
        }
    }
}

// The wall of the town with its gate is a part of the border
static void Desert__PlaceGate(Generator *generator) {
    const int last = generator->size - 1;
    Desert__Place(generator, PRESET_GATE, 1, last, 0, 1, GATE_HEIGHT);
    generator->used[GATE_Y / CHUNK][last - 1] = true;
    Desert__Add(generator, WILDERNESS_OPEN, 1, (last - 1) * CHUNK, GATE_Y, CHUNK, CHUNK);
    for (int i = 0; i < 3; i++) {
        Desert__AddOutside(generator, last + 1, (GATE_Y / CHUNK) + i);
    }
    Wilderness *result                   = generator->result;
    result->passes[result->pass_count++] = (WildernessPass){
        WILDERNESS_EAST,
        last * CHUNK,
        GATE_Y,
        GATE_WIDTH,
        {((last + 1) * CHUNK) - ARRIVAL_DEPTH - 1, GATE_Y + (GATE_WIDTH / 2)}
    };
}

// Cliffs in the north and west with the seven tombs, one in the corner and three in each wall
static void Desert__PlaceCliffs(Generator *generator) {
    Desert__Place(generator, PRESET_TOMB_CORNER, 1, 0, 0, 2, 2);
    for (int i = 0; i < TOMB_COUNT; i++) {
        Desert__Place(generator, PRESET_TOMBS_NORTH, i + 1, 2 + (i * 2), 0, 2, 1);
        Desert__Place(generator, PRESET_TOMBS_WEST, i + 1, 0, 2 + (i * 2), 1, 2);
    }
    Desert__Place(generator, PRESET_CLIFF_EAST, 1, generator->size - 2, 0, 2, 1);
    Desert__Place(generator, PRESET_CLIFF_SOUTH, 1, 0, generator->size - 2, 1, 2);
}

// Puts something anywhere on free ground, far away from a place if there is one. Returns its center in tiles.
static PathPoint Desert__PlaceAnywhere(Generator *generator, const Feature *feature, const WildernessPass *far) {
    PathPoint best     = {NO_CHUNK, NO_CHUNK};
    int       farthest = -1;
    for (int i = 0; i < FEATURE_ATTEMPTS; i++) {
        const int column = 1 + Desert__Random(generator, generator->size - 1 - feature->width);
        const int row    = 1 + Desert__Random(generator, generator->size - 1 - feature->height);
        if (!Desert__IsFree(generator, column, row, feature->width, feature->height)) {
            continue;
        }
        const int x        = column - (far == NULL ? column : far->x / CHUNK);
        const int y        = row - (far == NULL ? row : far->y / CHUNK);
        const int distance = (x * x) + (y * y);
        if (distance > farthest) {
            farthest = distance;
            best     = (PathPoint){column, row};
        }
        if (far == NULL) {
            break;
        }
    }
    if (best.x == NO_CHUNK) {
        return best;
    }
    Desert__Place(generator, feature->preset, 1 + Desert__Random(generator, feature->files), best.x, best.y,
                  feature->width, feature->height);
    return (PathPoint){(best.x * CHUNK) + (feature->width * CHUNK / 2),
                       (best.y * CHUNK) + (feature->height * CHUNK / 2)};
}

void Desert_Generate(Wilderness *result, DesertKind kind, uint32_t seed) {
    Generator generator = {.result = result,
                           .random = Desert__Mix(seed ^ (0xDE5E27U + (uint32_t)kind)),
                           .size   = kind == DESERT_VALLEY_OF_SNAKES ? VALLEY_SIZE : MAX_SIZE};
    memset(result, 0, sizeof(*result));
    generator.random += generator.random == 0;

    if (kind == DESERT_CANYON) {
        Desert__PlaceCliffs(&generator);
    } else if (kind == DESERT_ROCKY_WASTE) {
        Desert__PlaceGate(&generator);
    } else {
        Desert__OpenPass(&generator, Desert__GetWayBack(kind, seed));
    }
    if (kind < DESERT_VALLEY_OF_SNAKES) {
        Desert__OpenPass(&generator, Desert_GetWayOn(kind, seed));
    }
    Desert__PlaceBorders(&generator);

    if (kind == DESERT_VALLEY_OF_SNAKES || kind == DESERT_CANYON) {
        const Feature *place  = &kinds[kind].places[0]; // In the middle
        const int      column = (generator.size - place->width) / 2;
        Desert__Place(&generator, place->preset, 1, column, column, place->width, place->height);
        result->goal = (PathPoint){generator.size * CHUNK / 2, generator.size * CHUNK / 2};
    } else {
        for (int i = 0; i < 2 && kinds[kind].places[i].preset != 0; i++) {
            const PathPoint center =
                Desert__PlaceAnywhere(&generator, &kinds[kind].places[i], i == 0 ? &result->passes[0] : NULL);
            result->goal = i == 0 ? center : result->goal;
        }
    }
    if (kinds[kind].waypoint) {
        result->waypoint = Desert__PlaceAnywhere(&generator, &(Feature){WILDERNESS_OPEN, 1, 1, 1}, &result->passes[1]);
    }
    int feature_count = 0;
    while (kinds[kind].features[feature_count].preset != 0) {
        feature_count++;
    }
    for (int i = 0; i < kinds[kind].feature_count; i++) {
        Desert__PlaceAnywhere(&generator, &kinds[kind].features[Desert__Random(&generator, feature_count)], NULL);
    }
    for (int i = 0; i < generator.size * generator.size; i++) {
        if (!generator.used[i / generator.size][i % generator.size]) {
            Desert__Place(&generator, WILDERNESS_OPEN, 1, i % generator.size, i / generator.size, 1, 1);
        }
    }
    result->left   = -CHUNK;
    result->top    = -CHUNK;
    result->right  = (generator.size + 1) * CHUNK;
    result->bottom = (generator.size + 1) * CHUNK;
}
