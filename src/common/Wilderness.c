#include "Wilderness.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define CHUNK            WILDERNESS_CHUNK_SIZE
#define GRID_SIZE        10 // Chunks
#define FEATURE_ATTEMPTS 40
#define MAX_FEATURES     12
#define MAX_CAMPS        2
#define MIN_DEN_DISTANCE 5 // Chunks
#define DEN_FILES        2
#define GOAL_FILES       1
#define CAVE_FILES       2
#define PASS_DEPTH       1 // Whoever is this close to the edge of the map leaves it, in tiles
#define ARRIVAL_DEPTH    3
#define NO_CHUNK         (-1)
#define PASS_SEED        0x50A55U
#define BESIDE_SEED      0x6BA7EU
#define GRAVES_SEED      0x9BA7EU
#define GRAVES_WIDTH     3 // Chunks
#define GRAVES_HEIGHT    4

// Numbers of the layouts in the table of level presets
enum Preset {
    PRESET_TOWN_EAST    = 2,
    PRESET_TOWN_SOUTH   = 3,
    PRESET_BORDER_SOUTH = 4,
    PRESET_BORDER_WEST  = 5,
    PRESET_BORDER_NORTH = 6,
    PRESET_BORDER_EAST  = 7,
    PRESET_CORNER_SW    = 8,
    PRESET_CORNER_NW    = 9,
    PRESET_CORNER_NE    = 10,
    PRESET_CORNER_SE    = 11,
    PRESET_RIVER_WEST   = 26,
    PRESET_RIVER_EAST   = 27,
    PRESET_FALLEN_CAMP  = 42
};

#define BORDER_FILES      3
#define BORDER_FILE_OPEN  4
#define RIVER_FILE_WOODS  1 // Woods on the bank
#define RIVER_FILE_SOUTH  3 // The woods begin here
#define RIVER_FILE_MEADOW 4

typedef struct Feature {
    int preset;
    int files;
    int width; // In chunks
    int height;
} Feature;

static const Feature features[] = {
    {29,                 3, 1, 1}, // Stones
    {30,                 3, 1, 1}, //
    {31,                 2, 1, 1}, // Corrals
    {32,                 2, 2, 2}, // Walls
    {33,                 2, 1, 2}, //
    {34,                 2, 2, 2}, // Fences
    {35,                 1, 1, 1}, //
    {36,                 1, 2, 1}, //
    {37,                 1, 1, 2}, //
    {38,                 2, 1, 1}, // Swamp
    {40,                 2, 2, 2}, // Trees
    {PRESET_FALLEN_CAMP, 4, 1, 1}, //
    {45,                 1, 1, 1}, // Camp
    {46,                 1, 1, 1}  // Pond
};

typedef struct Generator {
    Wilderness *result;
    uint32_t    random;
    int         x; // Position of the grid in tiles
    int         y;
    int         columns; // Size of the grid in chunks
    int         rows;
    bool        used[GRID_SIZE][GRID_SIZE]; // By row and column
} Generator;

static int Wilderness__Random(Generator *generator, int limit) {
    generator->random ^= generator->random << 13;
    generator->random ^= generator->random >> 17;
    generator->random ^= generator->random << 5;
    return (int)(generator->random % (uint32_t)limit);
}

static void Wilderness__Add(Generator *generator, int preset, int file, int x, int y, int width, int height) {
    Wilderness *result = generator->result;
    if (result->piece_count < WILDERNESS_MAX_PIECES) {
        result->pieces[result->piece_count++] = (WildernessPiece){preset, file, x, y, width, height, false};
    }
}

// Adds a piece to the grid, sizes are in chunks
static void Wilderness__Place(Generator *generator, int preset, int file, int column, int row, int width, int height) {
    for (int y = row; y < row + height; y++) {
        for (int x = column; x < column + width; x++) {
            generator->used[y][x] = true;
        }
    }
    Wilderness__Add(generator, preset, file, generator->x + (column * CHUNK), generator->y + (row * CHUNK),
                    width * CHUNK, height * CHUNK);
}

