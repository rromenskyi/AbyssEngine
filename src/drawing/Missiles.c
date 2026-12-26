#include "Missiles.h"
#include "../audio/GameSound.h"
#include "../common/AbyssConfiguration.h"
#include "../common/FileManager.h"
#include "../common/Flight.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../types/DCC.h"
#include "../types/Palette.h"
#include "../util/Blur.h"
#include "Population.h"
#include <math.h>
#include <stdlib.h>

#define MAX_MISSILES     64
#define DIRECTIONS       32
#define TICKS_PER_SECOND 25
#define STEP             0.25 // Subtiles between two checks for a hit
#define HIT_RADIUS       1.2
#define MAX_SOUNDS       6
#define PI               3.14159265358979323846

typedef struct Image {
    bool         loaded;
    SDL_Texture *texture; // NULL if there is none
    SDL_Rect     bounds;  // Relative to the place on the ground below
} Image;

typedef struct KindInfo {
    uint8_t  *data; // NULL if there is nothing to show
    size_t    size;
    double    speed; // Subtiles per second
    double    range;
    Image     images[DIRECTIONS]; // By direction in the file, decoded on first use
    GameSound sounds[MAX_SOUNDS]; // Of the shot
    int       sound_count;
} KindInfo;

typedef struct Missile {
    Missiles   *owner;
    MissileKind kind;
    Flight      flight;
    Fighter     shooter;
    int         missed; // The monster it is flying past, or NOBODY
} Missile;

struct Missiles {
    const Palette *palette;
    KindInfo       kinds[MISSILE_KIND_COUNT];
    GameSound      impacts[MAX_SOUNDS];
    Missile        missiles[MAX_MISSILES];
    size_t         count;
    uint32_t       random;
};

static const struct {
    const char *name; // In the table of missiles
    const char *sound;
    int         sound_count;
} kind_infos[MISSILE_KIND_COUNT] = {
    [MISSILE_ARROW] = {"Arrow", "ESOUND_WEAPON_BOW_%d",  5},
      [MISSILE_BOLT] = {"Bolt",  "ESOUND_WEAPON_XBOW_%d", 4}
};

static void Missiles__LoadSounds(GameSound *sounds, const DataTable *table, const char *format, int count) {
    for (int i = 0; i < count; i++) {
        char handle[48];
        snprintf(handle, sizeof(handle), format, i + 1);
        sounds[i] = GameSound_Find(table, handle);
    }
}

Missiles *Missiles_Create(const char *palette_name) {
    Missiles *result = calloc(1, sizeof(Missiles));
    FAIL_IF_NULL(result);
    result->palette = Palette_Get(palette_name);

    size_t     size;
    uint8_t   *data  = FileManager_ReadFile(TABLE_MISSILES, &size);
    DataTable *table = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(table);
    free(data);
    DataTable *sounds = GameSound_LoadTable();
    for (int i = 0; i < MISSILE_KIND_COUNT; i++) {
        KindInfo *kind = &result->kinds[i];
        const int row  = DataTable_FindRowByText(table, "Missile", kind_infos[i].name);
        char      path[128];
        kind->speed = SDL_max(DataTable_GetInt(table, row, "Vel"), 1);
        kind->range = kind->speed * SDL_max(DataTable_GetInt(table, row, "Range"), 1) / TICKS_PER_SECOND;
        snprintf(path, sizeof(path), MISSILE_IMAGE_PATH, DataTable_GetString(table, row, "CelFile"));
        if (FileManager_FileExists(path)) {
            kind->data = FileManager_ReadFile(path, &kind->size);
        } else {
            LOG_WARN("No image '%s' for a missile", path);
        }
        kind->sound_count = kind_infos[i].sound_count;
        Missiles__LoadSounds(kind->sounds, sounds, kind_infos[i].sound, kind->sound_count);
    }
    Missiles__LoadSounds(result->impacts, sounds, "ESOUND_IMPACT_ARROW_%d", MAX_SOUNDS);
    DataTable_Destroy(&sounds);
    DataTable_Destroy(&table);
    return result;
}

void Missiles_Destroy(Missiles **missiles) {
    if (*missiles == NULL) {
        return;
    }
    for (int i = 0; i < MISSILE_KIND_COUNT; i++) {
        KindInfo *kind = &(*missiles)->kinds[i];
        for (int direction = 0; direction < DIRECTIONS; direction++) {
            if (kind->images[direction].texture != NULL) {
                SDL_DestroyTexture(kind->images[direction].texture);
            }
        }
        free(kind->data);
    }
    free(*missiles);
    *missiles = NULL;
}

void Missiles_Clear(Missiles *missiles) { missiles->count = 0; }

void Missiles_Shoot(Missiles *missiles, MissileKind kind, const Fighter *shooter, double x, double y,
                    double direction_x, double direction_y) {
    if (missiles->count >= MAX_MISSILES) {
        return;
    }
    const KindInfo *info = &missiles->kinds[kind];
    missiles->missiles[missiles->count++] =
        (Missile){missiles, kind, Flight_Start(x, y, direction_x, direction_y, info->range), *shooter, NOBODY};
    GameSound_Play(&info->sounds[Combat_Random(&missiles->random, (uint32_t)info->sound_count)]);
}

