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
    {.level = 39, .unique = "The Cow King", .has_home = true},
    {.level = 40, .passes = {41}},
    {.level = 41, .passes = {40, 42}},
    {.level = 42, .passes = {41, 43}},
    {.level = 43, .unique = "Beetleburst", .has_home = true, .passes = {42, 44}, .inhabitant = 48},
    {.level = 44, .unique = "Dark Elder", .has_home = true, .passes = {43, 45}, .inhabitant = 52},
    {.level = 45, .passes = {44}},
    {.level = 49, .unique = "Radament", .has_home = true, .inhabitant = 18, .quest = QUEST_RADAMENT + 1},
    {.level = 54, .unique = "Fire Eye", .has_home = true, .inhabitant = 51},
    {.level = 60, .unique = "Bloodwitch the Wild", .has_home = true, .inhabitant = 46},
    {.level = 61, .unique = "Fangskin", .has_home = true, .inhabitant = 47},
    {.level = 64, .unique = "Coldworm the Burrower", .has_home = true, .inhabitant = 50},
    {.level = 73, .inhabitant = 19, .boss = "Duriel", .quest = QUEST_TOMBS + 1},
    {.level = 74, .unique = "The Summoner", .has_home = true, .inhabitant = 17, .quest = QUEST_SUMMONER + 1},
    {.level = 75, .passes = {76}},
    {.level = 76, .passes = {75, 77}},
    {.level = 77, .passes = {76, 78}},
    {.level = 78, .unique = "Stormtree", .passes = {77, 79}, .quest = QUEST_BIRD + 1}, // Has the figurine
    {.level = 79, .passes = {78, 80}},
    {.level = 80, .passes = {79, 81}},
    {.level = 81, .passes = {80, 82}},
    {.level = 82, .passes = {81, 83}},
    {.level    = 83,
     .unique   = "Ismail Vilehand",
     .guards   = {"Geleb Flamefinger", "Toorc Icefist"},
     .has_home = true,
     .passes   = {82},
     .quest    = QUEST_COUNCIL + 1},
    {.level = 85, .unique = "Web Mage the Burning"},
    {.level = 91, .unique = "Witch Doctor Endugu", .has_home = true, .inhabitant = 29},
    {.level = 92, .unique = "Icehawk Riftwing"},
    {.level = 94, .unique = "Sarina the Battlemaid", .has_home = true, .inhabitant = 31},
    {.level      = 102,
     .guards     = {"Bremm Sparkfist", "Wyand Voidfinger", "Maffer Dragonhand"},
     .has_home   = true,
     .inhabitant = 35,
     .boss       = "Mephisto",
     .quest      = QUEST_GUARDIAN + 1},
    {.level = 103, .passes = {104}},
    {.level = 104, .passes = {103, 105}},
    {.level = 105, .passes = {104, 106}, .inhabitant = 13, .boss = "izual", .quest = QUEST_IZUAL + 1},
    {.level = 106, .passes = {105}},
    {.level      = 107,
     .unique     = "The Feature Creep",
     .has_home   = true,
     .passes     = {108},
     .inhabitant = 27}, // Has the hammer
    {.level = 108, .passes = {107}, .quest = QUEST_DIABLO + 1}, // He only comes when all seals are open
    {.level = 109, .passes = {110}},
    {.level = 110, .unique = "Siege Boss", .has_home = true, .passes = {109, 111}, .quest = QUEST_SIEGE + 1},
    {.level = 111, .unique = "Eyeback Unleashed", .passes = {110, 112}},
    {.level = 112, .unique = "Threash Socket", .passes = {111}},
    {.level = 114, .unique = "Frozenstein"},
    {.level = 115, .unique = "Bonesaw Breaker"},
    {.level = 119, .unique = "Snapchip Shatter"},
    {.level = 120, .quest = QUEST_ANCIENTS + 1}, // They sleep until somebody touches the altar
    {.level = 121, .unique = "Pindleskin", .has_home = true, .inhabitant = 39},
    {.level = 123, .unique = "Anodized Elite"},
    {.level = 124, .inhabitant = 49, .boss = "Nihlathak", .quest = QUEST_BETRAYAL + 1},
    {.level = 125, .unique = "Axe Dweller"},
    {.level = 126, .unique = "Megaflow Rectifier"},
    {.level = 127, .unique = "Magma Torquer"},
    {.level = 131, .inhabitant = 28}, // The throne. The servants of Baal come one after the other
    {.level = 132, .inhabitant = 33, .boss = "Baal Crab", .quest = QUEST_BAAL + 1},
};

static const struct {
    int            level;
    WildernessPass passes[WILDERNESS_MAX_PASSES];
} edges[] = {
    {26,  {{WILDERNESS_SOUTH, 6, 11, 52, {48, 13}}, {WILDERNESS_NORTH, 24, 0, 8, {28, 4}}} },
    {27,  {{WILDERNESS_SOUTH, 24, 33, 8, {28, 35}}, {WILDERNESS_NORTH, 22, 0, 12, {28, 4}}}},
    {32,  {{WILDERNESS_NORTH, 3, 0, 15, {11, 5}}}                                          },
    {33,  {{WILDERNESS_SOUTH, 6, 27, 16, {14, 29}}}                                        },
    {75,  {{WILDERNESS_NORTH, 24, 0, 8, {28, 5}}}                                          },
    {103, {{WILDERNESS_EAST, 24, 16, 8, {28, 17}}}                                         },
    {109, {{WILDERNESS_WEST, 0, 16, 5, {3, 18}}}                                           },
    {40,  {{WILDERNESS_WEST, 0, 8, 12, {3, 13}}}                                           },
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
