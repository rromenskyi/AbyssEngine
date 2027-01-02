#include "Mountain.h"
#include <stdbool.h>
#include <string.h>

#define BLOCK          16                    // Tiles, the size of most layouts
#define EDGE           WILDERNESS_CHUNK_SIZE // How much of a level can be seen from the next one
#define PLOT           (BLOCK / 2)           // The smallest layouts
#define LONG_SIDE      8                     // Blocks
#define SHORT_SIDE     5
#define STRIP_COUNT    15 // Of the battlefield
#define STRIP_KINDS    13
#define STRIP_HEIGHT   48 // Tiles
#define SIEGE_GATE     16 // Where the battlefield touches the town
#define SIEGE_END      20 // Where it touches the highlands
#define WIDE_PASS      32 // Most of it is rock. That way one can see what is behind the edge beside the gap.
#define ACROSS_PASS    30
#define ACROSS_OFFSET  12 // From its beginning to the gap
#define GATE_SIZE      5
#define PRISON_COUNT   3
#define PRESET_FILES   5
#define SNOW_BARRICADE 72 // From a barricade to the same one in the snow
#define TREASURE_ODDS  6  // One of this many plots
#define WAY_COUNT      2  // Of the barricades

// Numbers of the layouts in the table of level presets
enum Preset {
    PRESET_SIEGE_TOWN  = 865,
    PRESET_SIEGE_STRIP = 866,
    PRESET_SIEGE_END   = 879,
    PRESET_FROM_SIEGE  = 880, // Also the corner in the southeast
    PRESET_BACK_EAST   = 907,
    PRESET_BACK_SOUTH  = 908,
    PRESET_ON_NORTH    = 909,
    PRESET_ON_WEST     = 910,
    PRESET_CAVE_NORTH  = 913,
    PRESET_CAVE_WEST   = 914,
    PRESET_LINE_AA     = 915,
    PRESET_PRISON      = 931, // In the order of the pieces of the barricades
    PRESET_HELL_PORTAL = 956, // The second file lies in the snow
    PRESET_OUT_SOUTH   = 983, // Of a cave
    PRESET_OUT_EAST    = 984,
    PRESET_SNOW_NORTH  = 985, // To the next cave
    PRESET_SNOW_WEST   = 986
};

typedef struct LayoutFiles {
    int preset;
    int files;
} LayoutFiles;

typedef struct Borders {
    LayoutFiles north, east, south, west, northwest, northeast, southwest, southeast;
} Borders;

// Without and with snow
static const Borders borders[] = {
    {{883, 3}, {896, 3}, {893, 2}, {882, 3}, {886, 1}, {906, 1}, {905, 1}, {900, 2}},
    {{959, 1}, {972, 1}, {969, 1}, {958, 1}, {962, 1}, {982, 1}, {981, 1}, {976, 1}}
};

// A barricade goes from the cliffs to the ravine, in one of two ways that may change from piece to piece
static const struct {
    LayoutFiles first[WAY_COUNT];             // At the cliffs
    LayoutFiles middle[WAY_COUNT][WAY_COUNT]; // From one way to the other
    LayoutFiles last[WAY_COUNT];              // At the ravine
} lines[] = {
    {{{926, 1}, {925, 1}}, {{{915, 2}, {919, 2}}, {{920, 2}, {916, 3}}}, {{924, 2}, {923, 1}}}, // From west to east
    {{{929, 1}, {930, 1}}, {{{917, 2}, {921, 2}}, {{922, 2}, {918, 2}}}, {{927, 1}, {928, 1}}}  // From north to south
};

// What fills the ground between them
static const LayoutFiles plots[][PRESET_FILES] = {
    {{940, 4}, {942, 5}, {943, 5}, {945, 4}, {946, 4}},
    {{948, 4}, {949, 4}, {948, 4}, {949, 4}, {940, 4}}
};
static const LayoutFiles treasures[] = {
    {941, 4},
    {951, 1}
};
static const LayoutFiles waypoints[] = {
    {953, 2},
    {954, 2}
};

typedef struct Generator {
    Wilderness *result;
    uint32_t    random;
    int         columns;
    int         rows;
    int         snow; // One or zero
    bool        used[LONG_SIDE][LONG_SIDE];
} Generator;

static uint32_t Mountain__Mix(uint32_t value) {
    value ^= value >> 16;
    value *= 0x45D9F3BU;
    value ^= value >> 15;
    value *= 0x2C1B3C6DU;
    return value ^ (value >> 14);
}

