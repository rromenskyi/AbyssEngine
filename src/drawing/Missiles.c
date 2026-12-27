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
#include <string.h>

#define MAX_MISSILES     256
#define MAX_FRAMES       64
#define DIRECTIONS       32
#define TICKS_PER_SECOND 25
#define NORMAL_SPEED     16   // Of an animation, one frame per tick
#define STEP             0.25 // Subtiles between two checks for a hit
#define HIT_RADIUS       1.2
#define MAX_SOUNDS       6
#define MAX_STRUCK       16
#define TRAIL_TIME       120  // Milliseconds between two parts of a trail
#define REPEAT_TIME      1000 // Until something that stays with a monster hits it again
#define THROW_SOUND      "ESOUND_WEAPON_THROW_%d"
#define THROW_SOUNDS     3
#define PI               3.14159265358979323846

typedef struct Image {
    SDL_Texture *texture; // NULL if there is none
    SDL_Rect     bounds;  // Relative to the place on the ground below
} Image;

typedef struct KindInfo {
    int       number; // In the table
    uint8_t  *data;   // NULL if there is nothing to show
    size_t    size;
    double    speed; // Subtiles per second
    double    time;  // Milliseconds until it is gone
    int       direction_count;
    int       frame_count;
    double    frame_time; // Milliseconds
    bool      loops;
    int       loop_start;
    int       loop_end; // The last frame of the loop
    bool      glows;
    bool      stops;              // At the first monster
    Image    *images[DIRECTIONS]; // All frames by direction in the file, decoded on first use
    GameSound sounds[MAX_SOUNDS]; // Of the shot
    int       sound_count;
} KindInfo;

typedef struct Missile {
    Missiles   *owner;
    MissileKind kind;
    Flight      flight;
    double      age;    // Milliseconds
    unsigned    volley; // Shared by those that were shot together
    bool        harmless;
    int         hero_damage; // Zero unless it flies at the hero
    Hit         hit;
    int         struck[MAX_STRUCK]; // The monsters it already met
    int         struck_count;
    double      repeat_time;
    double      trail_time;
} Missile;

struct Missiles {
    const Palette *palette;
    KindInfo       kinds[MISSILE_KIND_COUNT];
    GameSound      impacts[MAX_SOUNDS];
    Missile        missiles[MAX_MISSILES];
    size_t         count;
    unsigned       volley;
    uint32_t       random;
    int            slow; // What is left of the speed of the missiles of monsters, in percent, or zero
    uint64_t       slow_time;
};