// Adds a part of the river that passes the town, both banks are covered with woods
static void Wilderness__AddRiver(Generator *generator, int x, int y) {
    Wilderness__Add(generator, PRESET_RIVER_WEST, RIVER_FILE_WOODS, x, y, CHUNK, CHUNK);
    Wilderness__Add(generator, PRESET_RIVER_EAST, RIVER_FILE_WOODS, x + CHUNK, y, CHUNK, CHUNK);
    // The layouts leave a narrow path along the bank that leads out of the map
    Wilderness *result = generator->result;
    for (int i = result->piece_count - 2; i < result->piece_count; i++) {
        result->pieces[i].closed = true;
    }
}

// Closes all sides of the grid that are still free
static void Wilderness__PlaceBorders(Generator *generator) {
    const int right  = generator->columns - 1;
    const int bottom = generator->rows - 1;
    for (int row = 0; row < generator->rows; row++) {
        for (int column = 0; column < generator->columns; column++) {
            int preset = 0;
            if (row == 0) {
                preset = column == 0 ? PRESET_CORNER_NW : (column == right ? PRESET_CORNER_NE : PRESET_BORDER_NORTH);
            } else if (row == bottom) {
                preset = column == 0 ? PRESET_CORNER_SW : (column == right ? PRESET_CORNER_SE : PRESET_BORDER_SOUTH);
            } else if (column == 0 || column == right) {
                preset = column == 0 ? PRESET_BORDER_WEST : PRESET_BORDER_EAST;
            }
            if (preset != 0 && !generator->used[row][column]) {
                const int file = preset >= PRESET_CORNER_SW ? 1 : 1 + Wilderness__Random(generator, BORDER_FILES);
                Wilderness__Place(generator, preset, file, column, row, 1, 1);
            }
        }
    }
}

static void Wilderness__AddRoad(Generator *generator, int x, int y) {
    Wilderness *result = generator->result;
    if (result->road_length < WILDERNESS_MAX_ROAD) {
        result->road[result->road_length++] = (PathPoint){x, y};
    }
}

// Leads a road from the exit to the den or a camp. The road goes through the centers of chunks.
static void Wilderness__PlaceGoal(Generator *generator, int preset, int files, PathPoint exit, int column, int row) {
    int den_column;
    int den_row;
    do {
        den_column = 1 + Wilderness__Random(generator, GRID_SIZE - 2);
        den_row    = 1 + Wilderness__Random(generator, GRID_SIZE - 2);
    } while (generator->used[den_row][den_column] || abs(den_column - column) + abs(den_row - row) < MIN_DEN_DISTANCE);
    Wilderness__Place(generator, preset, 1 + Wilderness__Random(generator, files), den_column, den_row, 1, 1);

    const int center = CHUNK / 2;
    generator->result->goal =
        (PathPoint){generator->x + (den_column * CHUNK) + center, generator->y + (den_row * CHUNK) + center};
    Wilderness__AddRoad(generator, exit.x, exit.y);
    // Turn once if the exit is not in line with the center of the first chunk
    const PathPoint first = {generator->x + (column * CHUNK) + center, generator->y + (row * CHUNK) + center};
    if (exit.x != first.x && exit.y != first.y) {
        Wilderness__AddRoad(generator, exit.x, first.y);
    }
    for (;;) {
        Wilderness__AddRoad(generator, generator->x + (column * CHUNK) + center, generator->y + (row * CHUNK) + center);
        Wilderness__Place(generator, WILDERNESS_OPEN, 1, column, row, 1, 1);
        const int distance_x = den_column - column;
        const int distance_y = den_row - row;
        if (abs(distance_x) + abs(distance_y) <= 1) {
            break;
        }
        const int step_x = distance_x > 0 ? 1 : -1;
        const int step_y = distance_y > 0 ? 1 : -1;
        bool      across = Wilderness__Random(generator, abs(distance_x) + abs(distance_y)) < abs(distance_x);
        // Go around what is there already
        if (across ? generator->used[row][column + step_x] && distance_y != 0
                   : generator->used[row + step_y][column] && distance_x != 0) {
            across = !across;
        }
        column += across ? step_x : 0;
        row    += across ? 0 : step_y;
    }
}

