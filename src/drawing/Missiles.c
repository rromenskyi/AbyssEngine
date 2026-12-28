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
#include "Draw.h"
#include "Population.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MISSILES     256
#define MAX_LAUNCHES     64
#define MAX_COPY_TIME    60000 // Milliseconds
#define MAX_FRAMES       64
#define DIRECTIONS       32
#define TICKS_PER_SECOND 25
#define NORMAL_SPEED     16   // Of an animation, one frame per tick
#define STEP             0.25 // Subtiles between two checks for a hit
#define HIT_RADIUS       1.2
#define MAX_SOUNDS       6
#define MAX_STRUCK       16
#define SEEK_RADIUS      14 // How far missiles look for monsters
#define JUMP_RADIUS      8  // The same for lightning
#define SPIRAL_WIDTH     0.7
#define TRAIL_TIME       120  // Milliseconds between two parts of a trail
#define REPEAT_TIME      1000 // Until something that stays with a monster hits it again
#define THROW_SOUND      "ESOUND_WEAPON_THROW_%d"
#define THROW_SOUNDS     3
#define CREEPER_SPEED    6 // Of the vines of the druid, the table only has the ones that stand still
#define CREEPER_TIME     12000
#define VENT_TIME        500  // Until the ground breaks open
#define METEOR_TIME      1300 // Our own choice, the original takes longer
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
    bool        copy;        // Of what another player shot, it only looks like it
    int         hero_damage; // Zero unless it flies at the hero
    Hit         hit;
    int         struck[MAX_STRUCK]; // The monsters it already met
    int         struck_count;
    double      repeat_time;
    double      trail_time;
    double      time; // Milliseconds until it is gone
    double      emit_time;
    double      angle; // Of the next thing it sends out, or its place in the spiral
    double      origin_x;
    double      origin_y;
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
    bool           updating; // New ones come out of others
    MissileLaunch  launches[MAX_LAUNCHES];
    int            launch_count;
};

// How something moves that does not fly straight ahead
enum Motion {
    MOTION_STRAIGHT,
    MOTION_SEEK,   // Turns to the closest monster
    MOTION_SPIRAL, // Around the place where it started
    MOTION_FALL    // From the sky
};

// What the table of the game does not tell
typedef struct KindExtra {
    const char *name; // In the table of missiles
    const char *sound;
    int         sound_count;
    MissileKind explosion;
    double      radius; // Of the explosion, which hits everybody around
    MissileKind trail;
    int         trail_time; // Milliseconds between two parts of it, zero for the usual time
    bool        trail_hits; // With everything but the weapon
    bool        repeats;    // Hits the same monster again after some time
    enum Motion motion;
    int         height;      // From where it falls, in pixels
    MissileKind emits;       // It sends these out all the time, but does no harm itself
    int         emit_time;   // Milliseconds between two of them
    double      emit_radius; // They come down somewhere around it, or fly away if this is zero
    double      emit_turn;   // Angle between two that fly away
    MissileKind splits;      // Into these at the end, in all directions
    MissileKind leaves;      // What stays on the ground
    int         leaves_part; // How much of the damage that does each second, in percent
} KindExtra;