// What the table of the game does not tell
static const struct {
    const char *name; // In the table of missiles
    const char *sound;
    int         sound_count;
    MissileKind explosion; // NO_MISSILE if there is none
    double      radius;    // Of the explosion, which hits everybody around
    MissileKind trail;
    bool        repeats; // Hits the same monster again after some time
} kind_infos[MISSILE_KIND_COUNT] = {
    [MISSILE_ARROW]       = {"Arrow",                 "ESOUND_WEAPON_BOW_%d",             5,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_BOLT]        = {"Bolt",                  "ESOUND_WEAPON_XBOW_%d",            4,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_MAGIC_ARROW] = {"MagicArrow",            "ESOUND_AMAZON_MAGICARROW_%d",      3,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_FIRE_ARROW] = {"FireArrow",             "ESOUND_AMAZON_FIREARROW_%d",       3,            MISSILE_FIRE_EXPLOSION,   0, NO_MISSILE,          false},
    [MISSILE_COLD_ARROW] = {"ColdArrow",             "ESOUND_AMAZON_COLDARROW_%d",       3,            MISSILE_ICE_EXPLOSION,    0, NO_MISSILE,          false},
    [MISSILE_ICE_ARROW]  = {"IceArrow",              "ESOUND_AMAZON_COLDARROW_%d",       3,            MISSILE_ICE_EXPLOSION,    0, NO_MISSILE,          false},
    [MISSILE_EXPLODING_ARROW] = {"ExplodingArrow",        "ESOUND_AMAZON_FIREARROW_%d",       3,            MISSILE_BIG_EXPLOSION,    3,
                             NO_MISSILE,                                                                                                                  false},
    [MISSILE_FIRE_BOLT] = {"FireBolt",              "ESOUND_SORCERESS_FIREBOLT_%d",     3,            MISSILE_FIRE_EXPLOSION,   0, NO_MISSILE,          false},
    [MISSILE_FIRE_BALL] = {"FireBall",              "ESOUND_SORCERESS_FIREBALL_%d",     3,            MISSILE_BIG_EXPLOSION,    3, NO_MISSILE,          false},
    [MISSILE_CHARGED_BOLT] = {"ChargedBolt",           "ESOUND_SORCERESS_CHARGEDBOLT_%d",  1,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_ICE_BOLT]     = {"IceBolt",               "ESOUND_SORCERESS_ICEBOLT_%d",      3,            MISSILE_ICE_EXPLOSION,    0, NO_MISSILE,          false},
    [MISSILE_ICE_BLAST] = {"IceBlast",              "ESOUND_SORCERESS_ICEBOLT_%d",      3,            MISSILE_ICE_EXPLOSION,    0, NO_MISSILE,          false},
    [MISSILE_GLACIAL_SPIKE] = {"GlacialSpike",          "ESOUND_SORCERESS_GLACIALSPIKE_%d", 3,            MISSILE_FREEZE_EXPLOSION, 4,
                             NO_MISSILE,                                                                                                                  false},
    [MISSILE_TEETH]      = {"Teeth",                 "ESOUND_NECROMANCER_TEETH_%d",      3,            MISSILE_TEETH_EXPLOSION,  0, NO_MISSILE,          false},
    [MISSILE_BONE_SPEAR] = {"BoneSpear",             "ESOUND_NECROMANCER_BONESPEAR_%d",  3,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_HOLY_BOLT]  = {"HolyBolt",              "ESOUND_PALADIN_HOLYBOLT_%d",       3,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_FIRESTORM]  = {"FireStormMaker",        NULL,                               0,            NO_MISSILE,               0, MISSILE_GROUND_FIRE, false},
    [MISSILE_MOLTEN_BOULDER] = {"Moltenboulder",         "ESOUND_DRUID_BOULDEREREMERGE",     1,            MISSILE_BIG_EXPLOSION,    3,
                             MISSILE_GROUND_FIRE,                                                                                                         false},
    [MISSILE_ARCTIC_BLAST]   = {"ArcticBlast1",          NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_TWISTER]        = {"Twister",               "ESOUND_DRUID_TWISTER",             1,            NO_MISSILE,               0, NO_MISSILE,          true },
    [MISSILE_TORNADO]        = {"Tornado",               "ESOUND_DRUID_TORNADO",             1,            NO_MISSILE,               0, NO_MISSILE,          true },
    [MISSILE_FIRE_BOMB]      = {"Bomb in Air",           NULL,                               0,            MISSILE_BOMB_EXPLOSION,   2, NO_MISSILE,          false},
    [MISSILE_JAVELIN]        = {"Javelin",               THROW_SOUND,                        THROW_SOUNDS, NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_GLAIVE]         = {"Glaive",                THROW_SOUND,                        THROW_SOUNDS, NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_THROWN_AXE]     = {"ThrowAxe",              THROW_SOUND,                        THROW_SOUNDS, NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_THROWN_KNIFE]   = {"ThrowKnife",            THROW_SOUND,                        THROW_SOUNDS, NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_OIL_POTION]     = {"OilPotion",             THROW_SOUND,                        THROW_SOUNDS, MISSILE_POTION_EXPLOSION, 2, NO_MISSILE,          false},
    [MISSILE_EXPLOSIVE_POTION] = {"ExplosivePotion",       THROW_SOUND,                        THROW_SOUNDS, MISSILE_POTION_EXPLOSION, 3, NO_MISSILE,
                             false                                                                                                                             },
    [MISSILE_FULMINATING_POTION] = {"FulminatingPotion",     THROW_SOUND,                        THROW_SOUNDS, MISSILE_POTION_EXPLOSION, 3,
                             NO_MISSILE,                                                                                                                  false},
    [MISSILE_RANCID_POTION]  = {"RancidGasPotion",       THROW_SOUND,                        THROW_SOUNDS, MISSILE_GAS_CLOUD,        3, NO_MISSILE,          false},
    [MISSILE_CHOKING_POTION] = {"ChokingGasPotion",      THROW_SOUND,                        THROW_SOUNDS, MISSILE_GAS_CLOUD,        3, NO_MISSILE,          false},
    [MISSILE_STRANGLING_POTION] = {"StranglingGasPotion",   THROW_SOUND,                        THROW_SOUNDS, MISSILE_GAS_CLOUD,        3, NO_MISSILE,
                             false                                                                                                                             },
    [MISSILE_ROGUE_ARROW]       = {"CRArrow1",              "ESOUND_WEAPON_BOW_%d",             5,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_SKELETON_ARROW]    = {"SKBowArrow1",           "ESOUND_WEAPON_BOW_%d",             5,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_QUILL]             = {"Spike1",                NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_POTION_EXPLOSION]  = {"ExplosivePotionExp",    "ESOUND_EXPLOSION_MEDIUM_%d",       3,            NO_MISSILE,               0, NO_MISSILE,
                             false                                                                                                                             },
    [MISSILE_GAS_CLOUD]         = {"RancidGasCloud",        NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_NOVA]              = {"Nova",                  NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_FROST_NOVA]        = {"FrostNova",             NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_GROUND_FIRE]       = {"FireStorm",             NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_FIRE_EXPLOSION]    = {"FireExplode",           "ESOUND_EXPLOSION_SMALL_%d",        3,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_BIG_EXPLOSION]     = {"ExplodingArrowExplode", "ESOUND_EXPLOSION_MEDIUM_%d",       3,            NO_MISSILE,               0, NO_MISSILE,
                             false                                                                                                                             },
    [MISSILE_BOMB_EXPLOSION]    = {"Bomb Explosion",        "ESOUND_EXPLOSION_SMALL_%d",        3,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_ICE_EXPLOSION]     = {"IceExplode",            NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_FREEZE_EXPLOSION]  = {"FreezingArrowExplode1", NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_TEETH_EXPLOSION]   = {"TeethExplode",          NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
    [MISSILE_CORPSE_EXPLOSION]  = {"CorpseExplosion",       "ESOUND_NECROMANCER_CORPSEEXP_%d",  6,            NO_MISSILE,               0, NO_MISSILE,
                             false                                                                                                                             },
    [MISSILE_SHAMAN_FIRE] = {"ShaFire1",              "ESOUND_MONSTER_FIREBALL",          1,            MISSILE_SHAMAN_EXPLOSION, 0, NO_MISSILE,          false},
    [MISSILE_SHAMAN_EXPLOSION] = {"ShamanExp",             NULL,                               0,            NO_MISSILE,               0, NO_MISSILE,          false},
};

static void Missiles__LoadSounds(GameSound *sounds, const DataTable *table, const char *format, int count) {
    for (int i = 0; i < count; i++) {
        char handle[48];
        snprintf(handle, sizeof(handle), format, i + 1); // Formats without a number are fine, too
        sounds[i] = GameSound_Find(table, handle);
    }
}

static void Missiles__LoadKind(KindInfo *kind, const DataTable *table, int row) {
    char path[128];
    kind->number          = DataTable_GetInt(table, row, "Id");
    kind->speed           = SDL_max(DataTable_GetInt(table, row, "Vel"), 0);
    kind->time            = SDL_max(DataTable_GetInt(table, row, "Range"), 1) * 1000.0 / TICKS_PER_SECOND;
    kind->direction_count = SDL_clamp(DataTable_GetInt(table, row, "NumDirections"), 1, DIRECTIONS);
    kind->frame_count     = SDL_clamp(DataTable_GetInt(table, row, "AnimLen"), 1, MAX_FRAMES);
    kind->frame_time =
        1000.0 * NORMAL_SPEED / (TICKS_PER_SECOND * SDL_max(DataTable_GetInt(table, row, "AnimSpeed"), 1));
    const bool part  = DataTable_GetInt(table, row, "SubLoop") != 0;
    kind->loops      = part || DataTable_GetInt(table, row, "LoopAnim") != 0;
    kind->loop_start = part ? SDL_clamp(DataTable_GetInt(table, row, "SubStart"), 0, kind->frame_count - 1) : 0;
    kind->loop_end = part ? SDL_clamp(DataTable_GetInt(table, row, "SubStop"), kind->loop_start, kind->frame_count - 1)
                          : kind->frame_count - 1;
    kind->glows    = DataTable_GetInt(table, row, "Trans") != 0;
    kind->stops    = DataTable_GetInt(table, row, "CollideKill") != 0;
    snprintf(path, sizeof(path), MISSILE_IMAGE_PATH, DataTable_GetString(table, row, "CelFile"));
    for (char *ch = path; *ch != '\0'; ch++) {
        *ch = *ch == '\\' ? '/' : *ch;
    }
    if (FileManager_FileExists(path)) {
        kind->data = FileManager_ReadFile(path, &kind->size);
    } else {
        LOG_WARN("No image '%s' for a missile", path);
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
        const int row = DataTable_FindRowByText(table, "Missile", kind_infos[i].name);
        if (row == DATA_TABLE_NOT_FOUND) {
            LOG_WARN("Unknown missile '%s'", kind_infos[i].name);
        }
        Missiles__LoadKind(&result->kinds[i], table, row);
        result->kinds[i].sound_count = kind_infos[i].sound_count;
        Missiles__LoadSounds(result->kinds[i].sounds, sounds, kind_infos[i].sound, kind_infos[i].sound_count);
    }
    result->kinds[MISSILE_FIRE_BOMB].stops = true; // It lies on the ground first in the original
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
            for (int frame = 0; kind->images[direction] != NULL && frame < kind->frame_count; frame++) {
                if (kind->images[direction][frame].texture != NULL) {
                    SDL_DestroyTexture(kind->images[direction][frame].texture);
                }
            }
            free(kind->images[direction]);
        }
        free(kind->data);
    }
    free(*missiles);
    *missiles = NULL;
}