static PathPoint Wilderness__GetStep(WildernessSide side) {
    static const PathPoint steps[WILDERNESS_SIDE_COUNT] = {
        {0,  -1},
        {1,  0 },
        {0,  1 },
        {-1, 0 }
    };
    return steps[side];
}

static WildernessSide Wilderness__GetOpposite(WildernessSide side) {
    return (WildernessSide)((side + (WILDERNESS_SIDE_COUNT / 2)) % WILDERNESS_SIDE_COUNT);
}

// Opens the border at a chunk of the grid. The ground goes on behind it, but nobody can walk there.
static void Wilderness__OpenPass(Generator *generator, WildernessSide side, int column, int row) {
    Wilderness     *result = generator->result;
    const PathPoint out    = Wilderness__GetStep(side);
    const int       x      = generator->x + (column * CHUNK);
    const int       y      = generator->y + (row * CHUNK);
    for (int i = 0; i < result->piece_count; i++) {
        WildernessPiece *piece = &result->pieces[i];
        if (piece->x == x && piece->y == y) {
            piece->file = BORDER_FILE_OPEN;
        }
    }
    Wilderness__Add(generator, WILDERNESS_OPEN, 1, x + (out.x * CHUNK), y + (out.y * CHUNK), CHUNK, CHUNK);
    result->pieces[result->piece_count - 1].closed = true;

    if (result->pass_count == WILDERNESS_MAX_PASSES) {
        return;
    }
    const int inward                     = (CHUNK / 2) - ARRIVAL_DEPTH;
    result->passes[result->pass_count++] = (WildernessPass){
        side, x, y, CHUNK, {x + (CHUNK / 2) + (out.x * inward), y + (CHUNK / 2) + (out.y * inward)}
    };
}

static void Wilderness__AddBranch(Generator *generator, int x, int y) {
    Wilderness *result = generator->result;
    if (result->branch_length < WILDERNESS_MAX_ROAD) {
        result->branch[result->branch_length++] = (PathPoint){x, y};
    }
}

static bool Wilderness__IsRoadChunk(const Generator *generator, int column, int row) {
    return Wilderness_IsRoad(generator->result, generator->x + (column * CHUNK) + (CHUNK / 2),
                             generator->y + (row * CHUNK) + (CHUNK / 2));
}

// Finds the shortest way through free chunks from the pass to the road and makes a road there
static void Wilderness__PlaceBranch(Generator *generator, int column, int row) {
    int previous[GRID_SIZE * GRID_SIZE];
    int queue[GRID_SIZE * GRID_SIZE];
    int count = 1;
    int found = NO_CHUNK;
    for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
        previous[i] = NO_CHUNK;
    }
    queue[0]           = (row * GRID_SIZE) + column;
    previous[queue[0]] = queue[0];
    for (int i = 0; i < count && found == NO_CHUNK; i++) {
        const int x = queue[i] % GRID_SIZE;
        const int y = queue[i] / GRID_SIZE;
        if (Wilderness__IsRoadChunk(generator, x, y)) {
            found = queue[i];
        }
        for (int side = 0; side < WILDERNESS_SIDE_COUNT; side++) {
            const PathPoint step   = Wilderness__GetStep((WildernessSide)side);
            const int       next_x = x + step.x;
            const int       next_y = y + step.y;
            const int       next   = (next_y * GRID_SIZE) + next_x;
            if (next_x > 0 && next_y > 0 && next_x < GRID_SIZE - 1 && next_y < GRID_SIZE - 1 &&
                previous[next] == NO_CHUNK &&
                (!generator->used[next_y][next_x] || Wilderness__IsRoadChunk(generator, next_x, next_y))) {
                previous[next] = queue[i];
                queue[count++] = next;
            }
        }
    }
    const int start = queue[0];
    while (found != NO_CHUNK) {
        const int x = found % GRID_SIZE;
        const int y = found / GRID_SIZE;
        Wilderness__AddBranch(generator, generator->x + (x * CHUNK) + (CHUNK / 2),
                              generator->y + (y * CHUNK) + (CHUNK / 2));
        if (!generator->used[y][x]) {
            Wilderness__Place(generator, WILDERNESS_OPEN, 1, x, y, 1, 1);
        }
        found = found == start ? NO_CHUNK : previous[found];
    }
}