static int Mountain__Random(Generator *generator, int limit) {
    generator->random ^= generator->random << 13;
    generator->random ^= generator->random >> 17;
    generator->random ^= generator->random << 5;
    return (int)(generator->random % (uint32_t)limit);
}

WildernessSide Mountain_GetWayOn(MountainKind kind, uint32_t seed) {
    return kind != MOUNTAIN_SIEGE && Mountain__Mix(seed + 131 + (uint32_t)kind) % 2 == 0 ? WILDERNESS_NORTH
                                                                                         : WILDERNESS_WEST;
}

// Positions and sizes are in tiles
static void Mountain__Add(Generator *generator, LayoutFiles layout, int x, int y, int width, int height) {
    Wilderness *result = generator->result;
    const int   file   = 1 + Mountain__Random(generator, layout.files);
    if (result->piece_count < WILDERNESS_MAX_PIECES) {
        result->pieces[result->piece_count++] = (WildernessPiece){layout.preset, file, x, y, width, height, false};
    }
}

// Positions and sizes are in blocks
static void Mountain__Place(Generator *generator, LayoutFiles layout, int column, int row, int width, int height) {
    for (int i = 0; i < width * height; i++) {
        generator->used[row + (i / width)][column + (i % width)] = true;
    }
    Mountain__Add(generator, layout, column * BLOCK, row * BLOCK, width * BLOCK, height * BLOCK);
}

static void Mountain__AddPass(Generator *generator, WildernessSide side, int x, int y, int width, PathPoint arrival) {
    Wilderness *result                   = generator->result;
    result->passes[result->pass_count++] = (WildernessPass){side, x, y, width, arrival};
}

static void Mountain__PlaceSiege(Generator *generator) {
    const int last   = (STRIP_COUNT - 1) * BLOCK;
    int       before = -1;
    Mountain__Add(generator, (LayoutFiles){PRESET_SIEGE_END, 1}, 0, 0, BLOCK, STRIP_HEIGHT);
    for (int i = 1; i < STRIP_COUNT - 1; i++) { // Never the same one twice in a row
        int strip = Mountain__Random(generator, STRIP_KINDS);
        strip     = strip == before ? (strip + 1) % STRIP_KINDS : strip;
        before    = strip;
        Mountain__Add(generator, (LayoutFiles){PRESET_SIEGE_STRIP + strip, 1}, i * BLOCK, 0, BLOCK, STRIP_HEIGHT);
    }
    Mountain__Add(generator, (LayoutFiles){PRESET_SIEGE_TOWN, 1}, last, 0, BLOCK, STRIP_HEIGHT);
    Mountain__AddPass(generator, WILDERNESS_EAST, last + BLOCK - EDGE, SIEGE_GATE, GATE_SIZE,
                      (PathPoint){last + BLOCK - 2, SIEGE_GATE + 2});
    Mountain__AddPass(generator, WILDERNESS_WEST, 0, 0, WIDE_PASS, (PathPoint){2, SIEGE_END + 1});
    generator->result->goal = (PathPoint){BLOCK / 2, SIEGE_END + 1};
}

