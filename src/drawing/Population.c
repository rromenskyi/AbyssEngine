#include "Population.h"
#include "../common/Chests.h"
#include "../common/FileManager.h"
#include "../common/GameText.h"
#include "../common/HeroSave.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/Walker.h"
#include "../types/DataTable.h"
#include "Character.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MIN_PAUSE         2000 // Milliseconds
#define PAUSE_RANGE       5000
#define STASH_TABLE_ID    267
#define PORTAL_TABLE_ID   60
#define TORCH_TABLE_ID    37
#define WAYPOINT_TABLE_ID 119
#define FIRE_TABLE_ID     39
#define FIRST_RACK        106 // For weapons
#define LAST_RACK         107
#define FIRST_BRAZIER     283 // Of the second act
#define LAST_BRAZIER      287
#define WAYPOINT_FUNCTION 23 // What happens to those who use it
#define WANDER_RADIUS     4  // Subtiles
#define WARP_DISTANCE     10 // No chests closer to the way to another level

typedef struct CharacterKind {
    int         act;
    uint32_t    id;      // In the map
    const char *token;   // Of the images in the monster table, some people look different in every act
    const char *name;    // Shown to the player, NULL for animals and those who have nothing to say
    bool        wanders; // Walks around without a path in the map
    PeopleGroup group;
} CharacterKind;

typedef struct ObjectKind {
    int         act;
    uint32_t    id;       // In the map
    int         table_id; // In the object table
    int         mode;
    bool        flat;
    const char *name; // Shown to the player, NULL if it cannot be used
    ThingUse    use;
    int         number;
} ObjectKind;

// The numbers of people are in no table. Where they stand on the map tells who they are.
static const CharacterKind character_kinds[] = {
    {1, 0, "GH", "Gheed", false},
    {1, 1, "DC", "Deckard Cain", false},
    {1, 2, "PS", "Akara", false},
    {1, 3, "CK", NULL, true},
    {1, 4, "RG", NULL, false},
    {1, 5, "RC", "Kashya", false},
    {1, 7, "WA", "Warriv", false},
    {1, 8, "CI", "Charsi", false},
    {1, 13, "CW", NULL, true},
    {2, 0, "WX", "Warriv", false},
    {2, 1, "AS", "Atma", false},
    {2, 2, "DR", "Drognan", false},
    {2, 3, "OF", "Fara", false},
    {2, 8, "GR", "Greiz", false},
    {2, 9, "EL", "Elzix", false},
    {2, 10, "LY", "Lysander", false},
    {2, 11, "MS", "Meshif", false},
    {2, 12, "GE", "Geglash", false},
    {2, 20, "2D", "Deckard Cain", false},
    {2, 22, "2M", NULL, true},
    {2, 23, "GU", NULL, true},
    {2, 24, "JE", "Jerhyn", false},
    {2, 25, "M1", NULL, false},
    {2, 26, "M2", NULL, false},
    {2, 57, "TX", "Tyrael", false}, // In the chamber behind the tomb
    {3, 0, "AH", "Asheara", false},
    {3, 2, "IW", NULL, false},
    {3, 3, "IW", NULL, false},
    {3, 4, "AL", "Alkor", false},
    {3, 6, "TZ", "Natalya", false},
    {3, 7, "HR", "Hratli", false},
    {3, 8, "M3", "Meshif", false},
    {3, 15, "OR", "Ormus", false},
    {3, 25, "1D", "Deckard Cain", false}, // At one of several places
    {4, 7, "TY", "Tyrael", false},
    {4, 10, "ja", "Jamella", false},
    {4, 11, "20", "Halbu", false},
    {4, 25, "1D", "Deckard Cain", false},
    {5, 2, "XT", "Malah", false},
    {5, 3, "0J", "Nihlathak", false, PEOPLE_GROUP_TRAITOR},
    {5, 4, "XV", "Qual-Kehk", false},
    {5, 21, "1D", "Deckard Cain", false},
    {5, 24, "0G", NULL, false, PEOPLE_GROUP_STATUES},
    {5, 25, "0H", NULL, false, PEOPLE_GROUP_STATUES},
    {5, 26, "0I", NULL, false, PEOPLE_GROUP_STATUES},
    {5, 28, "41", NULL, false, PEOPLE_GROUP_THRONE},
    {5, 30, "6z", NULL, false},
    {5, 31, "6z", NULL, false},
    {5, 32, "6z", NULL, false},
    {5, 48, "CK", NULL, true},
};

enum ObjectMode { OBJECT_MODE_NEUTRAL, OBJECT_MODE_OPERATING, OBJECT_MODE_OPENED };
static const char *object_mode_tokens[] = {"nu", "op", "on"};