static bool Wilderness__IsOpen(const Generator *generator, int column, int row) {
    const Wilderness *result = generator->result;
    for (int i = 0; i < result->piece_count; i++) {
        const WildernessPiece *piece = &result->pieces[i];
        if (piece->x == generator->x + (column * CHUNK) && piece->y == generator->y + (row * CHUNK)) {
            return piece->preset == WILDERNESS_OPEN;
        }
    }
    return false;
}

// Opens a side where there is open ground behind the border, after everything else has its place
static void Wilderness__PlaceSidePass(Generator *generator, WildernessSide side, uint32_t seed) {
    const int       last   = GRID_SIZE - 1;
    const PathPoint out    = Wilderness__GetStep(side);
    Generator       other  = {.random = (seed ^ BESIDE_SEED) == 0 ? 1 : seed ^ BESIDE_SEED};
    int             column = 0;
    int             row    = 0;
    for (int i = 0; i < 8; i++) {
        Wilderness__Random(&other, 1);
    }
    const int first = Wilderness__Random(&other, GRID_SIZE - 2);
    for (int i = 0; i < GRID_SIZE - 2; i++) {
        const int place = 1 + ((first + i) % (GRID_SIZE - 2));
        column          = out.x == 0 ? place : (out.x < 0 ? 0 : last);
        row             = out.y == 0 ? place : (out.y < 0 ? 0 : last);
        if (Wilderness__IsOpen(generator, column - out.x, row - out.y)) {
            break; // Otherwise the last one has to do
        }
    }
    Wilderness__OpenPass(generator, side, column, row);
    Wilderness     *result = generator->result;
    const PathPoint center = {generator->x + (column * CHUNK) + (CHUNK / 2),
                              generator->y + (row * CHUNK) + (CHUNK / 2)};
    result->side_road[0]   = (PathPoint){center.x - (out.x * CHUNK), center.y - (out.y * CHUNK)};
    result->side_road[1] =
        (PathPoint){center.x + (out.x * (CHUNK + (CHUNK / 2))), center.y + (out.y * (CHUNK + (CHUNK / 2)))};
    result->side_road_length = 2;
}

// Opens the side opposite to the town
static void Wilderness__PlacePass(Generator *generator, WildernessSide side, uint32_t seed) {
    const int       last = GRID_SIZE - 1;
    const PathPoint out  = Wilderness__GetStep(side);
    // Uses its own random numbers, so that it does not change where everything else is
    Generator other = {.random = (seed ^ PASS_SEED) == 0 ? 1 : seed ^ PASS_SEED};
    int       column;
    int       row;
    for (int i = 0; i < 8; i++) {
        Wilderness__Random(&other, 1);
    }
    do {
        // Two chunks remain free for the river
        const int place = 1 + Wilderness__Random(&other, GRID_SIZE - 3);
        column          = out.x == 0 ? place : (out.x < 0 ? 0 : last);
        row             = out.y == 0 ? place : (out.y < 0 ? 0 : last);
    } while (generator->used[row - out.y][column - out.x] &&
             !Wilderness__IsRoadChunk(generator, column - out.x, row - out.y));
    Wilderness__OpenPass(generator, side, column, row);
    Wilderness__PlaceBranch(generator, column - out.x, row - out.y);
    const int center = CHUNK / 2;
    Wilderness__AddBranch(generator, generator->x + (column * CHUNK) + center + (out.x * (CHUNK + center)),
                          generator->y + (row * CHUNK) + center + (out.y * (CHUNK + center)));
}