// clang-format off
static const KindExtra kind_infos[MISSILE_KIND_COUNT] = {
    [MISSILE_ARROW] = {.name = "Arrow", .sound = "ESOUND_WEAPON_BOW_%d", .sound_count = 5},
    [MISSILE_BOLT] = {.name = "Bolt", .sound = "ESOUND_WEAPON_XBOW_%d", .sound_count = 4},
    [MISSILE_MAGIC_ARROW] = {.name = "MagicArrow", .sound = "ESOUND_AMAZON_MAGICARROW_%d", .sound_count = 3},
    [MISSILE_FIRE_ARROW] = {.name = "FireArrow", .sound = "ESOUND_AMAZON_FIREARROW_%d", .sound_count = 3,
        .explosion = MISSILE_FIRE_EXPLOSION},
    [MISSILE_COLD_ARROW] = {.name = "ColdArrow", .sound = "ESOUND_AMAZON_COLDARROW_%d", .sound_count = 3,
        .explosion = MISSILE_ICE_EXPLOSION},
    [MISSILE_ICE_ARROW] = {.name = "IceArrow", .sound = "ESOUND_AMAZON_COLDARROW_%d", .sound_count = 3,
        .explosion = MISSILE_ICE_EXPLOSION},
    [MISSILE_EXPLODING_ARROW] = {.name = "ExplodingArrow", .sound = "ESOUND_AMAZON_FIREARROW_%d", .sound_count = 3,
        .explosion = MISSILE_BIG_EXPLOSION, .radius = 3},
    [MISSILE_FIRE_BOLT] = {.name = "FireBolt", .sound = "ESOUND_SORCERESS_FIREBOLT_%d", .sound_count = 3,
        .explosion = MISSILE_FIRE_EXPLOSION},
    [MISSILE_FIRE_BALL] = {.name = "FireBall", .sound = "ESOUND_SORCERESS_FIREBALL_%d", .sound_count = 3,
        .explosion = MISSILE_BIG_EXPLOSION, .radius = 3},
    [MISSILE_CHARGED_BOLT] = {.name = "ChargedBolt", .sound = "ESOUND_SORCERESS_CHARGEDBOLT_%d", .sound_count = 1},
    [MISSILE_ICE_BOLT] = {.name = "IceBolt", .sound = "ESOUND_SORCERESS_ICEBOLT_%d", .sound_count = 3,
        .explosion = MISSILE_ICE_EXPLOSION},
    [MISSILE_ICE_BLAST] = {.name = "IceBlast", .sound = "ESOUND_SORCERESS_ICEBOLT_%d", .sound_count = 3,
        .explosion = MISSILE_ICE_EXPLOSION},
    [MISSILE_GLACIAL_SPIKE] = {.name = "GlacialSpike", .sound = "ESOUND_SORCERESS_GLACIALSPIKE_%d", .sound_count = 3,
        .explosion = MISSILE_FREEZE_EXPLOSION, .radius = 4},
    [MISSILE_TEETH] = {.name = "Teeth", .sound = "ESOUND_NECROMANCER_TEETH_%d", .sound_count = 3,
        .explosion = MISSILE_TEETH_EXPLOSION},
    [MISSILE_BONE_SPEAR] = {.name = "BoneSpear", .sound = "ESOUND_NECROMANCER_BONESPEAR_%d", .sound_count = 3},
    [MISSILE_HOLY_BOLT] = {.name = "HolyBolt", .sound = "ESOUND_PALADIN_HOLYBOLT_%d", .sound_count = 3},
    [MISSILE_FIRESTORM] = {.name = "FireStormMaker", .trail = MISSILE_GROUND_FIRE},
    [MISSILE_MOLTEN_BOULDER] = {.name = "Moltenboulder", .sound = "ESOUND_DRUID_BOULDEREREMERGE", .sound_count = 1,
        .explosion = MISSILE_BIG_EXPLOSION, .radius = 3, .trail = MISSILE_GROUND_FIRE},
    [MISSILE_ARCTIC_BLAST] = {.name = "ArcticBlast1"},
    [MISSILE_TWISTER] = {.name = "Twister", .sound = "ESOUND_DRUID_TWISTER", .sound_count = 1, .repeats = true},
    [MISSILE_TORNADO] = {.name = "Tornado", .sound = "ESOUND_DRUID_TORNADO", .sound_count = 1, .repeats = true},
    [MISSILE_FIRE_BOMB] = {.name = "Bomb in Air", .explosion = MISSILE_BOMB_EXPLOSION, .radius = 2},
    [MISSILE_JAVELIN] = {.name = "Javelin", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS},
    [MISSILE_GLAIVE] = {.name = "Glaive", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS},
    [MISSILE_THROWN_AXE] = {.name = "ThrowAxe", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS},
    [MISSILE_THROWN_KNIFE] = {.name = "ThrowKnife", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS},
    [MISSILE_OIL_POTION] = {.name = "OilPotion", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .explosion = MISSILE_POTION_EXPLOSION, .radius = 2},
    [MISSILE_EXPLOSIVE_POTION] = {.name = "ExplosivePotion", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .explosion = MISSILE_POTION_EXPLOSION, .radius = 3},
    [MISSILE_FULMINATING_POTION] = {.name = "FulminatingPotion", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .explosion = MISSILE_POTION_EXPLOSION, .radius = 3},
    [MISSILE_RANCID_POTION] = {.name = "RancidGasPotion", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .explosion = MISSILE_GAS_CLOUD, .radius = 3},
    [MISSILE_CHOKING_POTION] = {.name = "ChokingGasPotion", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .explosion = MISSILE_GAS_CLOUD, .radius = 3},
    [MISSILE_STRANGLING_POTION] = {.name = "StranglingGasPotion", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .explosion = MISSILE_GAS_CLOUD, .radius = 3},
    [MISSILE_ROGUE_ARROW] = {.name = "CRArrow1", .sound = "ESOUND_WEAPON_BOW_%d", .sound_count = 5},
    [MISSILE_SKELETON_ARROW] = {.name = "SKBowArrow1", .sound = "ESOUND_WEAPON_BOW_%d", .sound_count = 5},
    [MISSILE_RAVEN_FIRE] = {.name = "Raven2", .sound = "ESOUND_AMAZON_FIREARROW_%d", .sound_count = 3,
        .explosion = MISSILE_FIRE_EXPLOSION},
    [MISSILE_QUILL] = {.name = "Spike1"},
    [MISSILE_POTION_EXPLOSION] = {.name = "ExplosivePotionExp", .sound = "ESOUND_EXPLOSION_MEDIUM_%d",
        .sound_count = 3},
    [MISSILE_GAS_CLOUD] = {.name = "RancidGasCloud"},
    [MISSILE_NOVA] = {.name = "Nova"},
    [MISSILE_FROST_NOVA] = {.name = "FrostNova"},
    [MISSILE_GROUND_FIRE] = {.name = "FireStorm"},
    [MISSILE_FIRE_EXPLOSION] = {.name = "FireExplode", .sound = "ESOUND_EXPLOSION_SMALL_%d", .sound_count = 3},
    [MISSILE_BIG_EXPLOSION] = {.name = "ExplodingArrowExplode", .sound = "ESOUND_EXPLOSION_MEDIUM_%d",
        .sound_count = 3},
    [MISSILE_BOMB_EXPLOSION] = {.name = "Bomb Explosion", .sound = "ESOUND_EXPLOSION_SMALL_%d", .sound_count = 3},
    [MISSILE_ICE_EXPLOSION] = {.name = "IceExplode"},
    [MISSILE_FREEZE_EXPLOSION] = {.name = "FreezingArrowExplode1"},
    [MISSILE_TEETH_EXPLOSION] = {.name = "TeethExplode"},
    [MISSILE_CORPSE_EXPLOSION] = {.name = "CorpseExplosion", .sound = "ESOUND_NECROMANCER_CORPSEEXP_%d",
        .sound_count = 6},
    [MISSILE_SHAMAN_FIRE] = {.name = "ShaFire1", .sound = "ESOUND_MONSTER_FIREBALL", .sound_count = 1,
        .explosion = MISSILE_SHAMAN_EXPLOSION},
    [MISSILE_SHAMAN_EXPLOSION] = {.name = "ShamanExp"},
    [MISSILE_POISON_JAVELIN] = {.name = "PoisonJav", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .trail = MISSILE_POISON_CLOUD, .trail_hits = true},
    [MISSILE_LIGHTNING_JAVELIN] = {.name = "LightningJavelin", .sound = "ESOUND_AMAZON_LIGHTNING_%d", .sound_count = 3},
    [MISSILE_PLAGUE_JAVELIN] = {.name = "PlagueJavelin", .sound = THROW_SOUND, .sound_count = THROW_SOUNDS,
        .explosion = MISSILE_GAS_CLOUD, .radius = 4},
    [MISSILE_LIGHTNING_FURY] = {.name = "LightningFury", .sound = "ESOUND_AMAZON_LIGHTNING_%d", .sound_count = 3,
        .splits = MISSILE_LIGHTNING},
    [MISSILE_GUIDED_ARROW] = {.name = "GuidedArrow", .sound = "ESOUND_AMAZON_MAGICARROW_%d", .sound_count = 3,
        .motion = MOTION_SEEK},
    [MISSILE_IMMOLATION_ARROW] = {.name = "ImmolationArrow", .sound = "ESOUND_AMAZON_FIREARROW_%d", .sound_count = 3,
        .explosion = MISSILE_BIG_EXPLOSION, .radius = 3, .leaves = MISSILE_WALL_FIRE, .leaves_part = 50},
    [MISSILE_FREEZING_ARROW] = {.name = "FreezingArrow", .sound = "ESOUND_AMAZON_COLDARROW_%d", .sound_count = 3,
        .explosion = MISSILE_FREEZE_EXPLOSION, .radius = 5},
    [MISSILE_INFERNO] = {.name = "InfernoFlame1", .sound = "ESOUND_SORCERESS_INFERNO", .sound_count = 1},
    [MISSILE_LIGHTNING] = {.name = "LightningBolt", .sound = "ESOUND_SORCERESS_LIGHTNING_%d", .sound_count = 3,
        .trail = MISSILE_LIGHTNING_PIECE, .trail_time = 35},
    [MISSILE_CHAIN_LIGHTNING] = {.name = "ChainLightning", .sound = "ESOUND_SORCERESS_LIGHTNING_%d", .sound_count = 3,
        .trail = MISSILE_LIGHTNING_PIECE, .trail_time = 35},
    [MISSILE_FROZEN_ORB] = {.name = "FrozenOrb", .sound = "ESOUND_SORCERESS_GLACIALSPIKE_%d", .sound_count = 3,
        .emits = MISSILE_ORB_BOLT, .emit_time = 60, .emit_turn = 2.1, .explosion = MISSILE_ORB_EXPLOSION,
        .splits = MISSILE_ORB_BOLT},
    [MISSILE_ORB_BOLT] = {.name = "FrozenOrbBolt"},
    [MISSILE_POISON_NOVA] = {.name = "PoisonNova", .sound = "ESOUND_NECROMANCER_POISONNOVA", .sound_count = 1},
    [MISSILE_BONE_SPIRIT] = {.name = "BoneSpirit", .sound = "ESOUND_NECROMANCER_BONESPIRIT_%d", .sound_count = 3,
        .motion = MOTION_SEEK, .explosion = MISSILE_SPIRIT_EXPLOSION},
    [MISSILE_BLESSED_HAMMER] = {.name = "BlessedHammer", .sound = "ESOUND_PALADIN_BLESSEDHAMMER_%d", .sound_count = 3,
        .motion = MOTION_SPIRAL},
    [MISSILE_BLADE] = {.name = "BladeFragment1", .sound = "ESOUND_ASSASSIN_BLADEFURY_THROW_%d", .sound_count = 3},
    [MISSILE_METEOR] = {.name = "Meteor", .sound = "ESOUND_SORCERESS_METEOR", .sound_count = 1, .motion = MOTION_FALL,
        .height = 450, .explosion = MISSILE_BIG_EXPLOSION, .radius = 4, .leaves = MISSILE_LOW_FIRE, .leaves_part = 15},
    [MISSILE_BLIZZARD] = {.name = "BlizzardCenter", .sound = "ESOUND_SORCERESS_BLIZZARD_LOOP", .sound_count = 1,
        .emits = MISSILE_ICE_SHARD, .emit_time = 90, .emit_radius = 6},
    [MISSILE_ICE_SHARD] = {.name = "Blizzard1", .motion = MOTION_FALL, .explosion = MISSILE_SHARD_EXPLOSION,
        .radius = 1.5},
    [MISSILE_FISSURE] = {.name = "Erruption Center", .sound = "ESOUND_DRUID_VOLCANO", .sound_count = 1,
        .emits = MISSILE_VENT, .emit_time = 240, .emit_radius = 6},
    [MISSILE_VENT] = {.name = "Erruption Crack 1", .motion = MOTION_FALL, .explosion = MISSILE_FIRE_EXPLOSION,
        .radius = 2.5, .leaves = MISSILE_LOW_FIRE, .leaves_part = 20},
    [MISSILE_VOLCANO] = {.name = "Volcano", .sound = "ESOUND_DRUID_VOLCANO", .sound_count = 1,
        .emits = MISSILE_VOLCANO_ROCK, .emit_time = 120, .emit_turn = 2.4},
    [MISSILE_VOLCANO_ROCK] = {.name = "Volcano Debris 2", .explosion = MISSILE_FIRE_EXPLOSION, .radius = 1.5},
    [MISSILE_HEAVEN_BOLT] = {.name = "HandOfGod", .sound = "ESOUND_PALADIN_HANDOFGOD_BOLT", .sound_count = 1,
        .motion = MOTION_FALL, .radius = 1.5, .splits = MISSILE_HEAVEN_RAY},
    [MISSILE_HEAVEN_RAY] = {.name = "FistoftheHeavensBolt"},
    [MISSILE_ARMAGEDDON_ROCK] = {.name = "ArmageddonRock", .motion = MOTION_FALL, .explosion = MISSILE_BIG_EXPLOSION,
        .radius = 2.5, .height = 300},
    [MISSILE_WALL_FIRE] = {.name = "Firewall", .repeats = true},
    [MISSILE_LOW_FIRE] = {.name = "MeteorFire", .repeats = true},
    [MISSILE_POISON_CLOUD] = {.name = "PoisonJavCloud", .repeats = true},
    [MISSILE_SHOCK_WEB] = {.name = "Shock Field On Ground", .repeats = true},
    [MISSILE_CREEPER] = {.name = "Vine Beast Walk 1", .motion = MOTION_SEEK, .repeats = true},
    [MISSILE_SHOCK_WAVE] = {.name = "ShockWave", .sound = "ESOUND_DRUID_SHOCKWAVE", .sound_count = 1},
    [MISSILE_VINE] = {.name = "Vines Trail"},
    [MISSILE_LIGHTNING_PIECE] = {.name = "LightningHit"},
    [MISSILE_THUNDER] = {.name = "ThunderStorm1", .sound = "ESOUND_SORCERESS_THUNDER_BOLT", .sound_count = 1},
    [MISSILE_METEOR_MARK] = {.name = "MeteorCenter"},
    [MISSILE_ORB_EXPLOSION] = {.name = "FrozenOrbExplode"},
    [MISSILE_SPIRIT_EXPLOSION] = {.name = "BoneSpiritExplode"},
    [MISSILE_SHARD_EXPLOSION] = {.name = "BlizzardExplode1"},
    [MISSILE_WARCRY] = {.name = "Warcry"},
    [MISSILE_HURRICANE] = {.name = "HurricaneSwoosh"},
};
// clang-format on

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
    for (int i = NO_MISSILE + 1; i < MISSILE_KIND_COUNT; i++) {
        const int row = DataTable_FindRowByText(table, "Missile", kind_infos[i].name);
        if (row == DATA_TABLE_NOT_FOUND) {
            LOG_WARN("Unknown missile '%s'", kind_infos[i].name);
        }
        Missiles__LoadKind(&result->kinds[i], table, row);
        result->kinds[i].sound_count = kind_infos[i].sound_count;
        Missiles__LoadSounds(result->kinds[i].sounds, sounds, kind_infos[i].sound, kind_infos[i].sound_count);
    }
    result->kinds[MISSILE_CREEPER].speed   = CREEPER_SPEED;
    result->kinds[MISSILE_CREEPER].time    = CREEPER_TIME;
    result->kinds[MISSILE_CREEPER].loops   = true;
    result->kinds[MISSILE_VENT].time       = VENT_TIME;
    result->kinds[MISSILE_METEOR].time     = METEOR_TIME;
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

