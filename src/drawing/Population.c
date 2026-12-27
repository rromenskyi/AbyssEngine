#include "Population.h"
#include "../common/FileManager.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/Walker.h"
#include "../types/DataTable.h"
#include "Character.h"
#include <math.h>
#include <stdlib.h>

#define MIN_PAUSE      2000 // Milliseconds
#define PAUSE_RANGE    5000
#define STASH_TABLE_ID 267
#define WANDER_RADIUS  4 // Subtiles

typedef struct CharacterKind {
    int         act;
    uint32_t    id;         // In the map
    const char *table_name; // In the monster table
    const char *name;       // Shown to the player, NULL for animals
    bool        wanders;    // Walks around without a path in the map
} CharacterKind;

typedef struct ObjectKind {
    int         act;
    uint32_t    id;       // In the map
    int         table_id; // In the object table
    int         mode;
    bool        flat;
    bool        openable; // Clicking it cycles between neutral and opened
    const char *name;     // Shown to the player, NULL if it cannot be used
} ObjectKind;

// TODO: Read the names from the string tables of the game
static const CharacterKind character_kinds[] = {
    {1, 0,  "Gheed",       "Gheed",        false},
    {1, 1,  "DeckardCain", "Deckard Cain", false},
    {1, 2,  "Akara",       "Akara",        false},
    {1, 3,  "chicken",     NULL,           true },
    {1, 4,  "RogueTown",   "Rogue",        false},
    {1, 5,  "Kashya",      "Kashya",       false},
    {1, 7,  "Warriv",      "Warriv",       false},
    {1, 8,  "Charsi",      "Charsi",       false},
    {1, 13, "Cow",         NULL,           true },
};

enum ObjectMode { OBJECT_MODE_NEUTRAL, OBJECT_MODE_OPERATING, OBJECT_MODE_OPENED };
static const char *object_mode_tokens[] = {"nu", "op", "on"};

static const ObjectKind object_kinds[] = {
    {1, 1,   37,             OBJECT_MODE_OPENED,  false, NULL   }, // Torch
    {1, 2,   39,             OBJECT_MODE_OPENED,  false, NULL   }, // Bonfire
    {1, 3,   35,             OBJECT_MODE_NEUTRAL, false, NULL   }, // Banners
    {1, 4,   36,             OBJECT_MODE_NEUTRAL, false, NULL   }, //
    {1, 52,  119,            OBJECT_MODE_OPENED,  false, NULL   }, // Waypoint
    {1, 102, STASH_TABLE_ID, OBJECT_MODE_NEUTRAL, false, "Stash"}, // Stash
    {1, 6,   8,              OBJECT_MODE_OPENED,  true,  "Chest"}, // Chest
    {1, 7,   9,              OBJECT_MODE_OPENED,  true,  "Chest"}, // Chest
    {1, 8,   10,             OBJECT_MODE_OPENED,  true,  "Chest"}, // Chest
    {1, 9,   11,             OBJECT_MODE_OPENED,  true,  "Chest"}, // Chest
    /* Chests: object IDs and Objects.txt rows must match the MPQ files.
       The table row "Id" in Objects.txt must match object_kinds[].table_id. */
};

typedef struct Entity {
    const void      *kind; // Entities of the same kind share their images
    const char      *name;
    Character       *character;
    Walker           walker;
    PathPoint        home;
    const DS1Object *source;
    double           speed; // Subtiles per second, zero if it never moves
    uint32_t         pause; // Milliseconds until the next walk
    int              offset_x;
    int              offset_y;
    bool             flat;
    bool             stash;
    bool             openable;
    bool             opened;
} Entity;

struct Population {
    const LevelMap *map;
    Entity         *entities;
    size_t          count;
    uint32_t        random;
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
    const int row = kind == NULL ? DATA_TABLE_NOT_FOUND : DataTable_FindRowByText(monsters, "namco", kind->table_name);
    if (row == DATA_TABLE_NOT_FOUND) {
        LOG_DEBUG("Unknown character %u on the map", entity->source->id);
        return false;
    }

    entity->kind      = kind;
    entity->name      = kind->name;
    entity->character = Population__FindImages(population, kind);
    if (entity->character == NULL) {
        entity->character = Character_CreateMonster(DataTable_GetString(monsters, row, "Code"), palette_name);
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

static bool Population__CreateObject(Population *population, Entity *entity, const DataTable *objects, LevelMap *map,
                                     const char *palette_name) {
    const ObjectKind *kind = NULL;
    for (size_t i = 0; i < sizeof(object_kinds) / sizeof(object_kinds[0]); i++) {
        if (object_kinds[i].act == LevelMap_GetAct(map) && object_kinds[i].id == entity->source->id) {
            kind = &object_kinds[i];
        }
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
    entity->openable  = kind->openable;
    entity->opened    = false;
    entity->offset_x  = DataTable_GetInt(objects, row, "Xoffset");
    entity->offset_y  = DataTable_GetInt(objects, row, "Yoffset");
    entity->character = Population__FindImages(population, kind);
    if (entity->character == NULL) {
        const int frames = Population__GetModeInt(objects, row, "FrameCnt", kind->mode);
        const int speed  = Population__GetModeInt(objects, row, "FrameDelta", kind->mode);
        entity->character =
            Character_CreateObject(DataTable_GetString(objects, row, "Token"), object_mode_tokens[kind->mode],
                                   (uint32_t)SDL_max(frames, 0), (uint32_t)SDL_max(speed, 0), palette_name);
    }
    if (entity->character == NULL) {
        return false;
    }
    if (Population__GetModeInt(objects, row, "HasCollision", kind->mode) != 0) {
        const int width  = SDL_clamp(DataTable_GetInt(objects, row, "SizeX"), 0, 32);
        const int height = SDL_clamp(DataTable_GetInt(objects, row, "SizeY"), 0, 32);
        LevelMap_Block(map, entity->home.x - (width / 2), entity->home.y - (height / 2), width, height);
    }
    return true;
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

void Population_Destroy(Population **population) {
    if (*population == NULL) {
        return;
    }
    for (size_t i = 0; i < (*population)->count; i++) {
        Walker_Stop(&(*population)->entities[i].walker);
        Character_Destroy(&(*population)->entities[i].character);
    }
    free((*population)->entities);
    free(*population);
    *population = NULL;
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
    }
}

static void Population__Draw(void *context, int screen_x, int screen_y) {
    const Entity *entity = context;
    Character_Draw(entity->character, screen_x + entity->offset_x, screen_y + entity->offset_y);
}

size_t Population_GetCount(const Population *population) { return population->count; }

void Population_GetMapObjects(Population *population, MapObject *result) {
    for (size_t i = 0; i < population->count; i++) {
        Entity *entity = &population->entities[i];
        result[i]      = (MapObject){entity->walker.x, entity->walker.y, Population__Draw, entity, entity->flat};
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

bool Population_IsOpenable(const Population *population, int index) { return population->entities[index].openable; }

bool Population_IsOpened(const Population *population, int index) { return population->entities[index].opened; }

void Population_Open(Population *population, int index) { population->entities[index].opened = true; }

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