static void Wilderness__PlaceFeatures(Generator *generator) {
    int count = 0;
    int camps = 0;
    for (int i = 0; i < FEATURE_ATTEMPTS && count < MAX_FEATURES; i++) {
        const Feature *feature =
            &features[Wilderness__Random(generator, (int)(sizeof(features) / sizeof(features[0])))];
        const int column = 1 + Wilderness__Random(generator, GRID_SIZE - 1 - feature->width);
        const int row    = 1 + Wilderness__Random(generator, GRID_SIZE - 1 - feature->height);
        const int file   = 1 + Wilderness__Random(generator, feature->files);
        bool      free   = feature->preset != PRESET_FALLEN_CAMP || camps < MAX_CAMPS;
        for (int y = row; y < row + feature->height; y++) {
            for (int x = column; x < column + feature->width; x++) {
                free = free && !generator->used[y][x];
            }
        }
        if (free) {
            Wilderness__Place(generator, feature->preset, file, column, row, feature->width, feature->height);
            camps += feature->preset == PRESET_FALLEN_CAMP;
            count++;
        }
    }
    for (int row = 0; row < GRID_SIZE; row++) {
        for (int column = 0; column < GRID_SIZE; column++) {
            if (!generator->used[row][column]) {
                Wilderness__Place(generator, WILDERNESS_OPEN, 1, column, row, 1, 1);
            }
        }
    }
}