// Where heroes come from
static void Mountain__PlaceBack(Generator *generator, MountainKind kind, uint32_t seed) {
    const int  right = generator->columns - 1;
    const int  end   = generator->rows - 1;
    const bool south =
        kind != MOUNTAIN_HIGHLANDS &&
        Mountain_GetWayOn(kind == MOUNTAIN_TUNDRA ? kind : (MountainKind)(kind - 1), seed) == WILDERNESS_NORTH;
    if (kind == MOUNTAIN_HIGHLANDS) {
        const int y = (end - 1) * BLOCK;
        Mountain__Place(generator, (LayoutFiles){PRESET_FROM_SIEGE, 1}, right, end - 1, 1, 2);
        Mountain__AddPass(generator, WILDERNESS_EAST, ((right + 1) * BLOCK) - EDGE, y, WIDE_PASS,
                          (PathPoint){((right + 1) * BLOCK) - 3, y + SIEGE_END + 1});
    } else if (kind == MOUNTAIN_TUNDRA) {
        const int place = 1 + Mountain__Random(generator, (south ? generator->columns : generator->rows) - 3);
        Mountain__Place(generator, (LayoutFiles){south ? PRESET_OUT_SOUTH : PRESET_OUT_EAST, 1}, south ? place : right,
                        south ? end : place, south ? 2 : 1, south ? 1 : 2);
    } else if (south) {
        const int column = 1 + Mountain__Random(generator, generator->columns - 3);
        const int x      = (column * BLOCK) + 13; // The gap in the layout
        Mountain__Place(generator, (LayoutFiles){PRESET_BACK_SOUTH, 1}, column, end, 2, 1);
        Mountain__AddPass(generator, WILDERNESS_SOUTH, x - ACROSS_OFFSET, ((end + 1) * BLOCK) - EDGE, ACROSS_PASS,
                          (PathPoint){x + 3, ((end + 1) * BLOCK) - 3});
    } else {
        const int row = 1 + Mountain__Random(generator, generator->rows - 3);
        const int y   = row * BLOCK;
        Mountain__Place(generator, (LayoutFiles){PRESET_BACK_EAST, 1}, right, row, 1, 2);
        Mountain__AddPass(generator, WILDERNESS_EAST, ((right + 1) * BLOCK) - EDGE, y, WIDE_PASS,
                          (PathPoint){((right + 1) * BLOCK) - 3, y + BLOCK});
    }
}

// A pass or a cave in the cliffs
static void Mountain__PlaceOnward(Generator *generator, MountainKind kind, uint32_t seed) {
    const bool north  = Mountain_GetWayOn(kind, seed) == WILDERNESS_NORTH;
    const int  place  = 1 + Mountain__Random(generator, (north ? generator->columns : generator->rows) - 3);
    const int  column = north ? place : 0;
    const int  row    = north ? 0 : place;
    int        preset = north ? PRESET_ON_NORTH : PRESET_ON_WEST;
    if (kind == MOUNTAIN_PLATEAU) {
        preset = north ? PRESET_CAVE_NORTH : PRESET_CAVE_WEST;
    } else if (kind == MOUNTAIN_TUNDRA) {
        preset = north ? PRESET_SNOW_NORTH : PRESET_SNOW_WEST;
    }
    Mountain__Place(generator, (LayoutFiles){preset, 1}, column, row, north ? 2 : 1, north ? 1 : 2);
    generator->result->goal =
        north ? (PathPoint){(column + 1) * BLOCK, BLOCK - 2} : (PathPoint){BLOCK - 2, (row + 1) * BLOCK};
    if (kind == MOUNTAIN_HIGHLANDS && north) {
        const int x = (column * BLOCK) + 12;
        Mountain__AddPass(generator, WILDERNESS_NORTH, x - ACROSS_OFFSET, 0, ACROSS_PASS, (PathPoint){x + 3, 3});
    } else if (kind == MOUNTAIN_HIGHLANDS) {
        const int y = row * BLOCK;
        Mountain__AddPass(generator, WILDERNESS_WEST, 0, y, WIDE_PASS, (PathPoint){2, y + BLOCK});
    }
}

// Barricades across the way from west to east, or from north to south. They need free ground at both borders.
static void Mountain__PlaceLines(Generator *generator, bool across, int prisons) {
    const int length = across ? generator->columns : generator->rows;
    const int places = across ? generator->rows : generator->columns;
    int       placed = 0;
    for (int place = 1 + Mountain__Random(generator, 2); place < places - 1; place += 2) {
        const bool free = across ? !generator->used[place][0] && !generator->used[place][length - 1]
                                 : !generator->used[0][place] && !generator->used[length - 1][place];
        if (!free) {
            place--; // Try the next one
            continue;
        }
        int way = Mountain__Random(generator, WAY_COUNT);
        for (int i = 0; i < length; i++) {
            const int   next   = Mountain__Random(generator, WAY_COUNT);
            LayoutFiles layout = lines[!across].middle[way][next];
            if (i == 0) {
                layout = lines[!across].first[way];
            } else if (i == length - 1) {
                layout = lines[!across].last[way];
            } else if (placed < prisons) {
                layout = (LayoutFiles){PRESET_PRISON + layout.preset - PRESET_LINE_AA, 1};
                placed++;
            }
            if (generator->snow != 0) {
                layout = (LayoutFiles){layout.preset + SNOW_BARRICADE, 1};
            }
            Mountain__Place(generator, layout, across ? i : place, across ? place : i, 1, 1);
            way = i == 0 ? way : next;
        }
    }
}