// Returns false when the missile is gone
static bool Missiles__UpdateOne(Missile *missile, uint64_t delta, const PathGrid *cover, Monsters *monsters,
                                MissileKillCallback on_kill, void *context) {
    Missiles *missiles = missile->owner;
    double    distance = missiles->kinds[missile->kind].speed * (double)delta / 1000.0;
    for (; distance > 0; distance -= STEP) {
        if (!Flight_Move(&missile->flight, cover, SDL_min(distance, STEP))) {
            return false;
        }
        const int monster = Monsters_FindNear(monsters, missile->flight.x, missile->flight.y, HIT_RADIUS);
        if (monster == NOBODY || monster == missile->missed) {
            continue;
        }
        const double life = Monsters_GetLife(monsters, monster);
        const bool   died = Monsters_Strike(monsters, monster, &missile->shooter);
        if (!died && Monsters_GetLife(monsters, monster) >= life) {
            missile->missed = monster; // Try only once
            continue;
        }
        GameSound_Play(&missiles->impacts[Combat_Random(&missiles->random, MAX_SOUNDS)]);
        if (died) {
            on_kill(context, monster);
        }
        return false;
    }
    return true;
}

void Missiles_Update(Missiles *missiles, uint64_t delta, const LevelMap *map, Monsters *monsters,
                     MissileKillCallback on_kill, void *context) {
    const PathGrid cover = LevelMap_GetCover(map);
    size_t         kept  = 0;
    for (size_t i = 0; i < missiles->count; i++) {
        if (Missiles__UpdateOne(&missiles->missiles[i], delta, &cover, monsters, on_kill, context)) {
            missiles->missiles[kept++] = missiles->missiles[i];
        }
    }
    missiles->count = kept;
}

static void Missiles__LoadImage(Image *image, const KindInfo *kind, uint32_t direction, const Palette *palette) {
    image->loaded      = true;
    DCCDirection *file = kind->data == NULL ? NULL : DCC_DecodeDirection(kind->data, kind->size, direction);
    if (file == NULL) {
        return;
    }
    const DCCFrame *frame = &file->frames[0];
    const size_t    count = (size_t)frame->width * (size_t)frame->height;
    if (file->frame_count > 0 && count > 0) {
        uint32_t *pixels = calloc(count, sizeof(uint32_t));
        FAIL_IF_NULL(pixels);
        for (size_t i = 0; i < count; i++) {
            pixels[i] = frame->pixels[i] == 0 ? 0 : palette->entries[frame->pixels[i]];
        }
        Blur_Apply(pixels, frame->width, frame->height, AbyssConfiguration_GetTextureBlur(), true);
        image->bounds  = (SDL_Rect){frame->left, frame->top, frame->width, frame->height};
        image->texture = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC,
                                           frame->width, frame->height);
        if (image->texture == NULL) {
            LOG_ERROR("Could not create a missile texture: %s", SDL_GetError());
        } else {
            SDL_UpdateTexture(image->texture, NULL, pixels, frame->width * (int)sizeof(uint32_t));
            SDL_SetTextureBlendMode(image->texture, SDL_BLENDMODE_BLEND);
        }
        free(pixels);
    }
    DCC_DestroyDirection(&file);
}

static void Missiles__Draw(void *context, int screen_x, int screen_y) {
    // Directions in the files, clockwise on the screen and starting with the one that faces the viewer
    static const uint8_t directions[DIRECTIONS] = {4, 16, 8,  17, 0, 18, 9,  19, 5, 20, 10, 21, 1, 22, 11, 23,
                                                   6, 24, 12, 25, 2, 26, 13, 27, 7, 28, 14, 29, 3, 30, 15, 31};
    const Missile       *missile                = context;
    KindInfo            *kind                   = &missile->owner->kinds[missile->kind];
    // The viewer is where both map coordinates grow
    const double   facing    = atan2(missile->flight.direction_y, missile->flight.direction_x) - (PI / 4);
    const int      index     = ((int)lround(facing / (2 * PI / DIRECTIONS)) + (DIRECTIONS * 2)) % DIRECTIONS;
    const uint32_t direction = directions[index];
    Image         *image     = &kind->images[direction];
    if (!image->loaded) {
        Missiles__LoadImage(image, kind, direction, missile->owner->palette);
    }
    if (image->texture != NULL) {
        const SDL_Rect dest = {screen_x + image->bounds.x, screen_y + image->bounds.y, image->bounds.w,
                               image->bounds.h};
        SDL_RenderCopy(sdl_renderer, image->texture, NULL, &dest);
    }
}

size_t Missiles_GetCount(const Missiles *missiles) { return missiles->count; }

void Missiles_GetMapObjects(Missiles *missiles, MapObject *result) {
    for (size_t i = 0; i < missiles->count; i++) {
        Missile *missile = &missiles->missiles[i];
        result[i]        = (MapObject){missile->flight.x, missile->flight.y, Missiles__Draw, missile, false};
    }
}