void Missiles_Clear(Missiles *missiles) {
    missiles->count        = 0;
    missiles->launch_count = 0;
}

static void Missiles__PlayShot(Missiles *missiles, MissileKind kind) {
    const KindInfo *info = &missiles->kinds[kind];
    if (info->sound_count > 0) {
        GameSound_Play(&info->sounds[Combat_Random(&missiles->random, (uint32_t)info->sound_count)]);
    }
}

static void Missiles__Shoot(Missiles *missiles, MissileKind kind, int count, double spread, const Hit *hit, double x,
                            double y, double direction_x, double direction_y) {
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
        missile->time     = info->time;
        missile->origin_x = x;
        missile->origin_y = y;
        missile->angle    = kind_infos[kind].motion == MOTION_SPIRAL ? 0 : angle;
        missile->harmless = hit == NULL;
        if (hit != NULL) {
            missile->hit = *hit;
        }
    }
    Missiles__PlayShot(missiles, kind);
}

// Remembers the new ones for the other players
static void Missiles__AddLaunches(Missiles *missiles, size_t first) {
    for (size_t i = first; i < missiles->count && !missiles->updating && missiles->launch_count < MAX_LAUNCHES; i++) {
        const Missile *missile                       = &missiles->missiles[i];
        missiles->launches[missiles->launch_count++] = (MissileLaunch){(uint8_t)missile->kind,
                                                                       missile->flight.x,
                                                                       missile->flight.y,
                                                                       missile->flight.direction_x,
                                                                       missile->flight.direction_y,
                                                                       missile->flight.left,
                                                                       (uint32_t)SDL_max(missile->time, 0)};
    }
}