static const ObjectKind object_kinds[] = {
    {1, 1,            37,                OBJECT_MODE_OPENED,  false, NULL,                   THING_USE_NONE,             0                 }, // Torch
    {1, 2,            39,                OBJECT_MODE_OPENED,  false, NULL,                   THING_USE_NONE,             0                 }, // Bonfire
    {1, 3,            35,                OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, // Banners
    {1, 4,            36,                OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, //
    {1, 6,            17,                OBJECT_MODE_NEUTRAL, false, "Cairn Stone",          THING_USE_STONE,            0                 }, // Cairn Stones
    {1, 7,            18,                OBJECT_MODE_NEUTRAL, false, "Cairn Stone",          THING_USE_STONE,            1                 }, //
    {1, 8,            19,                OBJECT_MODE_NEUTRAL, false, "Cairn Stone",          THING_USE_STONE,            2                 }, //
    {1, 9,            20,                OBJECT_MODE_NEUTRAL, false, "Cairn Stone",          THING_USE_STONE,            3                 }, //
    {1, 10,           21,                OBJECT_MODE_NEUTRAL, false, "Cairn Stone",          THING_USE_STONE,            4                 }, //
    {1, 11,           22,                OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, //
    {1, 52,           WAYPOINT_TABLE_ID, OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // Waypoint
    {1, 102,          STASH_TABLE_ID,    OBJECT_MODE_NEUTRAL, false, "Stash",                THING_USE_NONE,             0                 }, // Stash
    {1, 12,           30,                OBJECT_MODE_NEUTRAL, false, "Tree of Inifuss",      THING_USE_TREE,             0                 },
    {1, 26,           26,                OBJECT_MODE_NEUTRAL, false, "Cain's Gibbet",        THING_USE_GIBBET,           0                 },
    {1, 25,           8,                 OBJECT_MODE_NEUTRAL, false, "Moldy Tome",           THING_USE_BOOK,             0                 }, // About the Countess
    {1, 36,           108,               OBJECT_MODE_NEUTRAL, false, "Horadric Malus",       THING_USE_MALUS,            0                 }, // The tools of Charsi
    {1, 43,           160,               OBJECT_MODE_OPENED,  false, NULL,                   THING_USE_NONE,             0                 }, // The fires of Tristram
    {1, 44,           161,               OBJECT_MODE_OPENED,  false, NULL,                   THING_USE_NONE,             0                 }, //
    {1, 45,           162,               OBJECT_MODE_OPENED,  false, NULL,                   THING_USE_NONE,             0                 }, //
    {1, 19,           106,               OBJECT_MODE_NEUTRAL, false, "Weapon Rack",          THING_USE_NONE,             0                 }, // Along both walls
    {1, 20,           107,               OBJECT_MODE_NEUTRAL, false, "Weapon Rack",          THING_USE_NONE,             0                 }, //
    {2, 10,           156,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 },
    {2, 2,            192,               OBJECT_MODE_NEUTRAL, true,  "Teleporter",           THING_USE_PAD,              0                 }, // Of the Arcane Sanctuary
    {2, 3,            304,               OBJECT_MODE_NEUTRAL, true,  "Teleporter",           THING_USE_PAD,              0                 }, //
    {2, 4,            305,               OBJECT_MODE_NEUTRAL, true,  "Teleporter",           THING_USE_PAD,              0                 }, //
    {2, 5,            306,               OBJECT_MODE_NEUTRAL, true,  "Teleporter",           THING_USE_PAD,              0                 }, //
    {2, 88,           288,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the cellars
    {2, 115,          323,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the sewers
    {2, 134,          402,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the canyon and the sanctuary
    {2, 21,           STASH_TABLE_ID,    OBJECT_MODE_NEUTRAL, false, "Stash",                THING_USE_NONE,             0                 },
    {2, 53,           283,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, // Braziers
    {2, 93,           285,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, //
    {2, 94,           286,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, //
    {2, 95,           287,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, //
    {2, 120,          355,               OBJECT_MODE_NEUTRAL, false, "Chest",                THING_USE_PART,             STAFF_QUEST_SCROLL},
    {2, 109,          354,               OBJECT_MODE_NEUTRAL, false, "Chest",                THING_USE_PART,             STAFF_QUEST_CUBE  },
    {2, 121,          356,               OBJECT_MODE_NEUTRAL, false, "Chest",                THING_USE_PART,             STAFF_QUEST_SHAFT },
    {2, 23,           149,               OBJECT_MODE_NEUTRAL, false, "Tainted Sun Altar",    THING_USE_ALTAR,            0                 },
    {2, 126,          152,               OBJECT_MODE_NEUTRAL, false, "Orifice",              THING_USE_ORIFICE,          0                 },
    {2, 14,           357,               OBJECT_MODE_NEUTRAL, false, "Horazon's Journal",    THING_USE_JOURNAL,          0                 },
    {2, 89,           298,               OBJECT_MODE_OPENED,  false, "Portal",               THING_USE_PORTAL,           0                 }, // Of the Arcane Sanctuary
    {3, 1,            237,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 },
    {3, 84,           324,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the durance
    {3, 34,           STASH_TABLE_ID,    OBJECT_MODE_NEUTRAL, false, "Stash",                THING_USE_NONE,             0                 },
    {3, 108,          370,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, // Torches of the docks
    {3, 15,           193,               OBJECT_MODE_NEUTRAL, false, "Lam Esen's Tome",      THING_USE_TOME,             0                 },
    {3, 114,          405,               OBJECT_MODE_NEUTRAL, false, "Khalim's Chest",       THING_USE_RELIC,            KHALIM_QUEST_EYE  },
    {3, 115,          406,               OBJECT_MODE_NEUTRAL, false, "Khalim's Chest",       THING_USE_RELIC,            KHALIM_QUEST_BRAIN},
    {3, 113,          407,               OBJECT_MODE_NEUTRAL, false, "Khalim's Chest",       THING_USE_RELIC,            KHALIM_QUEST_HEART},
    {3, 97,           252,               OBJECT_MODE_NEUTRAL, false, "Gidbinn",              THING_USE_GIDBINN,          0                 },
    {3, 111,          404,               OBJECT_MODE_NEUTRAL, false, "Compelling Orb",       THING_USE_ORB,              0                 },
    {3, 101,          366,               OBJECT_MODE_OPENED,  true,  NULL,                   THING_USE_NONE,             0                 }, // Stairs in the sewers
    {4, 2,            398,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 },
    {4, 1,            145,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // Outside
    {4, 52,           STASH_TABLE_ID,    OBJECT_MODE_NEUTRAL, false, "Stash",                THING_USE_NONE,             0                 },
    {4, 42,           376,               OBJECT_MODE_NEUTRAL, false, "Hellforge",            THING_USE_FORGE,            0                 },
    {4, 50,           392,               OBJECT_MODE_NEUTRAL, true,  "Seal",                 THING_USE_SEAL,             0                 }, // In the west
    {4, 51,           393,               OBJECT_MODE_NEUTRAL, true,  "Seal",                 THING_USE_SEAL,             1                 }, //
    {4, 49,           394,               OBJECT_MODE_NEUTRAL, true,  "Seal",                 THING_USE_SEAL,             2                 }, // In the north
    {4, 48,           395,               OBJECT_MODE_NEUTRAL, true,  "Seal",                 THING_USE_SEAL,             3                 }, // In the east
    {4, 47,           396,               OBJECT_MODE_NEUTRAL, true,  "Seal",                 THING_USE_SEAL,             4                 }, //
    {4, 64,           408,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, // Fires of the fortress
    {4, 65,           409,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, //
    {5, 23,           429,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 },
    {5, 118,          429,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // On the mountain
    {5, 119,          496,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the snow
    {5, 103,          511,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the ice
    {5, 120,          539,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the temple
    {5, 101,          494,               OBJECT_MODE_OPENED,  true,  "Waypoint",             THING_USE_NONE,             0                 }, // In the keep
    {5, 44,           STASH_TABLE_ID,    OBJECT_MODE_NEUTRAL, false, "Stash",                THING_USE_NONE,             0                 },
    {5, 18,           436,               OBJECT_MODE_NEUTRAL, false, NULL,                   THING_USE_NONE,             0                 }, // Torches
    {5, 127,          546,               OBJECT_MODE_NEUTRAL, false, "Altar of the Heavens", THING_USE_ALTAR_OF_HEAVENS, 0                 },
    {5, HELL_GATE_ID, 451,               OBJECT_MODE_NEUTRAL, false, "Portal",               THING_USE_PORTAL,           0                 },
};

typedef struct Entity {
    const void      *kind; // Entities of the same kind share their images
    const char      *name;
    Character       *character;
    Character       *opening; // Replace the character of a chest that is opened, NULL if there are no images
    Character       *open;
    Walker           walker;
    PathPoint        home;
    const DS1Object *source;
    double           speed; // Subtiles per second, zero if it never moves
    uint32_t         pause; // Milliseconds until the next walk
    int              offset_x;
    int              offset_y;
    bool             flat;
    bool             stash;
    bool             waypoint;
    bool             light;
    bool             chest;
    bool             used;   // Has its last images, or is on the way to them
    bool             person; // Or an animal
    bool             gone;   // Has left, but the others keep their numbers
    PeopleGroup      group;
    ContainerKind    container;
    ThingUse         use;
    int              number;
} Entity;

struct Population {
    const LevelMap *map;
    Entity         *entities;
    size_t          count;
    uint32_t        random;
    int             level; // Of the area, decides what is in the chests
};

static uint32_t Population__Random(Population *population, uint32_t limit) {
    population->random = (population->random * 1664525U) + 1013904223U;
    return (population->random >> 16) % limit;
}

static DataTable *Population__LoadTable(const char *path) {
    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(path, &size);
    DataTable *result = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result);
    free(data);
    return result;
}

static Character *Population__FindImages(const Population *population, const void *kind) {
    for (size_t i = 0; i < population->count; i++) {
        if (population->entities[i].kind == kind) {
            return Character_Clone(population->entities[i].character);
        }
    }
    return NULL;
}

static bool Population__CreateCharacter(Population *population, Entity *entity, const DataTable *monsters, int act,
                                        const char *palette_name) {
    const CharacterKind *kind = NULL;
    for (size_t i = 0; i < sizeof(character_kinds) / sizeof(character_kinds[0]); i++) {
        if (character_kinds[i].act == act && character_kinds[i].id == entity->source->id) {
            kind = &character_kinds[i];
        }
    }
    const int row = kind == NULL ? DATA_TABLE_NOT_FOUND : DataTable_FindRowByText(monsters, "Code", kind->token);
    if (row == DATA_TABLE_NOT_FOUND) {
        LOG_DEBUG("Unknown character %u on the map", entity->source->id);
        return false;
    }

    entity->kind      = kind;
    entity->person    = true;
    entity->group     = kind->group;
    entity->name      = kind->name;
    entity->character = Population__FindImages(population, kind);
    if (entity->character == NULL) {
        const char    *token = DataTable_GetString(monsters, row, "Code");
        const HeroLook look  = Character_PickLook(token, DataTable_GetString(monsters, row, "BaseW"), 0);
        entity->character    = Character_CreateMonster(token, &look, palette_name);
    }
    if (entity->source->path_length > 0 || kind->wanders) {
        entity->speed = DataTable_GetInt(monsters, row, "Velocity");
    }
    entity->pause = Population__Random(population, PAUSE_RANGE);
    return entity->character != NULL;
}

static int Population__GetModeInt(const DataTable *table, int row, const char *column, int mode) {
    char name[32];
    snprintf(name, sizeof(name), "%s%d", column, mode);
    return DataTable_GetInt(table, row, name);
}

static Character *Population__LoadObject(const DataTable *objects, int row, int mode, const char *palette_name) {
    const int frames = Population__GetModeInt(objects, row, "FrameCnt", mode);
    const int speed  = Population__GetModeInt(objects, row, "FrameDelta", mode);
    return Character_CreateObject(DataTable_GetString(objects, row, "Token"), object_mode_tokens[mode],
                                  (uint32_t)SDL_max(frames, 0), (uint32_t)SDL_max(speed, 0), palette_name);
}

static void Population__BlockObject(const DataTable *objects, int row, int mode, PathPoint cell, LevelMap *map) {
    if (Population__GetModeInt(objects, row, "HasCollision", mode) != 0) {
        const int width  = SDL_clamp(DataTable_GetInt(objects, row, "SizeX"), 0, 32);
        const int height = SDL_clamp(DataTable_GetInt(objects, row, "SizeY"), 0, 32);
        LevelMap_Block(map, cell.x - (width / 2), cell.y - (height / 2), width, height);
    }
}

static bool Population__CreateObject(Population *population, Entity *entity, const DataTable *objects, LevelMap *map,
                                     const char *palette_name) {
    const ObjectKind *kind = NULL;
    for (size_t i = 0; i < sizeof(object_kinds) / sizeof(object_kinds[0]); i++) {
        if (object_kinds[i].act == LevelMap_GetAct(map) && object_kinds[i].id == entity->source->id) {
            kind = &object_kinds[i];
        }
    }
    if (kind != NULL && kind->use == THING_USE_PAD && LevelMap_GetLevelId(map) != LEVEL_ID_ARCANE) {
        kind = NULL; // These numbers mean something else there
    }
    const int row = kind == NULL ? DATA_TABLE_NOT_FOUND : DataTable_FindRow(objects, "Id", kind->table_id);
    if (row == DATA_TABLE_NOT_FOUND) {
        // Some are invisible, like sources of sounds
        LOG_DEBUG("Unknown object %u on the map", entity->source->id);
        return false;
    }

    entity->kind      = kind;
    entity->name      = kind->name;
    entity->flat      = kind->flat;
    entity->stash     = kind->table_id == STASH_TABLE_ID;
    entity->chest     = kind->table_id == FIRST_RACK || kind->table_id == LAST_RACK;
    entity->container = entity->chest ? CONTAINER_RACK : CONTAINER_CHEST;
    const int operate = DataTable_GetInt(objects, row, "OperateFn");
    entity->waypoint  = operate == WAYPOINT_FUNCTION;
    entity->light     = kind->table_id == TORCH_TABLE_ID || kind->table_id == FIRE_TABLE_ID ||
                    kind->use == THING_USE_PORTAL ||
                    (kind->table_id >= FIRST_BRAZIER && kind->table_id <= LAST_BRAZIER);
    entity->offset_x  = DataTable_GetInt(objects, row, "Xoffset");
    entity->offset_y  = DataTable_GetInt(objects, row, "Yoffset");
    entity->character = Population__FindImages(population, kind);
    if (entity->character == NULL) {
        entity->character = Population__LoadObject(objects, row, kind->mode, palette_name);
    }
    if (entity->character == NULL) {
        return false;
    }
    entity->use    = kind->use;
    entity->number = kind->number;
    if (kind->use == THING_USE_PORTAL && kind->act == 2) { // Others know their level later
        entity->number = LevelMap_GetLevelId(map) == LEVEL_ID_ARCANE ? LEVEL_ID_CELLAR_3 : LEVEL_ID_ARCANE;
    } else if (kind->use != THING_USE_NONE) {
        entity->opening = Population__LoadObject(objects, row, OBJECT_MODE_OPERATING, palette_name);
        entity->open    = Population__LoadObject(objects, row, OBJECT_MODE_OPENED, palette_name);
    }
    // Only the one in the town works from the beginning
    if (entity->waypoint && LevelMap_GetLevelId(map) != 0 && !LevelMap_IsTown(map, LevelMap_GetLevelId(map))) {
        Character *dark = Population__LoadObject(objects, row, OBJECT_MODE_NEUTRAL, palette_name);
        if (dark != NULL) {
            entity->open      = entity->character;
            entity->character = dark;
        }
    }
    Population__BlockObject(objects, row, kind->mode, entity->home, map);
    return true;
}

// Some people have several places in the layout. Returns true if somebody is there already, at the one of both that is
// closer to where heroes arrive.
static bool Population__MoveDouble(Population *population, const Entity *entity) {
    const PathPoint start = LevelMap_GetStart(population->map);
    for (size_t i = 0; i < population->count; i++) {
        Entity *other = &population->entities[i];
        if (!other->person || other->name == NULL || other->source->id != entity->source->id) {
            continue;
        }
        if (hypot(entity->home.x - start.x, entity->home.y - start.y) <
            hypot(other->home.x - start.x, other->home.y - start.y)) {
            other->home   = entity->home;
            other->source = entity->source;
            Walker_Place(&other->walker, entity->home);
        }
        return true;
    }
    return false;
}

Population *Population_Create(LevelMap *map, const char *palette_name, uint32_t seed) {
    uint32_t         source_count;
    const DS1Object *sources = LevelMap_GetObjects(map, &source_count);
    const PathGrid   grid    = LevelMap_GetCollision(map);
    Population      *result  = calloc(1, sizeof(Population));
    FAIL_IF_NULL(result);
    result->map      = map;
    result->random   = seed;
    result->entities = calloc((size_t)source_count + 1, sizeof(Entity));
    FAIL_IF_NULL(result->entities);

    DataTable *monsters = Population__LoadTable(TABLE_MONSTERS);
    DataTable *objects  = Population__LoadTable(TABLE_OBJECTS);
    for (uint32_t i = 0; i < source_count; i++) {
        const DS1Object *source = &sources[i];
        if (source->position.x < 0 || source->position.y < 0 || source->position.x >= grid.width ||
            source->position.y >= grid.height) {
            continue;
        }
        Entity entity = {0};
        entity.source = source;
        entity.home   = (PathPoint){source->position.x, source->position.y};
        Walker_Place(&entity.walker, entity.home);

        bool created = false;
        if (source->type == DS1_OBJECT_CHARACTER && Population__MoveDouble(result, &entity)) {
            continue;
        }
        if (source->type == DS1_OBJECT_CHARACTER) {
            created = Population__CreateCharacter(result, &entity, monsters, LevelMap_GetAct(map), palette_name);
        } else if (source->type == DS1_OBJECT_ITEM) {
            created = Population__CreateObject(result, &entity, objects, map, palette_name);
        }
        if (created) {
            // Do not let everybody move in step
            Character_Update(entity.character, Population__Random(result, 1000));
            result->entities[result->count++] = entity;
        }
    }
    DataTable_Destroy(&objects);
    DataTable_Destroy(&monsters);
    LOG_INFO("%d of %d things on the map created", (int)result->count, (int)source_count);
    return result;
}

static bool Population__CreateChest(Population *population, const ChestPlace *place, const DataTable *objects,
                                    LevelMap *map, const char *palette_name) {
    const int   row    = DataTable_FindRow(objects, "Id", place->table_id);
    Entity      entity = {.name = "Chest", .home = place->cell, .chest = true};
    const char *name   = DataTable_GetString(objects, row, "Name");
    if (strcmp(name, "chest") != 0) {
        entity.name      = GameText_Get(name, "Hiding Place");
        entity.container = strstr(name, "Corpse") != NULL ? CONTAINER_BODY : CONTAINER_STASH;
        entity.flat      = entity.container == CONTAINER_BODY;
    }
    entity.character = Population__LoadObject(objects, row, OBJECT_MODE_NEUTRAL, palette_name);
    if (entity.character == NULL) {
        LOG_WARN("Chest %d has no images", place->table_id);
        return false;
    }
    entity.opening  = Population__LoadObject(objects, row, OBJECT_MODE_OPERATING, palette_name);
    entity.open     = Population__LoadObject(objects, row, OBJECT_MODE_OPENED, palette_name);
    entity.offset_x = DataTable_GetInt(objects, row, "Xoffset");
    entity.offset_y = DataTable_GetInt(objects, row, "Yoffset");
    Walker_Place(&entity.walker, entity.home);
    Population__BlockObject(objects, row, OBJECT_MODE_NEUTRAL, entity.home, map);
    population->entities[population->count++] = entity;
    return true;
}

void Population_AddChests(Population *population, LevelMap *map, int level_id, PathPoint start,
                          const char *palette_name, uint32_t seed) {
    const PathGrid grid    = LevelMap_GetCollision(map);
    bool          *allowed = LevelMap_FindReachable(map, start);
    FAIL_IF_NULL(allowed);
    for (int y = 0; y < grid.height; y++) {
        for (int x = 0; x < grid.width; x++) {
            bool *cell  = &allowed[(y * grid.width) + x];
            *cell      &= LevelMap_GetLevelAt(map, x, y) == level_id;
            for (int i = 0; i < LevelMap_GetWarpCount(map); i++) {
                const PathPoint warp  = LevelMap_GetWarp(map, i);
                *cell                &= abs(x - warp.x) > WARP_DISTANCE || abs(y - warp.y) > WARP_DISTANCE;
            }
        }
    }

    DataTable        *levels  = Population__LoadTable(TABLE_LEVELS);
    DataTable        *groups  = Population__LoadTable(TABLE_OBJECT_GROUPS);
    DataTable        *objects = Population__LoadTable(TABLE_OBJECTS);
    const ChestTables tables  = {levels, groups, objects};
    ChestPlace        places[CHESTS_MAX];
    const int         count = Chests_Place(&tables, level_id, &grid, allowed, seed, places);
    population->level       = DataTable_GetInt(levels, DataTable_FindRow(levels, "Id", level_id), "MonLvl1");
    if (count > 0) {
        Entity *entities = realloc(population->entities, (population->count + (size_t)count) * sizeof(Entity));
        FAIL_IF_NULL(entities);
        population->entities = entities;
    }
    int created = 0;
    for (int i = 0; i < count; i++) {
        created += Population__CreateChest(population, &places[i], objects, map, palette_name);
    }
    LOG_INFO("%d chests created", created);
    DataTable_Destroy(&objects);
    DataTable_Destroy(&groups);
    DataTable_Destroy(&levels);
    free(allowed);
}

void Population_Destroy(Population **population) {
    if (*population == NULL) {
        return;
    }
    for (size_t i = 0; i < (*population)->count; i++) {
        Walker_Stop(&(*population)->entities[i].walker);
        Entity *entity = &(*population)->entities[i];
        Character_Destroy(&entity->character);
        Character_Destroy(&entity->opening);
        Character_Destroy(&entity->open);
    }
    free((*population)->entities);
    free(*population);
    *population = NULL;
}

// Goes on with other images of the same thing
static void Population__ReplaceImages(Entity *entity, Character **images) {
    Character_Destroy(&entity->character);
    entity->character = *images;
    *images           = NULL;
}

static void Population__ChooseTarget(Population *population, Entity *entity, const PathGrid *grid) {
    PathPoint target = entity->home;
    if (entity->source->path_length > 0) {
        const uint32_t index = Population__Random(population, entity->source->path_length);
        target               = (PathPoint){entity->source->path[index].x, entity->source->path[index].y};
    } else {
        target.x += (int)Population__Random(population, (WANDER_RADIUS * 2) + 1) - WANDER_RADIUS;
        target.y += (int)Population__Random(population, (WANDER_RADIUS * 2) + 1) - WANDER_RADIUS;
    }
    // Animals stay where they are instead of looking for a long way around
    if (entity->source->path_length > 0 || !PathFinder_IsBlocked(grid, target.x, target.y)) {
        Walker_GoTo(&entity->walker, grid, target);
    }
    entity->pause = MIN_PAUSE + Population__Random(population, PAUSE_RANGE);
}

void Population_Update(Population *population, uint64_t delta) {
    const PathGrid grid = LevelMap_GetCollision(population->map);
    for (size_t i = 0; i < population->count; i++) {
        Entity *entity = &population->entities[i];
        if (entity->speed > 0) {
            double move_x = 0;
            double move_y = 0;
            if (Walker_Move(&entity->walker, entity->speed * (double)delta / 1000.0, &move_x, &move_y)) {
                Character_LookAt(entity->character, move_x, move_y);
            } else if (entity->pause > delta) {
                entity->pause -= (uint32_t)delta;
            } else {
                Population__ChooseTarget(population, entity, &grid);
            }
            Character_SetMode(entity->character,
                              entity->walker.path != NULL ? CHARACTER_MODE_WALK : CHARACTER_MODE_NEUTRAL);
        }
        Character_Update(entity->character, delta);
        if (entity->open != NULL && Character_IsFinished(entity->character)) {
            Population__ReplaceImages(entity, &entity->open);
        }
    }
}

static void Population__Draw(void *context, int screen_x, int screen_y) {
    const Entity *entity = context;
    if (entity->gone) {
        return;
    }
    Character_Draw(entity->character, screen_x + entity->offset_x, screen_y + entity->offset_y);
}

size_t Population_GetCount(const Population *population) { return population->count; }

static void Population__DrawShadow(void *context, int screen_x, int screen_y) {
    const Entity *entity = context;
    Character_DrawShadow(entity->character, screen_x + entity->offset_x, screen_y + entity->offset_y);
}

void Population_GetMapObjects(Population *population, MapObject *result) {
    for (size_t i = 0; i < population->count; i++) {
        Entity *entity = &population->entities[i];
        result[i]      = (MapObject){entity->walker.x, entity->walker.y, Population__Draw, entity, entity->flat, NULL};
        if (entity->person && !entity->gone) {
            result[i].draw_shadow = Population__DrawShadow;
        }
    }
}

int Population_FindAt(Population *population, int world_x, int world_y, int *name_x, int *name_y) {
    int    result = NOBODY;
    double depth  = 0;
    for (size_t i = 0; i < population->count; i++) {
        const Entity *entity = &population->entities[i];
        double        x;
        double        y;
        LevelMap_SubtileToWorld(entity->walker.x, entity->walker.y, &x, &y);
        // Do not decode images of those far away
        if (entity->name == NULL || fabs(x - world_x) > 200 || fabs(y - world_y) > 200) {
            continue;
        }
        SDL_Rect        bounds  = Character_GetBounds(entity->character);
        const SDL_Point point   = {world_x, world_y};
        bounds.x               += (int)floor(x);
        bounds.y               += (int)floor(y);
        if (SDL_PointInRect(&point, &bounds) && (result == NOBODY || y > depth)) {
            result  = (int)i;
            depth   = y;
            *name_x = bounds.x + (bounds.w / 2);
            *name_y = bounds.y;
        }
    }
    return result;
}

const char *Population_GetName(const Population *population, int index) { return population->entities[index].name; }

bool Population_IsChest(const Population *population, int index) { return population->entities[index].chest; }

void Population_Activate(Population *population, int index) {
    Entity *entity = &population->entities[index];
    if (entity->used) {
        return;
    }
    entity->used = true;
    if (entity->opening != NULL) {
        Population__ReplaceImages(entity, &entity->opening);
        Character_Play(entity->character, CHARACTER_MODE_NEUTRAL);
    } else if (entity->open != NULL) {
        Population__ReplaceImages(entity, &entity->open);
    }
}

void Population_OpenChest(Population *population, int index) {
    population->entities[index].name = NULL; // There is nothing more to do with it
    Population_Activate(population, index);
}

ThingUse Population_GetUse(const Population *population, int index, int *number) {
    *number = population->entities[index].number;
    return population->entities[index].use;
}

int Population_FindUse(const Population *population, ThingUse use) {
    for (int i = 0; i < (int)population->count; i++) {
        if (population->entities[i].use == use) {
            return i;
        }
    }
    return NOBODY;
}

static Entity *Population__AddEntity(Population *population) {
    Entity *entities = realloc(population->entities, (population->count + 1) * sizeof(Entity));
    FAIL_IF_NULL(entities);
    population->entities = entities;
    entities             = &population->entities[population->count++];
    memset(entities, 0, sizeof(*entities));
    return entities;
}

double Population_GetBodyDistance(const Population *population, double x, double y) {
    double result = INFINITY;
    for (size_t i = 0; i < population->count; i++) {
        const Entity *entity = &population->entities[i];
        if (entity->chest && entity->container == CONTAINER_BODY) {
            result = fmin(result, hypot(entity->walker.x - x, entity->walker.y - y));
        }
    }
    return result;
}

void Population_AddPortal(Population *population, PathPoint cell, int level_id, const char *palette_name) {
    DataTable *objects   = Population__LoadTable(TABLE_OBJECTS);
    const int  row       = DataTable_FindRow(objects, "Id", PORTAL_TABLE_ID);
    Character *character = Population__LoadObject(objects, row, OBJECT_MODE_OPENED, palette_name);
    if (character != NULL) {
        Entity *entity    = Population__AddEntity(population);
        entity->name      = "Portal";
        entity->character = character;
        entity->use       = THING_USE_PORTAL;
        entity->number    = level_id;
        entity->light     = true;
        entity->offset_x  = DataTable_GetInt(objects, row, "Xoffset");
        entity->offset_y  = DataTable_GetInt(objects, row, "Yoffset");
        Walker_Place(&entity->walker, cell);
    }
    DataTable_Destroy(&objects);
}

void Population_AddPerson(Population *population, PathPoint cell, const char *token, const char *name,
                          PeopleGroup group, const char *palette_name) {
    DataTable     *monsters  = Population__LoadTable(TABLE_MONSTERS);
    const int      row       = DataTable_FindRowByText(monsters, "Code", token);
    const HeroLook look      = Character_PickLook(token, DataTable_GetString(monsters, row, "BaseW"), 0);
    Character     *character = Character_CreateMonster(token, &look, palette_name);
    if (character != NULL) {
        Entity *entity    = Population__AddEntity(population);
        entity->name      = name;
        entity->person    = true;
        entity->group     = group;
        entity->character = character;
        entity->home      = cell;
        Walker_Place(&entity->walker, cell);
        Character_Update(character, Population__Random(population, 1000));
    }
    DataTable_Destroy(&monsters);
}

void Population_RemoveGroup(Population *population, PeopleGroup group) {
    for (size_t i = 0; i < population->count; i++) {
        Entity *entity = &population->entities[i];
        if (group != PEOPLE_GROUP_NONE && entity->group == group) {
            entity->gone = true;
            entity->name = NULL;
        }
    }
}

void Population_ReturnGroup(Population *population, PeopleGroup group) {
    for (size_t i = 0; i < population->count; i++) {
        Entity *entity = &population->entities[i];
        if (group != PEOPLE_GROUP_NONE && entity->group == group && entity->gone) {
            entity->gone = false;
            entity->name = entity->kind == NULL ? NULL : ((const CharacterKind *)entity->kind)->name;
        }
    }
}

void Population_AddThing(Population *population, PathPoint cell, int table_id, const char *name, ThingUse use,
                         int number, const char *palette_name) {
    DataTable *objects   = Population__LoadTable(TABLE_OBJECTS);
    const int  row       = DataTable_FindRow(objects, "Id", table_id);
    Character *character = Population__LoadObject(objects, row, OBJECT_MODE_NEUTRAL, palette_name);
    if (character != NULL) {
        Entity *entity    = Population__AddEntity(population);
        entity->name      = name;
        entity->character = character;
        entity->open      = Population__LoadObject(objects, row, OBJECT_MODE_OPENED, palette_name);
        entity->use       = use;
        entity->number    = number;
        entity->offset_x  = DataTable_GetInt(objects, row, "Xoffset");
        entity->offset_y  = DataTable_GetInt(objects, row, "Yoffset");
        Walker_Place(&entity->walker, cell);
    }
    DataTable_Destroy(&objects);
}

void Population_AddCain(Population *population, PathPoint cell, const char *palette_name) {
    DataTable  *monsters = Population__LoadTable(TABLE_MONSTERS);
    const char *token =
        DataTable_GetString(monsters, DataTable_FindRowByText(monsters, "namco", "DeckardCain"), "Code");
    const HeroLook look      = Character_PickLook(token, CHARACTER_NO_WEAPON, 0);
    Character     *character = Character_CreateMonster(token, &look, palette_name);
    if (character != NULL) {
        Entity *entity    = Population__AddEntity(population);
        entity->name      = "Deckard Cain";
        entity->person    = true;
        entity->character = character;
        Walker_Place(&entity->walker, cell);
        entity->home = cell;
    }
    DataTable_Destroy(&monsters);
}

int Population_GetLevel(const Population *population) { return population->level; }

bool Population_IsLight(const Population *population, int index) { return population->entities[index].light; }

int Population_FindWaypoint(const Population *population) {
    for (int i = 0; i < (int)population->count; i++) {
        if (population->entities[i].waypoint) {
            return i;
        }
    }
    return NOBODY;
}

void Population_LightWaypoint(Population *population, int index) {
    Entity *entity = &population->entities[index];
    if (entity->open != NULL) {
        Population__ReplaceImages(entity, &entity->open);
    }
}

bool Population_IsStash(const Population *population, int index) { return population->entities[index].stash; }

PathPoint Population_GetSubtile(const Population *population, int index) {
    const Walker *walker = &population->entities[index].walker;
    return (PathPoint){(int)floor(walker->x), (int)floor(walker->y)};
}

void Population_Hold(Population *population, int index, double x, double y) {
    Entity *entity = &population->entities[index];
    Walker_Stop(&entity->walker);
    entity->pause = MIN_PAUSE;
    Character_LookAt(entity->character, x - entity->walker.x, y - entity->walker.y);
}

ContainerKind Population_GetContainer(const Population *population, int index) {
    return population->entities[index].container;
}
