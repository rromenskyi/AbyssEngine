#include "Regions.h"
#include <stddef.h>

// The names of the monsters are keys of the table of unique monsters
static const Region regions[] = {
    {2,  NULL,                false, {3, 0, 0} },
    {3,  "Bishibosh",         true,  {2, 4, 17}},
    {4,  "Rakanishu",         true,  {3, 0, 0} },
    {5,  "Treehead WoodFist", true,  {6, 0, 0} },
    {6,  NULL,                false, {5, 7, 0} },
    {7,  NULL,                false, {6, 0, 0} },
    {8,  "Corpsefire",        false, {0, 0, 0} },
    {9,  "Coldcrow",          false, {0, 0, 0} },
    {17, NULL,                false, {3, 0, 0} },
    {18, "Bonebreak",         true,  {0, 0, 0} },
    {38, "Griswold",          true,  {0, 0, 0} },
};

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