void Missiles_Shoot(Missiles *missiles, MissileKind kind, int count, double spread, const Hit *hit, double x, double y,
                    double direction_x, double direction_y) {
    const size_t first = missiles->count;
    Missiles__Shoot(missiles, kind, count, spread, hit, x, y, direction_x, direction_y);
    Missiles__AddLaunches(missiles, first);
}

bool Missiles_TakeLaunch(Missiles *missiles, MissileLaunch *launch) {
    if (missiles->launch_count == 0) {
        return false;
    }
    *launch = missiles->launches[--missiles->launch_count];
    return true;
}

void Missiles_AddCopy(Missiles *missiles, const MissileLaunch *launch) {
    static const Hit nothing;
    const size_t     index = missiles->count;
    if (launch->kind == NO_MISSILE || launch->kind >= MISSILE_KIND_COUNT) {
        return;
    }
    Missiles__Shoot(missiles, (MissileKind)launch->kind, 1, 0, &nothing, launch->x, launch->y, launch->direction_x,
                    launch->direction_y);
    if (missiles->count > index) {
        Missile *missile     = &missiles->missiles[index];
        missile->copy        = true;
        missile->time        = SDL_min(launch->time, MAX_COPY_TIME);
        missile->flight.left = SDL_min(launch->range, missile->flight.left);
    }
}