void Wilderness_Generate(Wilderness *wilderness, WildernessSide side, uint32_t seed) {
    const int last      = GRID_SIZE - 1;
    const int size      = GRID_SIZE * CHUNK;
    Generator generator = {.columns = GRID_SIZE, .rows = GRID_SIZE};
    PathPoint exit      = {0, 0}; // Where the road leaves the piece next to the town
    int       column    = 0;      // The chunk behind the exit
    int       row       = 0;
    memset(wilderness, 0, sizeof(*wilderness));
    generator.result = wilderness;
    generator.random = seed == 0 ? 1 : seed;
    for (int i = 0; i < 8; i++) {
        Wilderness__Random(&generator, 1); // Similar seeds start with similar numbers
    }

    // The positions follow from the places of the exit and the river in the layouts of the town
    switch (side) {
    case WILDERNESS_NORTH:
        column      = 8;
        row         = last - 1;
        generator.x = 26 - (column * CHUNK);
        generator.y = -size;
        for (int y = -4; y > generator.y - (CHUNK * 2); y -= CHUNK) {
            Wilderness__AddRiver(&generator, 40, y);
        }
        Wilderness__Place(&generator, PRESET_BORDER_SOUTH, BORDER_FILE_OPEN, column, last, 1, 1);
        exit = (PathPoint){30, -CHUNK};
        break;
    case WILDERNESS_EAST:
        column      = 1;
        row         = 3 + Wilderness__Random(&generator, 4);
        generator.x = WILDERNESS_TOWN_WIDTH;
        generator.y = (2 - row) * CHUNK;
        for (int y = -5; y > generator.y - (CHUNK * 2); y -= CHUNK) {
            Wilderness__AddRiver(&generator, 44, y);
        }
        for (int y = 39; y < generator.y + size + CHUNK; y += CHUNK) {
            Wilderness__AddRiver(&generator, 44, y);
        }
        Wilderness__Place(&generator, PRESET_TOWN_EAST, 2, 0, row - 2, 1, WILDERNESS_TOWN_HEIGHT / CHUNK);
        exit = (PathPoint){WILDERNESS_TOWN_WIDTH + CHUNK, 20};
        break;
    case WILDERNESS_SOUTH:
        column      = 6;
        row         = 1;
        generator.x = -3 * CHUNK;
        generator.y = WILDERNESS_TOWN_HEIGHT;
        Wilderness__AddRiver(&generator, 40, generator.y + size);
        Wilderness__Place(&generator, PRESET_TOWN_SOUTH, 3, 3, 0, WILDERNESS_TOWN_WIDTH / CHUNK, 1);
        for (int y = 1; y < GRID_SIZE; y++) {
            Wilderness__Place(&generator, PRESET_RIVER_WEST, y == last ? RIVER_FILE_SOUTH : RIVER_FILE_MEADOW, last - 1,
                              y, 1, 1);
            Wilderness__Place(&generator, PRESET_RIVER_EAST, RIVER_FILE_WOODS, last, y, 1, 1);
        }
        exit = (PathPoint){30, WILDERNESS_TOWN_HEIGHT + CHUNK};
        break;
    default:
        column      = last - 1;
        row         = 1 + Wilderness__Random(&generator, GRID_SIZE - 2);
        generator.x = -size;
        generator.y = 19 - (row * CHUNK);
        Wilderness__Place(&generator, PRESET_BORDER_EAST, BORDER_FILE_OPEN, last, row, 1, 1);
        exit = (PathPoint){-CHUNK, 23};
        break;
    }

    Wilderness__PlaceBorders(&generator);
    Wilderness__PlaceGoal(&generator, WILDERNESS_DEN, DEN_FILES, exit, column, row);
    Wilderness__PlacePass(&generator, side, seed);
    Wilderness__PlaceFeatures(&generator);

    wilderness->left   = (generator.x < 0 ? generator.x : 0) - CHUNK;
    wilderness->top    = (generator.y < 0 ? generator.y : 0) - CHUNK;
    wilderness->right  = generator.x + size;
    wilderness->bottom = generator.y + size;
    if (wilderness->right < WILDERNESS_TOWN_WIDTH) {
        wilderness->right = WILDERNESS_TOWN_WIDTH;
    }
    if (wilderness->bottom < WILDERNESS_TOWN_HEIGHT) {
        wilderness->bottom = WILDERNESS_TOWN_HEIGHT;
    }
    wilderness->right  += CHUNK;
    wilderness->bottom += CHUNK;
}

// Puts the entrance to a cave anywhere on free ground
static void Wilderness__PlaceCave(Generator *generator) {
    int column;
    int row;
    do {
        column = 1 + Wilderness__Random(generator, GRID_SIZE - 2);
        row    = 1 + Wilderness__Random(generator, GRID_SIZE - 2);
    } while (generator->used[row][column]);
    Wilderness__Place(generator, WILDERNESS_CAVE, 1 + Wilderness__Random(generator, CAVE_FILES), column, row, 1, 1);
}

// Next to the road if possible, so that nobody misses it
static void Wilderness__PlaceExtra(Generator *generator, int preset) {
    int count = 0;
    int x     = 0;
    int y     = 0;
    for (int near = 1; near >= 0 && count == 0; near--) {
        for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
            const int column = i % GRID_SIZE;
            const int row    = i / GRID_SIZE;
            if (column == 0 || row == 0 || column == GRID_SIZE - 1 || row == GRID_SIZE - 1 ||
                generator->used[row][column] ||
                (near == 1 && !Wilderness__IsRoadChunk(generator, column - 1, row) &&
                 !Wilderness__IsRoadChunk(generator, column + 1, row) &&
                 !Wilderness__IsRoadChunk(generator, column, row - 1) &&
                 !Wilderness__IsRoadChunk(generator, column, row + 1))) {
                continue;
            }
            count++;
            if (Wilderness__Random(generator, count) == 0) {
                x = column;
                y = row;
            }
        }
    }
    if (count > 0) {
        Wilderness__Place(generator, preset, 1, x, y, 1, 1);
    }
}