void Missiles_Clear(Missiles *missiles) { missiles->count = 0; }

static void Missiles__PlayShot(Missiles *missiles, MissileKind kind) {
    const KindInfo *info = &missiles->kinds[kind];
    if (info->sound_count > 0) {
        GameSound_Play(&info->sounds[Combat_Random(&missiles->random, (uint32_t)info->sound_count)]);
    }
}

void Missiles_Shoot(Missiles *missiles, MissileKind kind, int count, double spread, const Hit *hit, double x, double y,
                    double direction_x, double direction_y) {
    const KindInfo *info  = &missiles->kinds[kind];
    const double    angle = atan2(direction_y, direction_x) - (spread * (count - 1) / 2);
    missiles->volley++;
    for (int i = 0; i < count && missiles->count < MAX_MISSILES; i++) {
        const double range   = info->speed * info->time / 1000.0;
        Missile     *missile = &missiles->missiles[missiles->count++];
        memset(missile, 0, sizeof(*missile));
        missile->owner    = missiles;
        missile->kind     = kind;
        missile->flight   = Flight_Start(x, y, cos(angle + (spread * i)), sin(angle + (spread * i)), range);
        missile->volley   = missiles->volley;
        missile->harmless = hit == NULL;
        if (hit != NULL) {
            missile->hit = *hit;
        }
    }
    Missiles__PlayShot(missiles, kind);
}

