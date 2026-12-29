#include "Regions.h"
#include <stddef.h>

// The names of the monsters are keys of the table of unique monsters
static const Region regions[] = {
    {2,  NULL,                false, {3, 0, 0}  },
    {3,  "Bishibosh",         true,  {2, 4, 17} },
    {4,  "Rakanishu",         true,  {3, 0, 0}  },
    {5,  "Treehead WoodFist", true,  {6, 0, 0}  },
    {6,  NULL,                false, {5, 7, 0}  },
    {7,  NULL,                false, {6, 26, 0} },
    {8,  "Corpsefire",        false, {0, 0, 0}  },
    {9,  "Coldcrow",          false, {0, 0, 0}  },
    {17, NULL,                false, {3, 0, 0}  },
    {18, "Bonebreak",         true,  {0, 0, 0}  },
    {26, NULL,                false, {7, 27, 0} },
    {27, NULL,                false, {26, 28, 0}},
    {28, NULL,                false, {27, 0, 0} }, // The generator knows where
    {32, NULL,                false, {33, 0, 0} },
    {33, NULL,                false, {32, 0, 0} },
    {38, "Griswold",          true,  {0, 0, 0}  },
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
    for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); i++) {
        if (edges[i].level == level && pass < WILDERNESS_MAX_PASSES && edges[i].passes[pass].width > 0) {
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