void Wilderness_GenerateLevel(Wilderness *wilderness, const WildernessPlan *plan, WildernessSide side, uint32_t seed) {
    const int            last = GRID_SIZE - 1;
    const int            size = GRID_SIZE * CHUNK;
    const WildernessSide back = Wilderness__GetOpposite(side);
    const PathPoint      out  = Wilderness__GetStep(back);
    Generator generator = {.result = wilderness, .random = seed ^ plan->salt, .columns = GRID_SIZE, .rows = GRID_SIZE};
    memset(wilderness, 0, sizeof(*wilderness));
    if (generator.random == 0) {
        generator.random = 1;
    }
    for (int i = 0; i < 8; i++) {
        Wilderness__Random(&generator, 1);
    }

    Wilderness__PlaceBorders(&generator);
    const int place   = 1 + Wilderness__Random(&generator, GRID_SIZE - 2);
    const int column  = out.x == 0 ? place : (out.x < 0 ? 0 : last);
    const int row     = out.y == 0 ? place : (out.y < 0 ? 0 : last);
    PathPoint start   = {column - out.x, row - out.y}; // The first chunk of the road
    PathPoint outside = {(column * CHUNK) + (CHUNK / 2) + (out.x * (CHUNK + (CHUNK / 2))),
                         (row * CHUNK) + (CHUNK / 2) + (out.y * (CHUNK + (CHUNK / 2)))};
    if (plan->back) {
        Wilderness__OpenPass(&generator, back, column, row);
    } else {
        outside = (PathPoint){(start.x * CHUNK) + (CHUNK / 2), (start.y * CHUNK) + (CHUNK / 2)};
        Wilderness__Place(&generator, WILDERNESS_CAVE, 1 + Wilderness__Random(&generator, CAVE_FILES), start.x, start.y,
                          1, 1);
        start = (PathPoint){start.x - out.x, start.y - out.y};
    }
    Wilderness__PlaceGoal(&generator, plan->goal, GOAL_FILES, outside, start.x, start.y);
    wilderness->waypoint = wilderness->road[(wilderness->road_length + 1) / 2];
    if (plan->onward) {
        Wilderness__PlacePass(&generator, side, seed ^ plan->salt);
    }
    if (plan->cave && plan->back) {
        Wilderness__PlaceCave(&generator);
    }
    if (plan->extra != 0) {
        Wilderness__PlaceExtra(&generator, plan->extra);
    }
    Wilderness__PlaceFeatures(&generator);
    if (plan->beside) {
        Wilderness__PlaceSidePass(&generator, (WildernessSide)((side + 1) % WILDERNESS_SIDE_COUNT), seed ^ plan->salt);
    }
    wilderness->left   = -CHUNK;
    wilderness->top    = -CHUNK;
    wilderness->right  = size + CHUNK;
    wilderness->bottom = size + CHUNK;
}