void Missiles_PlaceRow(Missiles *missiles, MissileKind kind, int count, const Hit *hit, double x, double y,
                       double step_x, double step_y, double time) {
    const size_t first = missiles->count;
    Missiles__Shoot(missiles, kind, count, 0, hit, x, y, step_x, step_y);
    for (size_t i = first; i < missiles->count; i++) {
        Missile     *missile  = &missiles->missiles[i];
        const double steps    = (double)(i - first) - ((count - 1) / 2.0);
        missile->flight.x    += step_x * steps;
        missile->flight.y    += step_y * steps;
        missile->time         = time > 0 ? time : missile->time;
    }
    Missiles__AddLaunches(missiles, first);
}

void Missiles_Place(Missiles *missiles, MissileKind kind, const Hit *hit, double x, double y, double time) {
    Missiles_PlaceRow(missiles, kind, 1, hit, x, y, 0, 0, time);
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
    Missiles__Shoot(missiles, kind, 1, 0, hit, x, y, direction_x, direction_y);
    if (grenade && missiles->count > index) {
        Flight *flight = &missiles->missiles[index].flight;
        flight->left   = SDL_min(flight->left, hypot(direction_x, direction_y));
    }
    Missiles__AddLaunches(missiles, index);
}

void Missiles_ShootAtHero(Missiles *missiles, const MonsterShot *shot) {
    const size_t index = missiles->count;
    MissileKind  kind  = shot->missile == 0 ? MISSILE_SHAMAN_FIRE : MISSILE_ROGUE_ARROW; // The others look alike
    for (int i = MISSILE_ROGUE_ARROW; shot->missile != 0 && i <= MISSILE_QUILL; i++) {
        kind = missiles->kinds[i].number == shot->missile ? (MissileKind)i : kind;
    }
    Missiles__Shoot(missiles, kind, 1, 0, NULL, shot->x, shot->y, shot->direction_x, shot->direction_y);
    if (missiles->count > index) {
        missiles->missiles[index].hero_damage = shot->damage;
    }
}