static void Mountain__PlaceBorders(Generator *generator) {
    const Borders *kind = &borders[generator->snow];
    for (int i = 0; i < generator->columns * generator->rows; i++) {
        const int  column = i % generator->columns;
        const int  row    = i / generator->columns;
        const bool west   = column == 0;
        const bool east   = column == generator->columns - 1;
        if (generator->used[row][column]) {
            continue;
        }
        if (row == 0) {
            Mountain__Place(generator, west ? kind->northwest : (east ? kind->northeast : kind->north), column, row, 1,
                            1);
        } else if (row == generator->rows - 1) {
            Mountain__Place(generator, west ? kind->southwest : (east ? kind->southeast : kind->south), column, row, 1,
                            1);
        } else if (west || east) {
            Mountain__Place(generator, west ? kind->west : kind->east, column, row, 1, 1);
        }
    }
}

static void Mountain__FillGround(Generator *generator) {
    int free = 0;
    for (int i = 0; i < generator->columns * generator->rows; i++) {
        free += generator->used[i / generator->columns][i % generator->columns] ? 0 : 1;
    }
    int portal = free > 1 ? Mountain__Random(generator, free) : -1;
    for (int i = 0; i < generator->columns * generator->rows && portal >= 0; i++) {
        const int column = i % generator->columns;
        const int row    = i / generator->columns;
        if (!generator->used[row][column] && portal-- == 0) {
            Mountain__Place(generator, (LayoutFiles){PRESET_HELL_PORTAL, 1}, column, row, 1, 1);
            generator->result->pieces[generator->result->piece_count - 1].file = 1 + generator->snow;
            generator->result->portal = (PathPoint){(column * BLOCK) + 6, (row * BLOCK) + 8};
        }
    }
    free         -= free > 1;
    int waypoint  = free > 0 ? Mountain__Random(generator, free * 4) : 0; // The number of the plot with it
    for (int i = 0; i < generator->columns * generator->rows; i++) {
        const int column = i % generator->columns;
        const int row    = i / generator->columns;
        for (int k = 0; k < 4 && !generator->used[row][column]; k++) {
            const int   x      = (column * BLOCK) + (k % 2 * PLOT);
            const int   y      = (row * BLOCK) + (k / 2 * PLOT);
            LayoutFiles layout = plots[generator->snow][Mountain__Random(generator, PRESET_FILES)];
            if (waypoint-- == 0) {
                layout                      = waypoints[generator->snow];
                generator->result->waypoint = (PathPoint){x + (PLOT / 2), y + (PLOT / 2)};
            } else if (Mountain__Random(generator, TREASURE_ODDS) == 0) {
                layout = treasures[generator->snow];
            }
            Mountain__Add(generator, layout, x, y, PLOT, PLOT);
        }
    }
}

void Mountain_Generate(Wilderness *result, MountainKind kind, uint32_t seed) {
    const bool wide      = kind != MOUNTAIN_PLATEAU || Mountain_GetWayOn(MOUNTAIN_HIGHLANDS, seed) == WILDERNESS_WEST;
    Generator  generator = {.result  = result,
                            .random  = Mountain__Mix(seed ^ (0xA77EU + (uint32_t)kind)),
                            .columns = wide ? LONG_SIDE : SHORT_SIDE,
                            .rows    = wide ? SHORT_SIDE : LONG_SIDE,
                            .snow    = kind == MOUNTAIN_TUNDRA};
    memset(result, 0, sizeof(*result));
    generator.random += generator.random == 0;
    if (kind == MOUNTAIN_SIEGE) {
        Mountain__PlaceSiege(&generator);
        result->right  = STRIP_COUNT * BLOCK;
        result->bottom = STRIP_HEIGHT;
    } else {
        Mountain__PlaceBack(&generator, kind, seed);
        Mountain__PlaceOnward(&generator, kind, seed);
        // They cross the longer side, so there is always one in the way
        Mountain__PlaceLines(&generator, !wide, kind == MOUNTAIN_HIGHLANDS ? PRISON_COUNT : 0);
        Mountain__PlaceBorders(&generator);
        Mountain__FillGround(&generator);
        result->right  = generator.columns * BLOCK;
        result->bottom = generator.rows * BLOCK;
    }
    result->left    = -EDGE;
    result->top     = -EDGE;
    result->right  += EDGE;
    result->bottom += EDGE;
}