void Missiles_Slow(Missiles *missiles, int percent, int milliseconds) {
    missiles->slow      = percent;
    missiles->slow_time = (uint64_t)milliseconds;
}

void Missiles_Throw(Missiles *missiles, int number, bool grenade, const Hit *hit, double x, double y,
                    double direction_x, double direction_y) {
    MissileKind kind = MISSILE_JAVELIN; // The others look alike
    for (int i = MISSILE_JAVELIN; i <= MISSILE_STRANGLING_POTION; i++) {
        kind = missiles->kinds[i].number == number ? (MissileKind)i : kind;
    }
    const size_t index = missiles->count;
    Missiles_Shoot(missiles, kind, 1, 0, hit, x, y, direction_x, direction_y);
    if (grenade && missiles->count > index) {
        Flight *flight = &missiles->missiles[index].flight;
        flight->left   = SDL_min(flight->left, hypot(direction_x, direction_y));
    }
}

void Missiles_ShootAtHero(Missiles *missiles, const MonsterShot *shot) {
    const size_t index = missiles->count;
    MissileKind  kind  = shot->missile == 0 ? MISSILE_SHAMAN_FIRE : MISSILE_ROGUE_ARROW; // The others look alike
    for (int i = MISSILE_ROGUE_ARROW; shot->missile != 0 && i <= MISSILE_QUILL; i++) {
        kind = missiles->kinds[i].number == shot->missile ? (MissileKind)i : kind;
    }
    Missiles_Shoot(missiles, kind, 1, 0, NULL, shot->x, shot->y, shot->direction_x, shot->direction_y);
    if (missiles->count > index) {
        missiles->missiles[index].hero_damage = shot->damage;
    }
}

