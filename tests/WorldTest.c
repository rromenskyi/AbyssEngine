// Players with different computers must get the same world from the same seed. If a change of the generators is meant
// to make other worlds, put the new sums here, and raise SESSION_VERSION.
#undef NDEBUG
#include "../src/common/Maze.h"
#include "../src/common/Wilderness.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define SEEDS      200
#define MOOR_SUM   0xA4C300C9U
#define PLAINS_SUM 0xE1E4BBD6U
#define GRAVES_SUM 0x10513396U
#define CAVE_SUM   0xAEC0C626U
#define CRYPT_SUM  0x2BA2DE11U
#define EXTRA_SUM  0x97ED863BU

static uint32_t sum;

static void add(int value) {
    for (int i = 0; i < 4; i++) {
        sum = (sum ^ (((uint32_t)value >> (i * 8)) & 0xFF)) * 16777619U;
    }
}

static void add_points(const PathPoint *points, int count) {
    add(count);
    for (int i = 0; i < count; i++) {
        add(points[i].x);
        add(points[i].y);
    }
}

static void add_wilderness(const Wilderness *w) {
    add(w->piece_count);
    for (int i = 0; i < w->piece_count; i++) {
        const WildernessPiece *piece    = &w->pieces[i];
        const int              fields[] = {piece->preset, piece->file,   piece->x,     piece->y,
                                           piece->width,  piece->height, piece->closed};
        for (int k = 0; k < 7; k++) {
            add(fields[k]);
        }
    }
    add_points(w->road, w->road_length);
    add_points(w->branch, w->branch_length);
    add_points(w->side_road, w->side_road_length);
    add(w->pass_count);
    for (int i = 0; i < w->pass_count; i++) {
        add((int)w->passes[i].side);
        add(w->passes[i].x);
        add(w->passes[i].y);
        add_points(&w->passes[i].arrival, 1);
    }
    add_points(&w->waypoint, 1);
    add_points(&w->goal, 1);
}

static void add_cave(MazeKind kind, uint32_t seed) {
    const int  cave_special[]  = {MAZE_SPECIAL_DOWN, MAZE_SPECIAL_COLDCROW};
    const int  crypt_special[] = {MAZE_SPECIAL_BONEBREAK, MAZE_SPECIAL_TREASURE};
    Maze       cave;
    const bool plain = kind == MAZE_KIND_CAVE;
    MazePlan   plan  = {.kind = kind, .rooms = plain ? 7 : 12, .seed = seed, .special_count = 2};
    memcpy(plan.specials, plain ? cave_special : crypt_special, 2 * sizeof(MazeSpecial));
    Maze_Generate(&cave, &plan);
    add(cave.room_count);
    add(cave.entrance);
    for (int i = 0; i < cave.room_count; i++) {
        add(cave.rooms[i].column);
        add(cave.rooms[i].row);
        add((int)cave.rooms[i].exits);
        add(cave.rooms[i].preset);
        add(cave.rooms[i].file);
    }
}

static void check(const char *name, uint32_t expected) {
    printf("%s 0x%08X\n", name, (unsigned)sum);
    fflush(stdout);
    assert(sum == expected);
    sum = 2166136261U;
}

int main(void) {
    static const WildernessPlan plan = {WILDERNESS_CAMP, true, true, true, true, 123, 0};
    static Wilderness           w;
    sum = 2166136261U;
    for (uint32_t seed = 0; seed < SEEDS; seed++) {
        Wilderness_Generate(&w, (WildernessSide)(seed % WILDERNESS_SIDE_COUNT), seed * 7919U);
        add_wilderness(&w);
    }
    check("moor", MOOR_SUM);
    for (uint32_t seed = 0; seed < SEEDS; seed++) {
        Wilderness_GenerateLevel(&w, &plan, (WildernessSide)(seed % WILDERNESS_SIDE_COUNT), seed * 7919U);
        add_wilderness(&w);
    }
    check("plains", PLAINS_SUM);
    for (uint32_t seed = 0; seed < SEEDS; seed++) {
        WildernessPlan more = plan;
        more.extra          = seed % 2 == 0 ? WILDERNESS_BOOK : WILDERNESS_TOWER;
        Wilderness_GenerateLevel(&w, &more, (WildernessSide)(seed % WILDERNESS_SIDE_COUNT), seed * 7919U);
        add_wilderness(&w);
        for (int i = 0; i < w.pass_count; i++) {
            add(w.passes[i].width);
        }
    }
    check("extra", EXTRA_SUM);
    for (uint32_t seed = 0; seed < SEEDS; seed++) {
        Wilderness_GenerateGraveyard(&w, (WildernessSide)(seed % WILDERNESS_SIDE_COUNT), seed * 7919U);
        add_wilderness(&w);
    }
    check("graves", GRAVES_SUM);
    for (uint32_t seed = 0; seed < SEEDS; seed++) {
        add_cave(MAZE_KIND_CAVE, seed * 7919U);
    }
    check("cave", CAVE_SUM);
    for (uint32_t seed = 0; seed < SEEDS; seed++) {
        add_cave(MAZE_KIND_CRYPT, seed * 7919U);
    }
    check("crypt", CRYPT_SUM);
    return 0;
}