// It meets the hero or an ally
static void Missiles__Land(Missiles *missiles, size_t index) {
    const Missile missile       = missiles->missiles[index];
    missiles->missiles[index]   = missiles->missiles[--missiles->count];
    const MissileKind explosion = kind_infos[missile.kind].explosion;
    if (explosion != NO_MISSILE) {
        Missiles__Shoot(missiles, explosion, 1, 0, NULL, missile.flight.x, missile.flight.y, 1, 0);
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
        const bool burns           = missile->kind == MISSILE_SHAMAN_FIRE || missile->kind == MISSILE_RAVEN_FIRE;
        *(burns ? fire : &result) += missile->hero_damage;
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

// Returns the closest monster it did not meet yet, or NOBODY
static int Missiles__FindTarget(const Missile *missile, const Monsters *monsters, double radius) {
    int result = NOBODY;
    for (int i = 0; i < (int)Monsters_GetCount(monsters); i++) {
        double x;
        double y;
        Monsters_GetPosition(monsters, i, &x, &y);
        const double distance = hypot(x - missile->flight.x, y - missile->flight.y);
        if (distance <= radius && Monsters_IsAlive(monsters, i) && !Missiles__WasStruck(missile, i)) {
            result = i;
            radius = distance;
        }
    }
    return result;
}

// Only the magic of a missile reaches the others
static Hit Missiles__GetMagic(const Hit *hit) {
    Hit result    = *hit;
    result.weapon = false;
    result.split  = 0;
    result.jumps  = 0;
    return result;
}

static void Missiles__Explode(const Missile *missile, int target, Monsters *monsters, MonsterKillCallback on_kill,
                              void *context) {
    const KindExtra *extra    = &kind_infos[missile->kind];
    Missiles        *missiles = missile->owner;
    const double     x        = missile->flight.x;
    const double     y        = missile->flight.y;
    Hit              hit      = Missiles__GetMagic(&missile->hit);
    const int        split    = missile->hit.split;
    if (extra->explosion != NO_MISSILE) {
        Missiles_Shoot(missiles, extra->explosion, 1, 0, NULL, x, y, 1, 0);
    }
    if (extra->radius > 0) {
        if (!missile->copy) {
            Monsters_HitAll(monsters, (Circle){x, y, extra->radius}, target, &hit, on_kill, context);
        }
    }
    if (extra->splits != NO_MISSILE && split > 0) {
        hit.undead_only = extra->splits == MISSILE_HEAVEN_RAY;
        Missiles_Shoot(missiles, extra->splits, split, 2 * PI / split, &hit, x, y, 1, 0);
    }
    if (extra->leaves != NO_MISSILE) {
        for (int i = 0; i < ELEMENT_COUNT; i++) {
            hit.min[i] *= extra->leaves_part / 100.0;
            hit.max[i] *= extra->leaves_part / 100.0;
        }
        Missiles_Place(missiles, extra->leaves, &hit, x, y, 0);
    }
}

// Returns false when the missile is gone
static bool Missiles__Meet(Missile *missile, int monster, Monsters *monsters, MonsterKillCallback on_kill,
                           void *context) {
    Missiles *missiles = missile->owner;
    Missiles__MarkStruck(missiles, missile->volley, monster);
    if (!missile->copy && Monsters_Hit(monsters, monster, &missile->hit) <= 0) {
        return true;
    }
    if (missile->hit.weapon) {
        GameSound_Play(&missiles->impacts[Combat_Random(&missiles->random, MAX_SOUNDS)]);
    }
    if (!missile->copy && !Monsters_IsAlive(monsters, monster)) {
        on_kill(context, monster);
    }
    const int next = missile->hit.jumps > 0 ? Missiles__FindTarget(missile, monsters, JUMP_RADIUS) : NOBODY;
    if (next != NOBODY) {
        double x;
        double y;
        Monsters_GetPosition(monsters, next, &x, &y);
        missile->hit.jumps--;
        missile->flight = Flight_Start(missile->flight.x, missile->flight.y, x - missile->flight.x,
                                       y - missile->flight.y, JUMP_RADIUS * 2);
        missile->age    = 0;
        return true;
    }
    if (missiles->kinds[missile->kind].stops &&
        Combat_Random(&missiles->random, 100) >= (uint32_t)SDL_max(missile->hit.pierce, 0)) {
        Missiles__Explode(missile, monster, monsters, on_kill, context);
        return false;
    }
    return true;
}

static void Missiles__Emit(Missile *missile, const PathGrid *cover) {
    const KindExtra *extra    = &kind_infos[missile->kind];
    Missiles        *missiles = missile->owner;
    const Hit        hit      = Missiles__GetMagic(&missile->hit);
    if (extra->emit_radius <= 0) {
        missile->angle += extra->emit_turn;
        Missiles_Shoot(missiles, extra->emits, 1, 0, &hit, missile->flight.x, missile->flight.y, cos(missile->angle),
                       sin(missile->angle));
        return;
    }
    const double angle    = Combat_Random(&missiles->random, 6283) / 1000.0;
    const double distance = extra->emit_radius * sqrt(Combat_Random(&missiles->random, 1000) / 1000.0);
    const double x        = missile->flight.x + (cos(angle) * distance);
    const double y        = missile->flight.y + (sin(angle) * distance);
    if (!PathFinder_IsBlocked(cover, (int)floor(x), (int)floor(y))) {
        Missiles_Place(missiles, extra->emits, &hit, x, y, 0);
    }
}

// Moves a step ahead. Returns false if there is something in the way.
static bool Missiles__Move(Missile *missile, const PathGrid *cover, const Monsters *monsters, double distance) {
    const enum Motion motion = kind_infos[missile->kind].motion;
    if (motion == MOTION_SPIRAL) {
        const double radius  = 1 + (missile->angle * SPIRAL_WIDTH);
        missile->angle      += distance / hypot(radius, SPIRAL_WIDTH);
        const double x       = missile->origin_x + (cos(missile->angle) * radius);
        const double y       = missile->origin_y + (sin(missile->angle) * radius);
        missile->flight      = Flight_Start(x, y, x - missile->flight.x, y - missile->flight.y, 1);
        return !PathFinder_IsBlocked(cover, (int)floor(x), (int)floor(y));
    }
    const int target = motion == MOTION_SEEK ? Missiles__FindTarget(missile, monsters, SEEK_RADIUS) : NOBODY;
    if (target != NOBODY) {
        double x;
        double y;
        Monsters_GetPosition(monsters, target, &x, &y);
        missile->flight = Flight_Start(missile->flight.x, missile->flight.y, x - missile->flight.x,
                                       y - missile->flight.y, missile->flight.left);
    }
    return Flight_Move(&missile->flight, cover, distance);
}

// Returns false when the missile is gone
static bool Missiles__UpdateOne(Missile *missile, uint64_t delta, const PathGrid *cover, Monsters *monsters,
                                MonsterKillCallback on_kill, void *context) {
    Missiles        *missiles  = missile->owner;
    const KindExtra *extra     = &kind_infos[missile->kind];
    double           distance  = missiles->kinds[missile->kind].speed * (double)delta / 1000.0;
    const bool       hits      = !missile->harmless && extra->emits == NO_MISSILE && extra->motion != MOTION_FALL;
    missile->age              += (double)delta;
    if (missile->age >= missile->time) {
        if (!missile->harmless && (extra->motion == MOTION_FALL || extra->emits != NO_MISSILE)) {
            Missiles__Explode(missile, NOBODY, monsters, on_kill, context);
        }
        return false;
    }
    missile->repeat_time += (double)delta;
    if (extra->repeats && missile->repeat_time >= REPEAT_TIME) {
        missile->repeat_time  = 0;
        missile->struck_count = 0;
    }
    missile->trail_time += (double)delta;
    if (extra->trail != NO_MISSILE && missile->trail_time >= (extra->trail_time > 0 ? extra->trail_time : TRAIL_TIME)) {
        const Hit hit       = Missiles__GetMagic(&missile->hit);
        missile->trail_time = 0;
        Missiles_Shoot(missiles, extra->trail, 1, 0, extra->trail_hits ? &hit : NULL, missile->flight.x,
                       missile->flight.y, missile->flight.direction_x, missile->flight.direction_y);
    }
    missile->emit_time += (double)delta;
    if (extra->emits != NO_MISSILE && missile->emit_time >= extra->emit_time) {
        missile->emit_time = 0;
        Missiles__Emit(missile, cover);
    }
    if (extra->motion == MOTION_FALL) {
        return true;
    }
    if (distance <= 0) { // It lies on the ground
        const int monster = hits ? Missiles__FindTarget(missile, monsters, HIT_RADIUS) : NOBODY;
        return monster == NOBODY || Missiles__Meet(missile, monster, monsters, on_kill, context);
    }
    for (; distance > 0; distance -= STEP) {
        if (!Missiles__Move(missile, cover, monsters, SDL_min(distance, STEP))) {
            if (!missile->harmless) {
                Missiles__Explode(missile, NOBODY, monsters, on_kill, context);
            }
            return false;
        }
        const int monster = hits ? Missiles__FindTarget(missile, monsters, HIT_RADIUS) : NOBODY;
        if (monster != NOBODY && !Missiles__Meet(missile, monster, monsters, on_kill, context)) {
            return false;
        }
    }
    return true;
}

void Missiles_Update(Missiles *missiles, uint64_t delta, const LevelMap *map, Monsters *monsters,
                     MonsterKillCallback on_kill, void *context) {
    const PathGrid cover  = LevelMap_GetCover(map);
    missiles->slow_time  -= SDL_min(missiles->slow_time, delta);
    missiles->updating    = true;
    // Explosions are added at the end while this goes on
    for (size_t i = 0; i < missiles->count;) {
        const bool   slow  = missiles->slow_time > 0 && missiles->missiles[i].hero_damage > 0;
        const bool   copy  = missiles->missiles[i].copy;
        const size_t first = missiles->count;
        const bool   stays = Missiles__UpdateOne(&missiles->missiles[i],
                                                 slow ? SDL_max(delta * (uint64_t)missiles->slow / 100, 1) : delta,
                                                 &cover, monsters, on_kill, context);
        for (size_t k = first; k < missiles->count; k++) {
            missiles->missiles[k].copy = copy; // What comes out of a copy is no more than that
        }
        if (stays) {
            i++;
        } else {
            missiles->missiles[i] = missiles->missiles[--missiles->count];
        }
    }
    missiles->updating = false;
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
        const int      height = (int)(kind_infos[missile->kind].height * (1 - (missile->age / missile->time)));
        const SDL_Rect dest   = {screen_x + image->bounds.x, screen_y + image->bounds.y - height, image->bounds.w,
                                 image->bounds.h};
        Draw_Texture(image->texture, NULL, &dest);
    }
}

size_t Missiles_GetCount(const Missiles *missiles) { return missiles->count; }

void Missiles_GetMapObjects(Missiles *missiles, MapObject *result) {
    for (size_t i = 0; i < missiles->count; i++) {
        Missile *missile = &missiles->missiles[i];
        result[i]        = (MapObject){missile->flight.x, missile->flight.y, Missiles__Draw, missile, false, NULL};
    }
}