// It meets the hero or an ally
static void Missiles__Land(Missiles *missiles, size_t index) {
    const Missile missile     = missiles->missiles[index];
    missiles->missiles[index] = missiles->missiles[--missiles->count];
    if (missile.kind == MISSILE_SHAMAN_FIRE) {
        Missiles_Shoot(missiles, MISSILE_SHAMAN_EXPLOSION, 1, 0, NULL, missile.flight.x, missile.flight.y, 1, 0);
    } else {
        GameSound_Play(&missiles->impacts[Combat_Random(&missiles->random, MAX_SOUNDS)]);
    }
}

int Missiles_HitHero(Missiles *missiles, double x, double y, int *fire) {
    int result = 0;
    *fire      = 0;
    for (size_t i = 0; i < missiles->count;) {
        const Missile *missile = &missiles->missiles[i];
        if (missile->hero_damage == 0 || hypot(missile->flight.x - x, missile->flight.y - y) > HIT_RADIUS) {
            i++;
            continue;
        }
        *(missile->kind == MISSILE_SHAMAN_FIRE ? fire : &result) += missile->hero_damage;
        Missiles__Land(missiles, i);
    }
    return result;
}

static void Missiles__HitAllies(Missiles *missiles, Monsters *monsters) {
    for (size_t i = 0; i < missiles->count;) {
        const Missile *missile = &missiles->missiles[i];
        if (missile->hero_damage > 0 &&
            Monsters_HurtAllyAt(monsters, missile->flight.x, missile->flight.y, HIT_RADIUS, missile->hero_damage)) {
            Missiles__Land(missiles, i);
        } else {
            i++;
        }
    }
}

static bool Missiles__WasStruck(const Missile *missile, int monster) {
    for (int i = 0; i < SDL_min(missile->struck_count, MAX_STRUCK); i++) {
        if (missile->struck[i] == monster) {
            return true;
        }
    }
    return false;
}

// Neither this missile nor those shot together with it try again
static void Missiles__MarkStruck(Missiles *missiles, unsigned volley, int monster) {
    for (size_t i = 0; i < missiles->count; i++) {
        Missile *missile = &missiles->missiles[i];
        if (missile->volley == volley) {
            missile->struck[missile->struck_count % MAX_STRUCK] = monster;
            missile->struck_count++;
        }
    }
}

