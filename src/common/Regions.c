#include "Regions.h"
#include <stddef.h>

// The names of the monsters are keys of the table of unique monsters
static const Region regions[] = {
    {.level = 2, .passes = {3}},
    {.level = 3, .unique = "Bishibosh", .has_home = true, .passes = {2, 4, 17}},
    {.level = 4, .unique = "Rakanishu", .has_home = true, .passes = {3}},
    {.level = 5, .unique = "Treehead WoodFist", .has_home = true, .passes = {6}},
    {.level = 6, .passes = {5, 7}},
    {.level = 7, .passes = {6, 26}},
    {.level = 8, .unique = "Corpsefire"},
    {.level = 9, .unique = "Coldcrow"},
    {.level = 17, .passes = {3}, .inhabitant = 12, .boss = "Bloodraven", .quest = QUEST_RAVEN + 1},
    {.level = 18, .unique = "Bonebreak", .has_home = true, .inhabitant = 35},
    {.level = 25, .unique = "The Countess", .has_home = true, .inhabitant = 40, .quest = QUEST_TOWER + 1},
    {.level = 26, .passes = {7, 27}},
    {.level = 27, .passes = {26, 28}},
    {.level      = 28,
     .unique     = "The Smith",
     .has_home   = true,
     .passes     = {27},
     .inhabitant = 44}, // The generator knows where
    {.level = 32, .passes = {33}},
    {.level = 33, .unique = "Boneash", .has_home = true, .passes = {32}, .inhabitant = 43},
    {.level = 37, .inhabitant = 27, .boss = "Andariel", .quest = QUEST_ANDARIEL + 1},
    {.level = 38, .unique = "Griswold", .has_home = true},
};

static const struct {
    int            level;
    WildernessPass passes[WILDERNESS_MAX_PASSES];
} edges[] = {
    {26, {{WILDERNESS_SOUTH, 6, 11, 52, {48, 13}}, {WILDERNESS_NORTH, 24, 0, 8, {28, 4}}} },
    {27, {{WILDERNESS_SOUTH, 24, 33, 8, {28, 35}}, {WILDERNESS_NORTH, 22, 0, 12, {28, 4}}}},
    {32, {{WILDERNESS_NORTH, 3, 0, 15, {11, 5}}}                                          },
    {33, {{WILDERNESS_SOUTH, 6, 27, 16, {14, 29}}}                                        },
};

const WildernessPass *Regions_GetEdge(int level, int pass) {
    if (pass < 0 || pass >= WILDERNESS_MAX_PASSES) {
        return NULL;
    }
    for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); i++) {
        if (edges[i].level == level && edges[i].passes[pass].width > 0) {
            return &edges[i].passes[pass];
        }
    }
    return NULL;
}

const Region *Regions_Find(int level) {
    static const Region nothing;
    for (size_t i = 0; i < sizeof(regions) / sizeof(regions[0]); i++) {
        if (regions[i].level == level) {
            return &regions[i];
        }
    }
    return &nothing;
}

int Regions_FindPass(int level, int other) {
    const Region *region = Regions_Find(level);
    for (int i = 0; i < WILDERNESS_MAX_PASSES && other != 0; i++) {
        if (region->passes[i] == other) {
            return i;
        }
    }
    return -1;
}