void Wilderness_GenerateGraveyard(Wilderness *wilderness, WildernessSide side, uint32_t seed) {
    // The way back is on the side that belongs to the pass of the level before
    const WildernessSide back      = Wilderness__GetOpposite((WildernessSide)((side + 1) % WILDERNESS_SIDE_COUNT));
    const PathPoint      out       = Wilderness__GetStep(back);
    Generator            generator = {.result  = wilderness,
                                      .random  = (seed ^ GRAVES_SEED) == 0 ? 1 : seed ^ GRAVES_SEED,
                                      .columns = GRAVES_WIDTH + 2,
                                      .rows    = GRAVES_HEIGHT + 2};
    memset(wilderness, 0, sizeof(*wilderness));
    for (int i = 0; i < 8; i++) {
        Wilderness__Random(&generator, 1);
    }
    Wilderness__PlaceBorders(&generator);
    const int place  = 1 + Wilderness__Random(&generator, out.x == 0 ? GRAVES_WIDTH : GRAVES_HEIGHT);
    const int column = out.x == 0 ? place : (out.x < 0 ? 0 : generator.columns - 1);
    const int row    = out.y == 0 ? place : (out.y < 0 ? 0 : generator.rows - 1);
    Wilderness__OpenPass(&generator, back, column, row);
    Wilderness__Place(&generator, WILDERNESS_GRAVEYARD, 1, 1, 1, GRAVES_WIDTH, GRAVES_HEIGHT);
    wilderness->goal   = (PathPoint){(1 + (GRAVES_WIDTH / 2)) * CHUNK, (1 + (GRAVES_HEIGHT / 2)) * CHUNK};
    wilderness->left   = -CHUNK;
    wilderness->top    = -CHUNK;
    wilderness->right  = (generator.columns + 1) * CHUNK;
    wilderness->bottom = (generator.rows + 1) * CHUNK;
}

bool Wilderness_IsInPass(const WildernessPass *pass, double x, double y) {
    const PathPoint out   = Wilderness__GetStep(pass->side);
    const double    depth = (CHUNK / 2.0) - ((x - pass->x - (CHUNK / 2.0)) * out.x) -
                         ((y - pass->y - (CHUNK / 2.0)) * out.y); // To the edge of the map
    const int length = pass->width > 0 ? pass->width : CHUNK;
    const int right  = pass->x + (out.x == 0 ? length : CHUNK);
    const int bottom = pass->y + (out.y == 0 ? length : CHUNK);
    return x >= pass->x && y >= pass->y && x < right && y < bottom && depth <= PASS_DEPTH;
}

static bool Wilderness__IsOnRoad(const PathPoint *road, int length, int x, int y) {
    for (int i = 1; i < length; i++) {
        const PathPoint a = road[i - 1];
        const PathPoint b = road[i];
        if (x >= (a.x < b.x ? a.x : b.x) && x <= (a.x < b.x ? b.x : a.x) && y >= (a.y < b.y ? a.y : b.y) &&
            y <= (a.y < b.y ? b.y : a.y)) {
            return true;
        }
    }
    return false;
}

bool Wilderness_IsRoad(const Wilderness *wilderness, int x, int y) {
    return Wilderness__IsOnRoad(wilderness->road, wilderness->road_length, x, y) ||
           Wilderness__IsOnRoad(wilderness->branch, wilderness->branch_length, x, y) ||
           Wilderness__IsOnRoad(wilderness->side_road, wilderness->side_road_length, x, y);
}

int Wilderness_GetRoadTile(bool top_left, bool top_right, bool bottom_left, bool bottom_right) {
    // Two opposite corners do not have a tile and do not occur on roads
    static const uint8_t tiles[16] = {0, 21, 18, 22, 19, 20, 1, 29, 23, 1, 24, 30, 17, 31, 32, 1};
    return tiles[(top_left ? 1 : 0) | (top_right ? 2 : 0) | (bottom_left ? 4 : 0) | (bottom_right ? 8 : 0)];
}

double Wilderness_GetDepth(const WildernessPass *pass, double x, double y) {
    const PathPoint out    = Wilderness__GetStep(pass->side);
    const double    from_x = x - pass->x - (CHUNK / 2.0);
    const double    from_y = y - pass->y - (CHUNK / 2.0);
    const double    beside = (out.x == 0 ? x - pass->x : y - pass->y);
    return beside < 0 || beside >= (pass->width > 0 ? pass->width : CHUNK)
               ? HUGE_VAL
               : (CHUNK / 2.0) - (from_x * out.x) - (from_y * out.y);
}

PathPoint Wilderness_GetNext(const WildernessPass *pass) {
    const PathPoint out = Wilderness__GetStep(pass->side);
    return (PathPoint){pass->x + (out.x * CHUNK), pass->y + (out.y * CHUNK)};
}