static int Missiles__FindTarget(const Missile *missile, const Monsters *monsters) {
    for (int i = 0; i < (int)Monsters_GetCount(monsters); i++) {
        double x;
        double y;
        Monsters_GetPosition(monsters, i, &x, &y);
        if (hypot(x - missile->flight.x, y - missile->flight.y) <= HIT_RADIUS && Monsters_IsAlive(monsters, i) &&
            !Missiles__WasStruck(missile, i)) {
            return i;
        }
    }
    return NOBODY;
}

static void Missiles__Explode(const Missile *missile, int target, Monsters *monsters, MonsterKillCallback on_kill,
                              void *context) {
    const MissileKind explosion = kind_infos[missile->kind].explosion;
    const double      radius    = kind_infos[missile->kind].radius;
    const double      x         = missile->flight.x;
    const double      y         = missile->flight.y;
    if (explosion != NO_MISSILE) {
        Missiles_Shoot(missile->owner, explosion, 1, 0, NULL, x, y, 1, 0);
    }
    if (radius > 0) {
        Hit hit    = missile->hit; // Only the fire of an arrow reaches the others
        hit.weapon = false;
        Monsters_HitAll(monsters, (Circle){x, y, radius}, target, &hit, on_kill, context);
    }
}

// Returns false when the missile is gone
static bool Missiles__UpdateOne(Missile *missile, uint64_t delta, const PathGrid *cover, Monsters *monsters,
                                MonsterKillCallback on_kill, void *context) {
    Missiles       *missiles  = missile->owner;
    const KindInfo *info      = &missiles->kinds[missile->kind];
    double          distance  = info->speed * (double)delta / 1000.0;
    missile->age             += (double)delta;
    if (missile->age >= info->time) {
        return false;
    }
    missile->repeat_time += (double)delta;
    if (kind_infos[missile->kind].repeats && missile->repeat_time >= REPEAT_TIME) {
        missile->repeat_time  = 0;
        missile->struck_count = 0;
    }
    missile->trail_time += (double)delta;
    if (kind_infos[missile->kind].trail != NO_MISSILE && missile->trail_time >= TRAIL_TIME) {
        missile->trail_time = 0;
        Missiles_Shoot(missiles, kind_infos[missile->kind].trail, 1, 0, NULL, missile->flight.x, missile->flight.y, 1,
                       0);
    }
    for (; distance > 0; distance -= STEP) {
        if (!Flight_Move(&missile->flight, cover, SDL_min(distance, STEP))) {
            if (!missile->harmless) {
                Missiles__Explode(missile, NOBODY, monsters, on_kill, context);
            }
            return false;
        }
        const int monster = missile->harmless ? NOBODY : Missiles__FindTarget(missile, monsters);
        if (monster == NOBODY) {
            continue;
        }
        Missiles__MarkStruck(missiles, missile->volley, monster);
        if (Monsters_Hit(monsters, monster, &missile->hit) <= 0) {
            continue;
        }
        if (missile->hit.weapon) {
            GameSound_Play(&missiles->impacts[Combat_Random(&missiles->random, MAX_SOUNDS)]);
        }
        if (!Monsters_IsAlive(monsters, monster)) {
            on_kill(context, monster);
        }
        if (info->stops && Combat_Random(&missiles->random, 100) >= (uint32_t)SDL_max(missile->hit.pierce, 0)) {
            Missiles__Explode(missile, monster, monsters, on_kill, context);
            return false;
        }
    }
    return true;
}

void Missiles_Update(Missiles *missiles, uint64_t delta, const LevelMap *map, Monsters *monsters,
                     MonsterKillCallback on_kill, void *context) {
    const PathGrid cover  = LevelMap_GetCover(map);
    missiles->slow_time  -= SDL_min(missiles->slow_time, delta);
    // Explosions are added at the end while this goes on
    for (size_t i = 0; i < missiles->count;) {
        const bool slow = missiles->slow_time > 0 && missiles->missiles[i].hero_damage > 0;
        if (Missiles__UpdateOne(&missiles->missiles[i],
                                slow ? SDL_max(delta * (uint64_t)missiles->slow / 100, 1) : delta, &cover, monsters,
                                on_kill, context)) {
            i++;
        } else {
            missiles->missiles[i] = missiles->missiles[--missiles->count];
        }
    }
    Missiles__HitAllies(missiles, monsters);
}

static void Missiles__LoadImage(Image *image, const DCCFrame *frame, bool glows, const Palette *palette) {
    const size_t count = (size_t)frame->width * (size_t)frame->height;
    if (count == 0) {
        return;
    }
    uint32_t *pixels = calloc(count, sizeof(uint32_t));
    FAIL_IF_NULL(pixels);
    for (size_t i = 0; i < count; i++) {
        pixels[i] = frame->pixels[i] == 0 ? 0 : palette->entries[frame->pixels[i]];
    }
    Blur_Apply(pixels, frame->width, frame->height, AbyssConfiguration_GetTextureBlur(), true);
    image->bounds  = (SDL_Rect){frame->left, frame->top, frame->width, frame->height};
    image->texture = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, frame->width,
                                       frame->height);
    if (image->texture == NULL) {
        LOG_ERROR("Could not create a missile texture: %s", SDL_GetError());
    } else {
        SDL_UpdateTexture(image->texture, NULL, pixels, frame->width * (int)sizeof(uint32_t));
        SDL_SetTextureBlendMode(image->texture, glows ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_BLEND);
    }
    free(pixels);
}

static Image *Missiles__LoadImages(const KindInfo *kind, uint32_t direction, const Palette *palette) {
    Image *result = calloc((size_t)kind->frame_count, sizeof(Image));
    FAIL_IF_NULL(result);
    DCCDirection *file = kind->data == NULL ? NULL : DCC_DecodeDirection(kind->data, kind->size, direction);
    for (int i = 0; file != NULL && i < kind->frame_count && i < (int)file->frame_count; i++) {
        Missiles__LoadImage(&result[i], &file->frames[i], kind->glows, palette);
    }
    DCC_DestroyDirection(&file);
    return result;
}

static uint32_t Missiles__GetDirection(const Flight *flight, int count) {
    // Directions in the files, clockwise on the screen and starting with the one that faces the viewer. Files with
    // fewer directions use every second, fourth or eighth one.
    static const uint8_t directions[DIRECTIONS] = {4, 16, 8,  17, 0, 18, 9,  19, 5, 20, 10, 21, 1, 22, 11, 23,
                                                   6, 24, 12, 25, 2, 26, 13, 27, 7, 28, 14, 29, 3, 30, 15, 31};
    // The viewer is where both map coordinates grow
    const double facing = atan2(flight->direction_y, flight->direction_x) - (PI / 4);
    if (count < 4) {
        return 0;
    }
    // The only four directions there are point to the sides of the map
    const int offset = count == 4 ? DIRECTIONS / 8 : 0;
    const int index  = (int)lround((facing / (2 * PI / count)) - (count == 4 ? 0.5 : 0)) + (count * 2);
    return directions[((index % count) * (DIRECTIONS / count)) + offset];
}

static int Missiles__GetFrame(const KindInfo *kind, double age) {
    const int frame = (int)(age / kind->frame_time);
    if (!kind->loops || frame <= kind->loop_end) {
        return SDL_min(frame, kind->frame_count - 1);
    }
    return kind->loop_start + ((frame - kind->loop_start) % (kind->loop_end - kind->loop_start + 1));
}

static void Missiles__Draw(void *context, int screen_x, int screen_y) {
    const Missile *missile   = context;
    KindInfo      *kind      = &missile->owner->kinds[missile->kind];
    const uint32_t direction = Missiles__GetDirection(&missile->flight, kind->direction_count);
    if (kind->images[direction] == NULL) {
        kind->images[direction] = Missiles__LoadImages(kind, direction, missile->owner->palette);
    }
    const Image *image = &kind->images[direction][Missiles__GetFrame(kind, missile->age)];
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
        result[i]        = (MapObject){missile->flight.x, missile->flight.y, Missiles__Draw, missile, false, NULL};
    }
}
