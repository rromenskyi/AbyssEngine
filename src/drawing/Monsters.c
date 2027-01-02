#include "Monsters.h"
#include "../audio/GameSound.h"
#include "../common/FileManager.h"
#include "../common/Flight.h"
#include "../common/GameText.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/Tactics.h"
#include "../common/Walker.h"
#include "../types/DataTable.h"
#include "Character.h"
#include "Population.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define CRUSH_PART            22 // Percent of the life that a crushing blow takes, our own numbers like the following ones
#define CRUSH_UNIQUE          10
#define WOUND_DAMAGE          8 // Of open wounds, and for each level of the one who hits
#define WOUND_GAIN            2.5
#define WOUND_TIME            7000 // Milliseconds
#define FREEZE_TIME           1500
#define BLIND_TIME            4000
#define FRIGHT_TIME           3000
#define EFFECT_RADIUS         0.5 // Subtiles, so that only one feels it
#define REMOTE_RADIUS         2
#define MAX_KINDS             32
#define MAX_MONSTERS          ((MAX_GROUPS + 1) * MAX_GROUP_SIZE)
#define MAX_ORDERS            512
#define MAX_GUESTS            (7 * MONSTERS_MAX_ALLIES) // Of all other players
#define MAX_WOUNDS            32
#define CATCH_UP_TIME         150.0 // Milliseconds until monsters of others are where they were last seen
#define JUMP_DISTANCE         10    // Those further away did not walk there
#define RECORD_UNIT           256.0
#define RECORD_LIFE           65535.0
#define RECORD_ASLEEP         1       // The life of a dead monster that was never there yet
#define UNKNOWN_TIME          3000    // How long effects still last after taking control
#define DENSITY_UNIT          1000000 // Open subtiles for as many groups as the density in the table says, our own choice
#define CRYPT_DENSITY         1400
#define SIEGE_DENSITY         600 // The table leaves the battlefield empty
#define FIRST_EXPANSION_LEVEL 109
#define MAX_GROUPS            200
#define START_DISTANCE        15 // Heroes get some time to look around
#define MAX_GROUP_SIZE        8
#define GROUP_RADIUS          4 // Subtiles
#define SPAWN_ATTEMPTS        4000
#define TOWN_DISTANCE         25   // No monsters start closer to the town
#define POISON_TIME           3000 // Of weapons and potions
#define BLIND_DISTANCE        4
#define TRAITOR_SIGHT         14 // How far those who attack other monsters look for them
#define ACTIVE_DISTANCE       60 // Those further away from the hero do nothing
#define SIGHT_DISTANCE        18
#define LOSE_DISTANCE         42
#define VIEW_WIDTH            530 // Pixels from the hero to the edge of a wide window. Whoever can be seen sees the hero, too
#define VIEW_HEIGHT           310
#define RUN_FACTOR            2 // Our own choice
#define ATTACK_DISTANCE       2.2
#define CROWD_DISTANCE        1.0
#define FLEE_DISTANCE         12
#define FLEE_TIME             2000 // Milliseconds
#define THINK_TIME            400
#define ATTACK_PAUSE          600
#define IDLE_PAUSE            2000
#define WANDER_RADIUS         4
#define UNIQUE_ATTEMPTS       200
#define HOME_RADIUS           12
#define PUSH_STEP             0.25
#define MAX_SHOTS             16
#define SHOT_ACCURACY         3 // The table has small numbers for shots, heroes in armor would hardly ever be hit
#define SHOT_RATING           10
#define SHOT_CHANCE           30 // Percent that hit at least
#define BLOW_CHANCE           20 // The same for blows, or nobody would need the armor of bones after some levels
#define MAX_NOISES            7  // Variants of the same sound
#define HEAR_DISTANCE         25 // Everything further away from the hero is silent
#define MAX_VARIANTS          4  // Looks of the same kind

// What shamans do, our own approximation
#define MIN_FOLLOWERS  4
#define MAX_FOLLOWERS  7
#define SPELL_DISTANCE 14
#define KEEP_DISTANCE  9 // They come no closer to the hero
#define RAISE_DISTANCE 12
#define SHOT_PAUSE     700 // Between two arrows
#define NO_MISSILE_ROW 65535
#define SURROUND_SIGHT 8   // How far around the target the others count
#define SURROUND_CLOSE 1.4 // In the end they stand here
#define SURROUND_ROOM  2   // More than they can reach, while they go around
#define ALARM_DISTANCE 10  // How far away friends hear that somebody has found an enemy
#define RETREAT_NEAR   4   // Those who shoot do not like anybody closer
#define RETREAT_TIME   900
#define RETREAT_PAUSE  5000 // Long enough to catch them
#define HURT_PART      0.25 // Of the life, the wounded may give up for a moment
#define HURT_CHANCE    50   // Percent
#define HURT_TIME      1800
#define FRIEND_SIGHT   25
#define SPELL_PAUSE    1800 // Milliseconds
#define SPELL_DAMAGE   2    // As often as with the staff

// Those who fight for the hero, our own approximation
#define PACK_PI        3.14159265358979323846
#define PACK_RING      2.5
#define PACK_STEP      1.2
#define MAGE_CHILL     2000
#define ALLY_PULSE     1500 // Milliseconds between two pulses of an aura
#define SCARE_TIME     2000
#define CORPSE_SIGHT   8
#define CORPSE_PART    0.5 // Of the life of a corpse, the damage when it explodes
#define ALLY_SIGHT     14
#define ALLY_LEASH     22 // They leave monsters alone that are further away from the hero
#define ALLY_FOLLOW    5
#define ALLY_RECALL    30 // Those left behind appear next to the hero
#define ALLY_MIN_SPEED 9  // Subtiles per second
#define ALLY_PLACE     3
#define PLACE_ATTEMPTS 40

// Blood Raven, our own approximation. The table has neither treasure nor blows for her
#define ANCIENT_CLASS   "Ancient Barbarian" // The table makes them as weak as anybody
#define ANCIENT_LIFE    12
#define ANCIENT_DAMAGE  10
#define TRAITOR_CLASS   "Nihlathak"
#define TRAITOR_LIFE    10
#define RAVEN_CLASS     "Bloodraven"
#define RAVEN_TREASURE  "Blood Raven"
#define RAVEN_VOICE     "BLOODRAVEN"
#define RAVEN_TAUNT     "ESOUND_MONSTER_BLOODRAVEN_TAUNT_1"
#define RAVEN_CALL      "ESOUND_BLOODRAVEN_CAST_RAISE"
#define RAVEN_FIRE      "Raven2" // In the table of missiles
#define RAVEN_LIFE      3        // Times as much as in the table
#define RAVEN_FIRE_ODDS 3        // One of this many arrows burns
#define RAVEN_STEP      5        // How far she walks between two shots
#define RAVEN_DISTANCE  10       // From the hero
#define RAVEN_PAUSE     900
#define CALL_PAUSE      3500
#define CALL_DISTANCE   5
#define MAX_CALLED      7 // At the same time
#define CROW_TYPE       "BloodHawk"
#define NEST_TYPE       "FoulCrowNest"
#define NEST_SOUND      "ESOUND_HAWKNEST_SPAWN_1"
#define NEST_SIGHT      16   // Crows hatch when an enemy is that close
#define NEST_PAUSE      4000 // Milliseconds
#define NEST_BROOD      6    // How many crows come out of a nest in all
#define MACHINE_SIGHT   34   // Subtiles
#define MACHINE_NEAR    5    // Closer than that it cannot hit anybody
#define MACHINE_MISSILE 27   // The spikes of the catapults in the table
#define MACHINE_DAMAGE  18   // The least, it may be twice as much
#define NEST_GUARDS     3    // At most, around it from the beginning
#define CALL_LIMIT      60   // In all

// How much stronger unique monsters and their companions are, our own approximation
#define UNIQUE_LEVELS     3
#define UNIQUE_LIFE       5
#define UNIQUE_DAMAGE     2
#define UNIQUE_EXPERIENCE 5
#define MINION_LIFE       2
#define MINION_EXPERIENCE 2

typedef enum MonsterNoise { NOISE_ATTACK, NOISE_HIT, NOISE_DEATH, NOISE_COUNT } MonsterNoise;

// What all monsters with the same name have in common
typedef struct MonsterKind {
    char          name[48];
    char          treasure[32];
    Character    *images[MAX_VARIANTS];
    Fighter       fighter;
    int           min_life;
    int           max_life;
    int           min_group;
    int           max_group;
    int           experience;
    double        walk_speed; // Subtiles per second
    double        run_speed;
    bool          coward; // Runs away when a friend dies, and is raised by shamans
    bool          shaman;
    bool          unique;
    bool          undead;
    bool          demon;
    bool          raven;   // Walks around while she shoots, and calls the dead
    bool          nest;    // Of crows, it stays where it is and lets them hatch
    bool          machine; // Throws things from where it stands
    int           fire;    // Number of her other missile
    int           min_fire;
    int           max_fire;
    int           missile; // Number of what it shoots, or zero
    CharacterMode shot_mode;
    int           min_shot;
    int           max_shot;
    int           shot_rating;
    int           light; // Around it, or zero
    GameSound     noises[NOISE_COUNT][MAX_NOISES];
    int           noise_counts[NOISE_COUNT];
    int           resistances[ELEMENT_COUNT];
    double        reach;  // How far away they can hit the hero
    int           id;     // Row in the table of monsters
    Summon        summon; // Only of allies
} MonsterKind;

typedef enum MonsterState {
    MONSTER_STATE_IDLE,
    MONSTER_STATE_CHASE,
    MONSTER_STATE_FLEE,
    MONSTER_STATE_ATTACK,
    MONSTER_STATE_HIT,
    MONSTER_STATE_APPEARING,
    MONSTER_STATE_DYING,
    MONSTER_STATE_DEAD
} MonsterState;

typedef struct Monster {
    const MonsterKind *kind;
    Character         *character;
    MonsterState       state;
    Walker             walker;
    PathPoint          home;
    double             life;
    int                max_life;
    uint32_t           think_time;  // Milliseconds until the next decision
    uint32_t           attack_time; // Milliseconds until the next attack
    uint32_t           flee_time;
    uint32_t           chill_time; // Slow
    uint32_t           stun_time;  // Cannot do anything
    uint32_t           curse_time;
    Curse              curse;
    int                curse_percent;
    int                shield; // Of allies, percent of the damage of missiles that they resist
    uint32_t           aura_time;
    Curse              aura;
    uint32_t           poison_time;
    double             poison; // Damage per millisecond
    int                aura_percent;
    bool               used;         // There is nothing left of the corpse
    bool               asleep;       // Was never there yet, see Monsters_Hide
    bool               raised;       // By a shaman
    int                raising;      // The dead monster a shaman is raising, or NOBODY
    bool               casting;      // The attack is a spell
    bool               calling;      // The spell calls the dead
    bool               called;       // Out of its grave, or its nest
    uint32_t           call_time;    // Until the next spell of that kind
    int                side;         // Of the target, where it attacks, or NOBODY
    bool               circling;     // On the way to that side
    bool               warned;       // Has told the friends about the enemy
    bool               gave_up;      // Once, because of its wounds
    uint32_t           retreat_time; // Until it may step back again
    int                hatched;      // Crows out of this nest
    MonsterKind       *own_kind;     // Of an ally, NULL for others
    int                skill;        // That called the ally
    int                blows;        // An ally still has, or zero if there is no limit
    int                target;       // The monster an ally attacks
    uint32_t           life_time;    // Milliseconds until an ally leaves, or zero
    uint32_t           pulse_time;   // Until its aura works again
    SummonShot         shot;
    double             seen_x; // Where it is according to the player who controls it
    double             seen_y;
    MonsterRecord      sent;
    bool               fresh;   // Nothing was sent yet
    int                number;  // Of an ally
    int                variant; // Of its images
    int                player;  // Whose guest it is
    bool               guest;
    bool               known; // Is in the last list of its player
} Monster;

struct Monsters {
    Difficulty      difficulty;
    const LevelMap *map;
    MonsterKind     kinds[MAX_KINDS];
    int             kind_count;
    int             follower_kinds; // The last kinds only follow others
    Monster        *monsters;
    size_t          count;
    uint32_t        random;
    uint32_t        noise_random; // Sounds must not change what happens
    double          hero_x;       // At the last update
    double          hero_y;
    MonsterShot     shots[MAX_SHOTS];
    int             shot_count;
    Monster         allies[MONSTERS_MAX_ALLIES]; // From the oldest to the newest
    int             ally_count;
    const char     *palette_name;
    int             pierced[MAX_SHOTS]; // Those that did not die from a blow of the hero
    int             pierced_count;
    double          healing;
    bool            attraction; // Somebody attracts the others
    GameSound       raise_sound;
    GameSound       call_sound;
    GameSound       taunt_sound; // Played once, when Blood Raven sees the hero
    int             called_kind; // Who comes out of the graves or the nests, by index
    int             called_count;
    AllyShot        ally_shots[MAX_SHOTS];
    int             ally_shot_count;
    bool            remote; // Somebody else controls them
    MonsterOrder    orders[MAX_ORDERS];
    int             order_count;
    int             next_change;        // Where to go on looking for changes
    Monster         guests[MAX_GUESTS]; // Allies of others
    int             guest_count;
    int             strange_row; // A guest without images
    GuestWound      wounds[MAX_WOUNDS];
    int             wound_count;
};

static DataTable *Monsters__LoadTable(const char *path) {
    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(path, &size);
    DataTable *result = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result);
    free(data);
    return result;
}

static int Monsters__Random(Monsters *monsters, int min, int max) {
    return max <= min ? min : min + (int)Combat_Random(&monsters->random, (uint32_t)(max - min) + 1);
}

// Used if the texts of the game do not contain the name
static void Monsters__SetName(MonsterKind *kind, const char *name) {
    size_t length = 0;
    for (const char *ch = name; *ch != '\0' && length + 2 < sizeof(kind->name); ch++) {
        if (ch != name && isupper((unsigned char)*ch) && islower((unsigned char)ch[-1])) {
            kind->name[length++] = ' ';
        }
        kind->name[length++] = *ch;
    }
    kind->name[length] = '\0';
}

static const char *const resistance_columns[ELEMENT_COUNT] = {
    [ELEMENT_PHYSICAL] = "DamageResist", [ELEMENT_FIRE] = "FireResist",   [ELEMENT_COLD] = "ColdResist",
    [ELEMENT_LIGHTNING] = "LightResist", [ELEMENT_MAGIC] = "MagicResist", [ELEMENT_POISON] = "PoisonResist"};

// The voices of most monsters have the name of their type, these are the others
static const struct {
    const char *type;
    const char *voice;
} voices[] = {
    {"FoulCrowNest",      "HawkNest"  },
    {"Wendigo",           "YETI"      },
    {"CorruptRogue",      "CORRUPT"   },
    {"QuillRat",          "SPIKEFIEND"},
    {"Goatmen",           "GOATMAN"   },
    {"BloodHawk",         "HAWK"      },
    {"Hawk",              "DRUIDRAVEN"},
    {"Druid Spirit Wolf", "DRUIDWOLF" },
    {"Golem",             "GOLEMCLAY" }
};

static void Monsters__LoadNoises(MonsterKind *kind, const char *type) {
    static const char *const names[NOISE_COUNT] = {"ATTACK", "HIT", "DEATH"};
    DataTable               *sounds             = GameSound_LoadTable();
    const char              *voice              = type;
    for (size_t i = 0; i < sizeof(voices) / sizeof(voices[0]); i++) {
        voice = strcmp(voices[i].type, type) == 0 ? voices[i].voice : voice;
    }
    for (int i = 0; i < NOISE_COUNT; i++) {
        char handle[80];
        snprintf(handle, sizeof(handle), "ESOUND_%s_%s", voice, names[i]);
        for (char *ch = handle; *ch != '\0'; ch++) {
            *ch = (char)toupper((unsigned char)*ch);
        }
        kind->noise_counts[i] = GameSound_FindAll(sounds, handle, kind->noises[i], MAX_NOISES);
    }
    DataTable_Destroy(&sounds);
}

static void Monsters__MakeNoise(Monsters *monsters, const Monster *monster, MonsterNoise noise) {
    const int    count    = monster->kind->noise_counts[noise];
    const double distance = hypot(monster->walker.x - monsters->hero_x, monster->walker.y - monsters->hero_y);
    if (count == 0 || distance >= HEAR_DISTANCE) {
        return;
    }
    GameSound sound  = monster->kind->noises[noise][Combat_Random(&monsters->noise_random, (uint32_t)count)];
    sound.volume    *= (float)(1 - (distance / HEAR_DISTANCE));
    GameSound_Play(&sound);
}

// Those who do not fight from close by shoot with one of their attacks
static void Monsters__LoadShot(MonsterKind *kind, const DataTable *table, int row) {
    static const char *const columns[] = {"MissA1", "MissA2"};
    for (size_t i = 0; i < sizeof(columns) / sizeof(columns[0]); i++) {
        const int number = DataTable_GetInt(table, row, columns[i]);
        if (DataTable_GetInt(table, row, "IsMelee") == 0 && kind->missile == 0 && number > 0 &&
            number < NO_MISSILE_ROW) {
            DataTable *missiles = Monsters__LoadTable(TABLE_MISSILES);
            const int  missile  = DataTable_FindRow(missiles, "Id", number);
            kind->missile       = number;
            kind->min_shot      = SDL_max(DataTable_GetInt(missiles, missile, "MinDamage"), 1);
            kind->max_shot      = SDL_max(DataTable_GetInt(missiles, missile, "MaxDamage"), kind->min_shot);
            kind->shot_rating =
                SHOT_RATING + (DataTable_GetInt(table, row, i == 0 ? "A1ToHit" : "A2ToHit") * SHOT_ACCURACY);
            kind->shot_mode = i == 0 ? CHARACTER_MODE_ATTACK : CHARACTER_MODE_CAST; // The second attack
            DataTable_Destroy(&missiles);
        }
    }
}

// The same column for another difficulty has the letter behind its name
static const char *Monsters__GetString(const DataTable *table, int row, const char *column, Difficulty difficulty) {
    static const char *const suffixes[DIFFICULTY_COUNT] = {"", "(N)", "(H)"};
    char                     name[32];
    snprintf(name, sizeof(name), "%s%s", column, suffixes[difficulty]);
    const char *result = DataTable_GetString(table, row, name);
    return *result == '\0' ? DataTable_GetString(table, row, column) : result;
}

static int Monsters__GetInt(const DataTable *table, int row, const char *column, Difficulty difficulty) {
    return (int)strtol(Monsters__GetString(table, row, column, difficulty), NULL, 10);
}

// What they shoot is the same in all difficulties, only the monsters get stronger. Our own numbers
static const int shot_factors[DIFFICULTY_COUNT] = {1, 3, 7};

static bool Monsters__ReadKind(MonsterKind *kind, const DataTable *table, int row, const char *palette_name,
                               Difficulty difficulty) {
    const char *token = DataTable_GetString(table, row, "Code");
    HeroLook    looks[MAX_VARIANTS];
    for (uint32_t i = 0; i < MAX_VARIANTS; i++) {
        if (kind->images[i] != NULL) {
            continue; // Shared with another one of its kind
        }
        looks[i] = Character_PickLook(token, DataTable_GetString(table, row, "BaseW"), i);
        for (uint32_t k = 0; k < i && kind->images[i] == NULL; k++) {
            if (memcmp(&looks[k], &looks[i], sizeof(HeroLook)) == 0) {
                kind->images[i] = Character_Clone(kind->images[k]);
            }
        }
        if (kind->images[i] == NULL) {
            kind->images[i] = Character_CreateMonster(token, &looks[i], palette_name);
        }
        if (kind->images[i] == NULL) {
            while (i > 0) {
                Character_Destroy(&kind->images[--i]);
            }
            return false;
        }
    }
    Monsters__SetName(kind, DataTable_GetString(table, row, "Class"));
    const char *name = GameText_Get(DataTable_GetString(table, row, "namco"), "");
    if (name[0] != '\0') {
        snprintf(kind->name, sizeof(kind->name), "%s", name);
    }
    kind->id = row;
    snprintf(kind->treasure, sizeof(kind->treasure), "%s",
             Monsters__GetString(table, row, "TreasureClass1", difficulty));
    // The chance to hit in the table is what the attack rating of the hero is called
    kind->fighter    = (Fighter){.level         = SDL_max(Monsters__GetInt(table, row, "Level", difficulty), 1),
                                 .attack_rating = Monsters__GetInt(table, row, "A1ToHit", difficulty),
                                 .defense       = Monsters__GetInt(table, row, "AC", difficulty),
                                 .min_damage    = Monsters__GetInt(table, row, "A1MinD", difficulty),
                                 .max_damage    = Monsters__GetInt(table, row, "A1MaxD", difficulty),
                                 .min_chance    = BLOW_CHANCE};
    kind->min_life   = SDL_max(Monsters__GetInt(table, row, "MinHP", difficulty), 1);
    kind->max_life   = SDL_max(Monsters__GetInt(table, row, "MaxHP", difficulty), kind->min_life);
    kind->min_group  = SDL_clamp(DataTable_GetInt(table, row, "MinGrp"), 1, MAX_GROUP_SIZE);
    kind->max_group  = SDL_clamp(DataTable_GetInt(table, row, "MaxGrp"), kind->min_group, MAX_GROUP_SIZE);
    kind->experience = Monsters__GetInt(table, row, "Exp", difficulty);
    kind->reach      = ATTACK_DISTANCE + SDL_max(DataTable_GetInt(table, row, "MeleeRng") - 1, 0);
    kind->walk_speed = SDL_max(DataTable_GetInt(table, row, "Velocity"), 1);
    kind->run_speed  = SDL_max(DataTable_GetInt(table, row, "Run"), 1);
    if (DataTable_GetInt(table, row, "ModeRN") != 0) { // The table lets some of them run as slowly as they walk
        kind->run_speed = SDL_max(kind->run_speed, kind->walk_speed * RUN_FACTOR);
    }
    kind->coward = strcmp(DataTable_GetString(table, row, "Type"), "Fallen") == 0;
    kind->shaman = strcmp(DataTable_GetString(table, row, "Type"), "FallenShaman") == 0;
    kind->demon  = DataTable_GetInt(table, row, "eDemon") != 0;
    kind->undead = DataTable_GetInt(table, row, "eLUndead") != 0 || DataTable_GetInt(table, row, "eHUndead") != 0;
    kind->light  = DataTable_GetInt(table, row, "Light");
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        kind->resistances[i] = Monsters__GetInt(table, row, resistance_columns[i], difficulty);
    }
    Monsters__LoadShot(kind, table, row);
    kind->min_shot   *= shot_factors[difficulty];
    kind->max_shot   *= shot_factors[difficulty];
    const bool raven  = strcmp(DataTable_GetString(table, row, "Class"), RAVEN_CLASS) == 0;
    Monsters__LoadNoises(kind, raven ? RAVEN_VOICE : DataTable_GetString(table, row, "Type"));
    return true;
}

// The numbers of the expansion start again below the line that divides the table
static int Monsters__FindRow(const DataTable *table, int id, bool expansion) {
    const int line = DataTable_FindRowByText(table, "Class", "Expansion");
    if (!expansion || line == DATA_TABLE_NOT_FOUND) {
        return DataTable_FindRow(table, "PopulateId", id);
    }
    for (int row = line + 1; row < DataTable_GetRowCount(table); row++) {
        if (*DataTable_GetString(table, row, "PopulateId") != '\0' &&
            DataTable_GetInt(table, row, "PopulateId") == id) {
            return row;
        }
    }
    return DATA_TABLE_NOT_FOUND;
}

static void Monsters__LoadKind(Monsters *monsters, const DataTable *table, int id, bool expansion,
                               const char *palette_name) {
    const int row = Monsters__FindRow(table, id, expansion);
    if (row == DATA_TABLE_NOT_FOUND || monsters->kind_count >= MAX_KINDS) {
        LOG_WARN("Unknown monster %d", id);
        return;
    }
    monsters->kind_count +=
        Monsters__ReadKind(&monsters->kinds[monsters->kind_count], table, row, palette_name, monsters->difficulty);
}

// The table of levels knows the crows only. Their nests are in the same order as they are.
static void Monsters__LoadNest(Monsters *monsters, const DataTable *table, const char *palette_name) {
    const int crows = DataTable_FindRowByText(table, "Type", CROW_TYPE);
    const int nests = DataTable_FindRowByText(table, "Type", NEST_TYPE);
    for (int i = 0; i < monsters->kind_count && monsters->kind_count < MAX_KINDS; i++) {
        if (strcmp(DataTable_GetString(table, monsters->kinds[i].id, "Type"), CROW_TYPE) != 0 || nests < 0) {
            continue;
        }
        const int    row  = nests + monsters->kinds[i].id - crows;
        MonsterKind *nest = &monsters->kinds[monsters->kind_count];
        if (strcmp(DataTable_GetString(table, row, "Type"), NEST_TYPE) == 0 &&
            Monsters__ReadKind(nest, table, row, palette_name, monsters->difficulty)) {
            nest->nest            = true;
            monsters->called_kind = i;
            monsters->kind_count++;
            monsters->follower_kinds++;
        }
        return;
    }
}

static bool Monsters__IsFarFromTown(const LevelMap *map, int x, int y) {
    for (int i = 0; i < 9; i++) {
        const int offset_x = ((i % 3) - 1) * TOWN_DISTANCE;
        const int offset_y = ((i / 3) - 1) * TOWN_DISTANCE;
        if (LevelMap_IsTownAt(map, x + offset_x, y + offset_y)) {
            return false;
        }
    }
    return true;
}

static void Monsters__Add(Monsters *monsters, const MonsterKind *kind, PathPoint cell) {
    Monster *monster = &monsters->monsters[monsters->count++];
    *monster         = (Monster){.kind = kind, .home = cell, .raising = NOBODY, .side = NOBODY};
    Walker_Place(&monster->walker, cell);
    monster->max_life   = Monsters__Random(monsters, kind->min_life, kind->max_life);
    monster->life       = monster->max_life;
    monster->character  = Character_Clone(kind->images[Monsters__Random(monsters, 0, MAX_VARIANTS - 1)]);
    monster->think_time = (uint32_t)Monsters__Random(monsters, 0, IDLE_PAUSE);
    Character_LookAt(monster->character, Monsters__Random(monsters, -5, 5), Monsters__Random(monsters, -5, 5));
    Character_Update(monster->character, (uint64_t)Monsters__Random(monsters, 0, 1000)); // Do not move in step
}

// Adds a leader and others of possibly another kind around it
static void Monsters__AddGroup(Monsters *monsters, const MonsterKind *leader, const MonsterKind *others, int size,
                               PathPoint center, const PathGrid *grid, const bool *reachable) {
    Monsters__Add(monsters, leader, center);
    for (int added = 1, attempt = 0; added < size && attempt < 30; attempt++) {
        const PathPoint cell = {center.x + Monsters__Random(monsters, -GROUP_RADIUS, GROUP_RADIUS),
                                center.y + Monsters__Random(monsters, -GROUP_RADIUS, GROUP_RADIUS)};
        if (!PathFinder_IsBlocked(grid, cell.x, cell.y) && reachable[(cell.y * grid->width) + cell.x]) {
            Monsters__Add(monsters, others, cell);
            added++;
        }
    }
}

// Larger levels have more monsters
static void Monsters__Spawn(Monsters *monsters, PathPoint start, int density) {
    const PathGrid grid      = LevelMap_GetCollision(monsters->map);
    bool          *reachable = LevelMap_FindReachable(monsters->map, start);
    int64_t        open      = 0;
    FAIL_IF_NULL(reachable);
    for (int i = 0; i < grid.width * grid.height; i++) {
        open += reachable[i] && !LevelMap_IsTownAt(monsters->map, i % grid.width, i / grid.width);
    }
    const MonsterKind *crow        = monsters->called_kind == NOBODY ? NULL : &monsters->kinds[monsters->called_kind];
    const int          group_count = (int)SDL_clamp(open * density / DENSITY_UNIT, 1, MAX_GROUPS);
    int                groups      = 0;
    for (int i = 0; i < SPAWN_ATTEMPTS && groups < group_count; i++) {
        const PathPoint center = {Monsters__Random(monsters, 0, grid.width - 1),
                                  Monsters__Random(monsters, 0, grid.height - 1)};
        if (!reachable[(center.y * grid.width) + center.x] ||
            hypot(center.x - start.x, center.y - start.y) < START_DISTANCE ||
            !Monsters__IsFarFromTown(monsters->map, center.x, center.y)) {
            continue;
        }
        const MonsterKind *kind =
            &monsters->kinds[Monsters__Random(monsters, 0, monsters->kind_count - monsters->follower_kinds - 1)];
        const MonsterKind *others = kind;
        int                size   = Monsters__Random(monsters, kind->min_group, kind->max_group);
        for (int k = 0; kind->shaman && k < monsters->kind_count; k++) {
            if (monsters->kinds[k].coward) {
                others = &monsters->kinds[k];
                size   = 1 + Monsters__Random(monsters, MIN_FOLLOWERS, MAX_FOLLOWERS);
                break;
            }
        }
        for (int k = 0; kind == crow && k < monsters->kind_count; k++) {
            if (monsters->kinds[k].nest) {
                kind = &monsters->kinds[k];
                size = 1 + Monsters__Random(monsters, 1, NEST_GUARDS);
            }
        }
        Monsters__AddGroup(monsters, kind, others, size, center, &grid, reachable);
        groups++;
    }
    free(reachable);
}

Monsters *Monsters_Create(const LevelMap *map, int level_id, PathPoint start, const char *palette_name, uint32_t seed,
                          Difficulty difficulty) {
    Monsters *result = calloc(1, sizeof(Monsters));
    FAIL_IF_NULL(result);
    result->map          = map;
    result->palette_name = palette_name;
    result->difficulty   = difficulty;
    result->random       = seed;
    result->called_kind  = NOBODY;
    result->strange_row  = NOBODY;
    result->monsters     = calloc((size_t)MAX_MONSTERS, sizeof(Monster));
    FAIL_IF_NULL(result->monsters);

    DataTable *levels = Monsters__LoadTable(TABLE_LEVELS);
    DataTable *table  = Monsters__LoadTable(TABLE_MONSTERS);
    const int  level  = DataTable_FindRow(levels, "Id", level_id);
    const int  kinds  = DataTable_GetInt(levels, level, "Mtot");
    for (int i = 1; i <= SDL_min(kinds, MAX_KINDS); i++) {
        char column[8];
        snprintf(column, sizeof(column), "M%d", i);
        Monsters__LoadKind(result, table, DataTable_GetInt(levels, level, column), level_id >= FIRST_EXPANSION_LEVEL,
                           palette_name);
    }
    // Our crypts are smaller than the numbers of the table are made for
    const int least   = LevelMap_IsCrypt(map) ? CRYPT_DENSITY : (level_id == LEVEL_ID_FOOTHILLS ? SIEGE_DENSITY : 0);
    const int density = SDL_max(DataTable_GetInt(levels, level, "MonDen"), least);
    bool      shaman  = false;
    bool      fallen  = false;
    for (int i = 0; i < result->kind_count; i++) {
        shaman |= result->kinds[i].shaman;
        fallen |= result->kinds[i].coward;
    }
    if (shaman && !fallen) {
        const int row = DataTable_FindRowByText(table, "Type", "Fallen"); // The weakest ones come first
        Monsters__LoadKind(result, table, DataTable_GetInt(table, row, "PopulateId"), false, palette_name);
        result->follower_kinds = 1;
    }
    Monsters__LoadNest(result, table, palette_name);
    DataTable *sounds   = GameSound_LoadTable();
    result->call_sound  = GameSound_Find(sounds, NEST_SOUND);
    result->raise_sound = GameSound_Find(sounds, "ESOUND_FALLENSHAMAN_RESURRECT");
    DataTable_Destroy(&sounds);
    DataTable_Destroy(&table);
    DataTable_Destroy(&levels);
    if (result->kind_count > 0) {
        Monsters__Spawn(result, start, density);
    }
    LOG_INFO("%d monsters created", (int)result->count);
    return result;
}

static MonsterKind *Monsters__CopyKind(Monsters *monsters, const MonsterKind *source) {
    MonsterKind *result = &monsters->kinds[monsters->kind_count++];
    *result             = *source;
    for (int i = 0; i < MAX_VARIANTS; i++) {
        result->images[i] = Character_Clone(source->images[i]);
    }
    return result;
}

int Monsters_AddUnique(Monsters *monsters, const char *name, PathPoint start, const PathPoint *home) {
    DataTable         *uniques = Monsters__LoadTable(TABLE_UNIQUE_MONSTERS);
    const int          row     = DataTable_FindRowByText(uniques, "Name", name);
    const bool         later   = DataTable_GetInt(uniques, row, "EClass") != 0;
    int                id      = DataTable_GetInt(uniques, row, "Class");
    const int          minions = SDL_clamp(DataTable_GetInt(uniques, row, "MinGrp"), 0, MAX_GROUP_SIZE - 1);
    const MonsterKind *source  = NULL;
    DataTable_Destroy(&uniques);
    if (later) {
        DataTable *all = Monsters__LoadTable(TABLE_MONSTERS);
        id             = Monsters__FindRow(all, id, true);
        DataTable_Destroy(&all);
    }
    for (int i = 0; i < monsters->kind_count && source == NULL; i++) {
        source = monsters->kinds[i].id == id ? &monsters->kinds[i] : NULL;
    }
    if (source == NULL && row != DATA_TABLE_NOT_FOUND && monsters->kind_count < MAX_KINDS) {
        DataTable   *all  = Monsters__LoadTable(TABLE_MONSTERS);
        MonsterKind *kind = &monsters->kinds[monsters->kind_count];
        if (Monsters__ReadKind(kind, all, id, monsters->palette_name, monsters->difficulty)) {
            monsters->kind_count++;
            source = kind;
        }
        DataTable_Destroy(&all);
    }
    if (row == DATA_TABLE_NOT_FOUND || source == NULL || monsters->kind_count + 2 > MAX_KINDS ||
        monsters->count + MAX_GROUP_SIZE > (size_t)MAX_MONSTERS) {
        LOG_ERROR("Unique monster '%s' cannot be created", name);
        return NOBODY;
    }

    // Shamans have others around them
    const MonsterKind *friends = source;
    for (int i = 0; source->shaman && i < monsters->kind_count; i++) {
        friends = monsters->kinds[i].coward ? &monsters->kinds[i] : friends;
    }
    MonsterKind *minion  = Monsters__CopyKind(monsters, friends);
    minion->min_life    *= MINION_LIFE;
    minion->max_life    *= MINION_LIFE;
    minion->experience  *= MINION_EXPERIENCE;
    MonsterKind *leader  = Monsters__CopyKind(monsters, source);
    DataTable   *table   = Monsters__LoadTable(TABLE_MONSTERS);
    snprintf(leader->name, sizeof(leader->name), "%s", GameText_Get(name, name));
    snprintf(leader->treasure, sizeof(leader->treasure), "%s",
             Monsters__GetString(table, id, "TreasureClass3", monsters->difficulty));
    DataTable_Destroy(&table);
    leader->unique              = true;
    leader->min_life            = source->max_life * UNIQUE_LIFE;
    leader->max_life            = leader->min_life;
    leader->experience         *= UNIQUE_EXPERIENCE;
    leader->fighter.level      += UNIQUE_LEVELS;
    leader->fighter.min_damage *= UNIQUE_DAMAGE;
    leader->fighter.max_damage *= UNIQUE_DAMAGE;

    const PathGrid grid      = LevelMap_GetCollision(monsters->map);
    bool          *reachable = LevelMap_FindReachable(monsters->map, start);
    FAIL_IF_NULL(reachable);
    PathPoint place    = start;
    double    distance = 0;
    for (int i = 0; i < UNIQUE_ATTEMPTS; i++) {
        PathPoint cell = {Monsters__Random(monsters, 0, grid.width - 1),
                          Monsters__Random(monsters, 0, grid.height - 1)};
        if (home != NULL) {
            cell = (PathPoint){home->x + Monsters__Random(monsters, -HOME_RADIUS, HOME_RADIUS),
                               home->y + Monsters__Random(monsters, -HOME_RADIUS, HOME_RADIUS)};
        }
        const double far = hypot(cell.x - start.x, cell.y - start.y);
        if (far > distance && !PathFinder_IsBlocked(&grid, cell.x, cell.y) &&
            reachable[(cell.y * grid.width) + cell.x]) {
            place    = cell;
            distance = far;
        }
    }
    const int first = (int)monsters->count; // The leader
    Monsters__AddGroup(monsters, leader, minion, 1 + minions, place, &grid, reachable);
    free(reachable);
    return first < (int)monsters->count ? first : NOBODY;
}

static void Monsters__PrepareRaven(Monsters *monsters, MonsterKind *kind) {
    monsters->called_kind = NOBODY;
    for (int i = 0; i < monsters->kind_count - 1; i++) {
        if (monsters->kinds[i].undead && Character_HasMode(monsters->kinds[i].images[0], CHARACTER_MODE_SPAWN)) {
            monsters->called_kind = i; // The last ones are the zombies
        }
    }
    DataTable *missiles = Monsters__LoadTable(TABLE_MISSILES);
    const int  fire     = DataTable_FindRowByText(missiles, "Missile", RAVEN_FIRE);
    kind->fire          = DataTable_GetInt(missiles, fire, "Id");
    kind->min_fire      = DataTable_GetInt(missiles, fire, "EMin");
    kind->max_fire      = SDL_max(DataTable_GetInt(missiles, fire, "Emax"), kind->min_fire);
    DataTable_Destroy(&missiles);
    DataTable *sounds     = GameSound_LoadTable();
    monsters->call_sound  = GameSound_Find(sounds, RAVEN_CALL);
    monsters->taunt_sound = GameSound_Find(sounds, RAVEN_TAUNT);
    DataTable_Destroy(&sounds);
    snprintf(kind->treasure, sizeof(kind->treasure), "%s", RAVEN_TREASURE);
    kind->raven     = true;
    kind->min_life *= RAVEN_LIFE;
    kind->max_life *= RAVEN_LIFE;
}

int Monsters_AddBoss(Monsters *monsters, const char *name, PathPoint home) {
    const PathGrid grid   = LevelMap_GetCollision(monsters->map);
    DataTable     *table  = Monsters__LoadTable(TABLE_MONSTERS);
    const int      row    = DataTable_FindRowByText(table, "Class", name);
    MonsterKind   *kind   = &monsters->kinds[monsters->kind_count];
    const bool     loaded = row != DATA_TABLE_NOT_FOUND && monsters->kind_count < MAX_KINDS &&
                        monsters->count < (size_t)MAX_MONSTERS &&
                        Monsters__ReadKind(kind, table, row, monsters->palette_name, monsters->difficulty);
    DataTable_Destroy(&table);
    if (!loaded) {
        LOG_ERROR("'%s' cannot be created", name);
        return NOBODY;
    }
    monsters->kind_count++;
    kind->unique = true;
    if (strncmp(name, ANCIENT_CLASS, strlen(ANCIENT_CLASS)) == 0) {
        kind->min_life           *= ANCIENT_LIFE;
        kind->max_life           *= ANCIENT_LIFE;
        kind->fighter.min_damage *= ANCIENT_DAMAGE;
        kind->fighter.max_damage *= ANCIENT_DAMAGE;
    }
    if (strcmp(name, TRAITOR_CLASS) == 0) {
        kind->min_life *= TRAITOR_LIFE;
        kind->max_life *= TRAITOR_LIFE;
    }
    if (strcmp(name, RAVEN_CLASS) == 0) {
        Monsters__PrepareRaven(monsters, kind);
    }

    PathPoint place = home;
    for (int i = 0; i < UNIQUE_ATTEMPTS && PathFinder_IsBlocked(&grid, place.x, place.y); i++) {
        place = (PathPoint){home.x + Monsters__Random(monsters, -GROUP_RADIUS, GROUP_RADIUS),
                            home.y + Monsters__Random(monsters, -GROUP_RADIUS, GROUP_RADIUS)};
    }
    Monsters__Add(monsters, kind, place);
    return (int)monsters->count - 1;
}

void Monsters_AddMachine(Monsters *monsters, const char *name, PathPoint cell) {
    DataTable   *table = Monsters__LoadTable(TABLE_MONSTERS);
    const int    row   = DataTable_FindRowByText(table, "Class", name);
    MonsterKind *kind  = NULL;
    for (int i = 0; i < monsters->kind_count; i++) {
        kind = monsters->kinds[i].machine && monsters->kinds[i].id == row ? &monsters->kinds[i] : kind;
    }
    if (kind == NULL && row != DATA_TABLE_NOT_FOUND && monsters->kind_count < MAX_KINDS) {
        MonsterKind *next = &monsters->kinds[monsters->kind_count];
        if (Monsters__ReadKind(next, table, row, monsters->palette_name, monsters->difficulty)) {
            next->machine     = true;
            next->missile     = MACHINE_MISSILE;
            next->min_shot    = MACHINE_DAMAGE * shot_factors[monsters->difficulty];
            next->max_shot    = next->min_shot * 2;
            next->shot_rating = SHOT_RATING + (next->fighter.level * SHOT_ACCURACY);
            monsters->kind_count++;
            kind = next;
        }
    }
    DataTable_Destroy(&table);
    if (kind != NULL && monsters->count < (size_t)MAX_MONSTERS) {
        Monsters__Add(monsters, kind, cell);
    }
}

int Monsters_CountAlive(const Monsters *monsters) {
    int result = 0;
    for (size_t i = 0; i < monsters->count; i++) {
        result += Monsters_IsAlive(monsters, (int)i);
    }
    return result;
}

void Monsters_Destroy(Monsters **monsters) {
    if (*monsters == NULL) {
        return;
    }
    Monsters_DismissAllies(*monsters);
    Monsters_DismissGuests(*monsters, NOBODY);
    for (size_t i = 0; i < (*monsters)->count; i++) {
        Walker_Stop(&(*monsters)->monsters[i].walker);
        Character_Destroy(&(*monsters)->monsters[i].character);
    }
    for (int i = 0; i < (*monsters)->kind_count; i++) {
        for (int variant = 0; variant < MAX_VARIANTS; variant++) {
            Character_Destroy(&(*monsters)->kinds[i].images[variant]);
        }
    }
    free((*monsters)->monsters);
    free(*monsters);
    *monsters = NULL;
}

// How strong a curse or an aura on a monster is, in percent, or zero
static int Monsters__GetCurse(const Monster *monster, Curse curse) {
    if (monster->curse == curse) {
        return monster->curse_percent;
    }
    return monster->aura == curse ? monster->aura_percent : 0;
}

// What is left of the damage that a cursed monster does
static int Monsters__Weaken(const Monster *monster, int damage) {
    const Curse weak[] = {CURSE_WEAKEN, CURSE_DECREPIFY, CURSE_TAUNT, CURSE_BATTLE_CRY};
    for (size_t i = 0; i < sizeof(weak) / sizeof(weak[0]); i++) {
        damage = damage * (100 - Monsters__GetCurse(monster, weak[i])) / 100;
    }
    return damage;
}

static bool Monsters__IsTraitor(const Monster *monster) {
    return Monsters__GetCurse(monster, CURSE_CONFUSE) > 0 || Monsters__GetCurse(monster, CURSE_CONVERT) > 0;
}

static void Monsters__SetState(Monster *monster, MonsterState state) {
    monster->state      = state;
    monster->think_time = 0;
    monster->circling   = false;
    if (state != MONSTER_STATE_CHASE) {
        Walker_Stop(&monster->walker);
    }
}

static double Monsters__GetDistance(const Monster *monster, double x, double y) {
    return hypot(x - monster->walker.x, y - monster->walker.y);
}

// In caves it is too dark to see everything in the window
static bool Monsters__CanSee(const Monsters *monsters, const Monster *monster, double x, double y) {
    double from_x;
    double from_y;
    double to_x;
    double to_y;
    LevelMap_SubtileToWorld(monster->walker.x, monster->walker.y, &from_x, &from_y);
    LevelMap_SubtileToWorld(x, y, &to_x, &to_y);
    return Monsters__GetDistance(monster, x, y) < SIGHT_DISTANCE ||
           (!LevelMap_IsCave(monsters->map) && fabs(to_x - from_x) < VIEW_WIDTH && fabs(to_y - from_y) < VIEW_HEIGHT);
}

// Walks to a free cell around a point, or to the point itself if there is an obstacle
static void Monsters__GoNear(Monsters *monsters, Monster *monster, const PathGrid *grid, double x, double y,
                             int radius) {
    const PathPoint center = {(int)floor(x), (int)floor(y)};
    PathPoint       target = {center.x + Monsters__Random(monsters, -radius, radius),
                              center.y + Monsters__Random(monsters, -radius, radius)};
    if (PathFinder_IsBlocked(grid, target.x, target.y)) {
        target = center;
    }
    if (!PathFinder_IsBlocked(grid, target.x, target.y)) {
        Walker_GoTo(&monster->walker, grid, target);
    }
}

// Whether another monster stands in the same place and is closer to the hero
static bool Monsters__IsCrowded(const Monsters *monsters, const Monster *monster, double hero_x, double hero_y) {
    const double distance = Monsters__GetDistance(monster, hero_x, hero_y);
    for (size_t i = 0; i < monsters->count; i++) {
        const Monster *other = &monsters->monsters[i];
        if (other != monster && other->state < MONSTER_STATE_DYING &&
            Monsters__GetDistance(other, monster->walker.x, monster->walker.y) < CROWD_DISTANCE &&
            Monsters__GetDistance(other, hero_x, hero_y) < distance) {
            return true;
        }
    }
    return false;
}

// Finds a dead friend that a shaman can raise
static int Monsters__FindFallen(const Monsters *monsters, const Monster *shaman) {
    int    result   = NOBODY;
    double shortest = RAISE_DISTANCE;
    for (int i = 0; i < (int)monsters->count; i++) {
        const Monster *monster  = &monsters->monsters[i];
        const double   distance = Monsters__GetDistance(monster, shaman->walker.x, shaman->walker.y);
        if (monster->kind->coward && monster->state == MONSTER_STATE_DEAD && !monster->used && distance < shortest) {
            result   = i;
            shortest = distance;
        }
    }
    return result;
}

static void Monsters__Raise(Monsters *monsters, int index) {
    Monster *monster = index == NOBODY ? NULL : &monsters->monsters[index];
    if (monster == NULL || monster->state != MONSTER_STATE_DEAD || monster->used) {
        return; // Somebody else was faster
    }
    monster->life        = monster->max_life;
    monster->raised      = true;
    monster->flee_time   = 0;
    monster->stun_time   = 0;
    monster->chill_time  = 0;
    monster->curse       = CURSE_NONE;
    monster->poison_time = 0;
    Character_SetMode(monster->character, CHARACTER_MODE_NEUTRAL);
    Monsters__SetState(monster, MONSTER_STATE_CHASE);
    GameSound_Play(&monsters->raise_sound);
}

static int Monsters__CountCalled(const Monsters *monsters) {
    int result = 0;
    for (size_t i = 0; i < monsters->count; i++) {
        result += monsters->monsters[i].called && monsters->monsters[i].state < MONSTER_STATE_DYING;
    }
    return result;
}

// Somebody comes out of the ground close to the one who calls
static void Monsters__CallDead(Monsters *monsters, const Monster *caller) {
    const PathGrid grid = LevelMap_GetCollision(monsters->map);
    for (int i = 0; i < PLACE_ATTEMPTS && monsters->count < (size_t)MAX_MONSTERS; i++) {
        const PathPoint cell = {
            (int)floor(caller->walker.x) + Monsters__Random(monsters, -CALL_DISTANCE, CALL_DISTANCE),
            (int)floor(caller->walker.y) + Monsters__Random(monsters, -CALL_DISTANCE, CALL_DISTANCE)};
        if (PathFinder_IsBlocked(&grid, cell.x, cell.y) || !Walker_IsWayFree(&caller->walker, &grid, cell)) {
            continue;
        }
        Monsters__Add(monsters, &monsters->kinds[monsters->called_kind], cell);
        Monster *monster = &monsters->monsters[monsters->count - 1];
        monster->called  = true;
        if (caller->kind->nest) {
            monster->state = MONSTER_STATE_CHASE;
        } else {
            monster->raised = true;
            monster->state  = MONSTER_STATE_APPEARING;
            Character_Play(monster->character, CHARACTER_MODE_SPAWN);
        }
        monsters->called_count++;
        GameSound_Play(&monsters->call_sound);
        return;
    }
}

// The target is the hero or an ally, the position is where it stands
static void Monsters__Shoot(Monsters *monsters, const Monster *monster, const Fighter *target, double x, double y) {
    const MonsterKind *kind    = monster->kind;
    Fighter            fighter = kind->fighter;
    int                damage;
    int                missile = kind->shaman ? 0 : kind->missile;
    if (kind->raven && Monsters__Random(monsters, 1, RAVEN_FIRE_ODDS) == 1) {
        damage  = Monsters__Random(monsters, kind->min_fire, kind->max_fire);
        missile = kind->fire;
    } else if (kind->shaman) {
        damage = SDL_max(Monsters__Random(monsters, fighter.min_damage, fighter.max_damage) * SPELL_DAMAGE, 1);
    } else {
        Fighter aim            = *target;
        aim.dodge              = target->avoid;
        aim.defense           += target->missile_defense;
        fighter.min_damage     = kind->min_shot;
        fighter.max_damage     = kind->max_shot;
        fighter.attack_rating  = kind->shot_rating;
        fighter.min_chance     = SHOT_CHANCE;
        damage                 = Combat_Strike(&fighter, &aim, &monsters->random);
    }
    damage = Monsters__Weaken(monster, damage);
    if (monsters->shot_count < MAX_SHOTS) {
        monsters->shots[monsters->shot_count++] = (MonsterShot){
            monster->walker.x, monster->walker.y, x - monster->walker.x, y - monster->walker.y, damage, missile};
    }
}

// Raising friends is more important than the target. Returns false if there is nothing to do.
static bool Monsters__StartShot(Monsters *monsters, Monster *monster, double target_x, double target_y) {
    const PathGrid cover    = LevelMap_GetCover(monsters->map);
    const double   distance = Monsters__GetDistance(monster, target_x, target_y);
    const bool     shaman   = monster->kind->shaman;
    if (Monsters__GetCurse(monster, CURSE_TAUNT) > 0 || (!shaman && monster->kind->missile == 0) ||
        monster->attack_time > 0 || distance > LOSE_DISTANCE) {
        return false;
    }
    const PathPoint target = {(int)floor(target_x), (int)floor(target_y)};
    double          x      = target_x;
    double          y      = target_y;
    monster->raising       = shaman ? Monsters__FindFallen(monsters, monster) : NOBODY;
    if (monster->raising != NOBODY) {
        x = monsters->monsters[monster->raising].walker.x;
        y = monsters->monsters[monster->raising].walker.y;
    } else if (distance > SPELL_DISTANCE || !Walker_IsWayFree(&monster->walker, &cover, target)) {
        return false;
    }
    Monsters__SetState(monster, MONSTER_STATE_ATTACK);
    monster->casting = true;
    monster->calling = monster->kind->raven && monster->call_time == 0 && monsters->called_kind != NOBODY &&
                       monsters->called_count < CALL_LIMIT && Monsters__CountCalled(monsters) < MAX_CALLED;
    Character_LookAt(monster->character, x - monster->walker.x, y - monster->walker.y);
    if (monster->calling && Character_HasMode(monster->character, CHARACTER_MODE_SPAWN)) {
        Character_Play(monster->character, CHARACTER_MODE_SPAWN); // Hers is a spell
    } else {
        Character_Play(monster->character, shaman ? CHARACTER_MODE_CAST : monster->kind->shot_mode);
    }
    if (!shaman) {
        Monsters__MakeNoise(monsters, monster, NOISE_ATTACK);
    }
    return true;
}

// Whether somebody fights at close range for a place next to the target
static bool Monsters__IsAttacker(const Monster *monster) {
    return (monster->state == MONSTER_STATE_CHASE || monster->state == MONSTER_STATE_ATTACK ||
            monster->state == MONSTER_STATE_HIT) &&
           !monster->kind->raven && !monster->kind->nest && !monster->kind->shaman && monster->kind->missile == 0;
}

// Attacks from a side where there is still room. Returns false if the way around is blocked.
static bool Monsters__Surround(Monsters *monsters, Monster *monster, const PathGrid *grid, double x, double y) {
    int taken[TACTICS_SIDES] = {0};
    for (size_t i = 0; i < monsters->count; i++) {
        const Monster *other = &monsters->monsters[i];
        if (other != monster && other->side != NOBODY && Monsters__IsAttacker(other) &&
            Monsters__GetDistance(other, x, y) < SURROUND_SIGHT) {
            taken[other->side]++;
        }
    }
    const int          own    = Tactics_GetSide(monster->walker.x - x, monster->walker.y - y);
    const int          side   = Tactics_ChooseSide(own, taken);
    const TacticsPoint target = {x, y};
    const TacticsPoint step  = Tactics_GetStep(target, own, side, SURROUND_CLOSE, monster->kind->reach + SURROUND_ROOM);
    const PathPoint    cell  = {(int)floor(step.x), (int)floor(step.y)};
    const Walker       there = {.x = cell.x + 0.5, .y = cell.y + 0.5};
    monster->side            = side;
    monster->circling        = false;
    if (PathFinder_IsBlocked(grid, cell.x, cell.y) ||
        !Walker_IsWayFree(&there, grid, (PathPoint){(int)floor(x), (int)floor(y)})) {
        monster->side = own;
        return false;
    }
    monster->circling = side != own;
    Walker_GoTo(&monster->walker, grid, cell);
    return true;
}

// Friends nearby that do not know of the enemy yet come, too, but not all at once
static void Monsters__Alarm(Monsters *monsters, Monster *monster) {
    const PathGrid cover = LevelMap_GetCover(monsters->map);
    if (monster->warned) {
        return;
    }
    monster->warned = true;
    for (size_t i = 0; i < monsters->count; i++) {
        Monster *friend      = &monsters->monsters[i];
        const PathPoint cell = {(int)floor(friend->walker.x), (int)floor(friend->walker.y)};
        if (friend->state == MONSTER_STATE_IDLE && !Monsters__IsTraitor(friend) &&
            Monsters__GetDistance(monster, friend->walker.x, friend->walker.y) < ALARM_DISTANCE &&
            Walker_IsWayFree(&monster->walker, &cover, cell)) {
            Monsters__SetState(friend, MONSTER_STATE_CHASE);
            friend->warned     = true; // Or all of the level would come
            friend->think_time = (uint32_t)Monsters__Random(monsters, THINK_TIME / 2, THINK_TIME * 2);
        }
    }
}

// The nearest friend that is further away from the enemy, or NULL
static const Monster *Monsters__FindFriend(const Monsters *monsters, const Monster *monster, double x, double y) {
    const Monster *result   = NULL;
    double         shortest = FRIEND_SIGHT;
    const double   danger   = Monsters__GetDistance(monster, x, y);
    for (size_t i = 0; i < monsters->count; i++) {
        const Monster *friend = &monsters->monsters[i];
        const double distance = Monsters__GetDistance(monster, friend->walker.x, friend->walker.y);
        if (friend != monster && friend->state < MONSTER_STATE_DYING && friend->state != MONSTER_STATE_FLEE &&
            distance < shortest && distance > ALARM_DISTANCE / 2.0 &&
            Monsters__GetDistance(friend, x, y) > danger + (distance / 2)) {
            result   = friend;
            shortest = distance;
        }
    }
    return result;
}

static void Monsters__Think(Monsters *monsters, Monster *monster, const PathGrid *grid, bool has_hero, double hero_x,
                            double hero_y) {
    const double distance = Monsters__GetDistance(monster, hero_x, hero_y);
    if (monster->state == MONSTER_STATE_FLEE) {
        const Monster *friend = monster->gave_up ? Monsters__FindFriend(monsters, monster, hero_x, hero_y) : NULL;
        if (friend != NULL && monster->walker.path == NULL) {
            Monsters__GoNear(monsters, monster, grid, friend->walker.x, friend->walker.y, 1);
        } else if (monster->walker.path == NULL && distance > 0) {
            const double x = monster->walker.x + ((monster->walker.x - hero_x) * FLEE_DISTANCE / distance);
            const double y = monster->walker.y + ((monster->walker.y - hero_y) * FLEE_DISTANCE / distance);
            Monsters__GoNear(monsters, monster, grid, x, y, WANDER_RADIUS);
        }
        monster->think_time = THINK_TIME;
        return;
    }
    if (has_hero && (monster->state == MONSTER_STATE_CHASE ? distance < LOSE_DISTANCE
                                                           : Monsters__CanSee(monsters, monster, hero_x, hero_y))) {
        monster->state       = MONSTER_STATE_CHASE;
        const PathGrid cover = LevelMap_GetCover(monsters->map);
        Monsters__Alarm(monsters, monster);
        if (monster->kind->raven) {
            GameSound_Play(&monsters->taunt_sound);
            monsters->taunt_sound = (GameSound){0};
            // Around the hero, but not too close and never far away
            const double part = distance > 0 ? RAVEN_DISTANCE / distance : 0;
            Monsters__GoNear(monsters, monster, grid, hero_x + ((monster->walker.x - hero_x) * part),
                             hero_y + ((monster->walker.y - hero_y) * part), RAVEN_STEP);
            monster->think_time = RAVEN_PAUSE;
            return;
        }
        const bool shooter = monster->kind->shaman || monster->kind->missile > 0;
        if (shooter && distance < RETREAT_NEAR && monster->retreat_time == 0) {
            monster->retreat_time = RETREAT_PAUSE;
            monster->flee_time    = RETREAT_TIME;
            Monsters__SetState(monster, MONSTER_STATE_FLEE);
            return;
        }
        if (shooter && distance < KEEP_DISTANCE &&
            Walker_IsWayFree(&monster->walker, &cover, (PathPoint){(int)floor(hero_x), (int)floor(hero_y)})) {
            Walker_Stop(&monster->walker);
            monster->think_time = THINK_TIME;
            return;
        }
        monster->think_time = THINK_TIME + (uint32_t)Monsters__Random(monsters, 0, THINK_TIME);
        if (!shooter && distance < SURROUND_SIGHT && Monsters__Surround(monsters, monster, grid, hero_x, hero_y)) {
            return;
        }
        monster->side     = NOBODY;
        monster->circling = false;
        // Do not all go to the same place
        Monsters__GoNear(monsters, monster, grid, hero_x, hero_y, distance > monster->kind->reach ? 1 : 0);
        return;
    }
    if (monster->state == MONSTER_STATE_CHASE) {
        Monsters__SetState(monster, MONSTER_STATE_IDLE);
    } else {
        Monsters__GoNear(monsters, monster, grid, monster->home.x, monster->home.y, WANDER_RADIUS);
    }
    monster->think_time = IDLE_PAUSE + (uint32_t)Monsters__Random(monsters, 0, IDLE_PAUSE * 2);
}

static void Monsters__Walk(Monsters *monsters, Monster *monster, uint64_t delta, double hero_x, double hero_y) {
    const bool   hurry   = monster->state != MONSTER_STATE_IDLE;
    const double speed   = hurry ? monster->kind->run_speed : monster->kind->walk_speed;
    const double old_x   = monster->walker.x;
    const double old_y   = monster->walker.y;
    double       move_x  = 0;
    double       move_y  = 0;
    bool         walking = false;
    if (monster->state != MONSTER_STATE_CHASE || monster->circling ||
        !Monsters__IsCrowded(monsters, monster, hero_x, hero_y)) {
        walking = Walker_Move(&monster->walker, speed * (double)delta / 1000.0, &move_x, &move_y);
    }
    if (LevelMap_IsTownAt(monsters->map, monster->walker.x, monster->walker.y)) {
        Walker_Stop(&monster->walker);
        monster->walker.x = old_x;
        monster->walker.y = old_y;
        walking           = false;
    }
    Character_LookAt(monster->character, move_x, move_y);
    const CharacterMode fast =
        Character_HasMode(monster->character, CHARACTER_MODE_RUN) ? CHARACTER_MODE_RUN : CHARACTER_MODE_WALK;
    Character_SetMode(monster->character, !walking ? CHARACTER_MODE_NEUTRAL : (hurry ? fast : CHARACTER_MODE_WALK));
}

static void Monsters__UpdateColor(const Monster *monster) {
    static const uint8_t curse_colors[][3] = {
        [CURSE_NONE] = {0xFF, 0xFF, 0xFF},
          [CURSE_AMPLIFY] = {0xFF, 0x90, 0x90},
        [CURSE_WEAKEN] = {0xE0, 0xC0, 0x70},
          [CURSE_CLOAK] = {0x80, 0x80, 0x80},
        [CURSE_SIGHT] = {0xFF, 0xFF, 0xC0},
          [CURSE_BLIND] = {0x90, 0x90, 0xA0},
        [CURSE_MAIDEN] = {0xFF, 0xB0, 0xB0},
          [CURSE_LIFE_TAP] = {0xFF, 0x70, 0x70},
        [CURSE_CONFUSE] = {0xE0, 0xA0, 0xFF},
          [CURSE_ATTRACT] = {0xFF, 0xA0, 0xE0},
        [CURSE_DECREPIFY] = {0xB0, 0xB0, 0x80},
          [CURSE_LOWER_RESIST] = {0xA0, 0xE0, 0xA0},
        [CURSE_TAUNT] = {0xFF, 0xD0, 0xA0},
          [CURSE_BATTLE_CRY] = {0xFF, 0xD0, 0xA0},
        [CURSE_CONVERT] = {0xA0, 0xC0, 0xFF},
          [CURSE_FREEZE] = {0x90, 0xA8, 0xFF},
        [CURSE_CONVICTION] = {0xC0, 0xC0, 0xFF}
    };
    const bool           alive       = monster->state < MONSTER_STATE_DYING;
    static const uint8_t poisoned[3] = {0x90, 0xFF, 0x70};
    const uint8_t       *color       = curse_colors[alive ? monster->curse : CURSE_NONE];
    if (alive && monster->poison_time > 0 && monster->curse == CURSE_NONE) {
        color = poisoned;
    }
    if (alive && monster->chill_time > 0) {
        Character_SetColor(monster->character, 0x70, 0x90, 0xFF);
    } else {
        Character_SetColor(monster->character, color[0], color[1], color[2]);
    }
}

static void Monsters__Kill(Monsters *monsters, Monster *monster);
static void Monsters__Follow(Monsters *monsters, uint64_t delta);

// Kills a monster that the hero did not hit just now. The hero gets the experience soon.
static void Monsters__KillLater(Monsters *monsters, Monster *monster) {
    Monsters__Kill(monsters, monster);
    if (monsters->pierced_count < MAX_SHOTS) {
        monsters->pierced[monsters->pierced_count++] = (int)(monster - monsters->monsters);
    }
}

static void Monsters__TendNest(Monsters *monsters, Monster *nest, bool has_target, double distance) {
    nest->state = MONSTER_STATE_IDLE; // Whatever it is told
    if (!has_target || distance > NEST_SIGHT || nest->call_time > 0 || nest->hatched >= NEST_BROOD ||
        monsters->called_kind == NOBODY) {
        return;
    }
    nest->hatched++;
    Monsters__SetState(nest, MONSTER_STATE_ATTACK);
    nest->casting = true;
    nest->calling = true;
    nest->raising = NOBODY;
    Character_Play(nest->character, CHARACTER_MODE_SPAWN);
}

static void Monsters__TendMachine(Monsters *monsters, Monster *machine, bool has_target, double x, double y) {
    const PathGrid cover    = LevelMap_GetCover(monsters->map);
    const double   distance = Monsters__GetDistance(machine, x, y);
    machine->state          = MONSTER_STATE_IDLE; // Whatever it is told
    if (!has_target || machine->attack_time > 0 || distance > MACHINE_SIGHT || distance < MACHINE_NEAR ||
        !Walker_IsWayFree(&machine->walker, &cover, (PathPoint){(int)floor(x), (int)floor(y)})) {
        return;
    }
    Monsters__SetState(machine, MONSTER_STATE_ATTACK);
    machine->casting = true;
    machine->calling = false;
    machine->raising = NOBODY;
    Character_Play(machine->character, CHARACTER_MODE_ATTACK);
    Monsters__MakeNoise(monsters, machine, NOISE_ATTACK);
}

static int Monsters__UpdateOne(Monsters *monsters, Monster *monster, const PathGrid *grid, uint64_t delta,
                               const Fighter *hero, double hero_x, double hero_y) {
    const uint32_t step    = (uint32_t)delta;
    int            result  = 0;
    monster->chill_time   -= SDL_min(monster->chill_time, step);
    monster->curse_time   -= SDL_min(monster->curse_time, step);
    if (monster->curse_time == 0) {
        monster->curse = CURSE_NONE;
    }
    if (monster->poison_time > 0 && monster->state < MONSTER_STATE_DYING) {
        monster->life        -= monster->poison * SDL_min(monster->poison_time, step);
        monster->poison_time -= SDL_min(monster->poison_time, step);
        if (monster->life < 1) {
            Monsters__KillLater(monsters, monster);
        }
    }
    monster->aura_time -= SDL_min(monster->aura_time, step);
    if (monster->aura_time == 0) {
        monster->aura = CURSE_NONE;
    }
    Monsters__UpdateColor(monster);
    if (monster->stun_time > 0 && monster->state < MONSTER_STATE_DYING) {
        monster->stun_time -= SDL_min(monster->stun_time, step);
        return 0;
    }
    if (monster->chill_time > 0 && monster->state < MONSTER_STATE_DYING) {
        delta = (delta + 1) / 2;
    }
    const int slow = SDL_max(Monsters__GetCurse(monster, CURSE_DECREPIFY), Monsters__GetCurse(monster, CURSE_FREEZE));
    if (slow > 0 && monster->state < MONSTER_STATE_DYING) {
        delta = SDL_max(delta * (uint64_t)(100 - slow) / 100, 1);
    }
    const bool blind =
        Monsters__GetCurse(monster, CURSE_BLIND) > 0 && Monsters__GetDistance(monster, hero_x, hero_y) > BLIND_DISTANCE;
    if (monster->curse == CURSE_CLOAK || blind) {
        hero = NULL;
    }
    Character_Update(monster->character, delta);
    monster->think_time   -= SDL_min(monster->think_time, step);
    monster->attack_time  -= SDL_min(monster->attack_time, step);
    monster->flee_time    -= SDL_min(monster->flee_time, step);
    monster->call_time    -= SDL_min(monster->call_time, step);
    monster->retreat_time -= SDL_min(monster->retreat_time, step);

    const double distance = Monsters__GetDistance(monster, hero_x, hero_y);
    switch (monster->state) {
    case MONSTER_STATE_DEAD:
        break;
    case MONSTER_STATE_DYING:
        if (Character_IsFinished(monster->character)) {
            monster->state = MONSTER_STATE_DEAD;
            Character_SetMode(monster->character, CHARACTER_MODE_DEAD);
        }
        break;
    case MONSTER_STATE_APPEARING:
        if (Character_IsFinished(monster->character)) {
            Monsters__SetState(monster, MONSTER_STATE_CHASE);
        }
        break;
    case MONSTER_STATE_HIT:
        if (Character_IsFinished(monster->character)) {
            Monsters__SetState(monster, monster->flee_time > 0 ? MONSTER_STATE_FLEE : MONSTER_STATE_CHASE);
        }
        break;
    case MONSTER_STATE_ATTACK:
        if (monster->casting) {
            if (Character_TakeAction(monster->character) && !monster->calling) {
                if (monster->raising != NOBODY) {
                    Monsters__Raise(monsters, monster->raising);
                } else if (hero != NULL) {
                    Monsters__Shoot(monsters, monster, hero, hero_x, hero_y);
                }
            }
            if (Character_IsFinished(monster->character)) {
                if (monster->calling) {
                    Monsters__CallDead(monsters, monster);
                    monster->calling   = false;
                    monster->call_time = monster->kind->nest ? NEST_PAUSE : CALL_PAUSE;
                }
                monster->casting     = false;
                const int pause      = monster->kind->shaman ? SPELL_PAUSE : SHOT_PAUSE;
                monster->attack_time = (uint32_t)(pause + Monsters__Random(monsters, 0, pause));
                Monsters__SetState(monster, MONSTER_STATE_CHASE);
            }
            break;
        }
        // The hero may have stepped back in the meantime
        if (Character_TakeAction(monster->character) && hero != NULL && distance <= monster->kind->reach + 1) {
            Fighter aim  = *hero;
            aim.defense += hero->melee_defense;
            result       = Combat_Strike(&monster->kind->fighter, &aim, &monsters->random);
            const int back =
                hero->thorns + (result * (hero->thorns_percent + Monsters__GetCurse(monster, CURSE_MAIDEN)) / 100);
            if (result > 0 && back > 0) {
                monster->life -= back;
                if (monster->life < 1 && monsters->pierced_count < MAX_SHOTS) {
                    Monsters__Kill(monsters, monster);
                    monsters->pierced[monsters->pierced_count++] = (int)(monster - monsters->monsters);
                }
                monster->life = monster->state == MONSTER_STATE_DYING ? 0 : SDL_max(monster->life, 1);
            }
            result = Monsters__Weaken(monster, result);
        }
        if (monster->state == MONSTER_STATE_ATTACK && Character_IsFinished(monster->character)) {
            monster->attack_time = ATTACK_PAUSE + (uint32_t)Monsters__Random(monsters, 0, ATTACK_PAUSE);
            Monsters__SetState(monster, MONSTER_STATE_CHASE);
        }
        break;
    default:
        if (monster->kind->nest) {
            Monsters__TendNest(monsters, monster, hero != NULL, distance);
            break;
        }
        if (monster->kind->machine) {
            Monsters__TendMachine(monsters, monster, hero != NULL, hero_x, hero_y);
            break;
        }
        if (monster->state == MONSTER_STATE_FLEE && monster->flee_time == 0) {
            Monsters__SetState(monster, MONSTER_STATE_IDLE);
        }
        if (monster->state == MONSTER_STATE_CHASE && hero != NULL &&
            Monsters__StartShot(monsters, monster, hero_x, hero_y)) {
            break;
        }
        if (monster->state != MONSTER_STATE_FLEE && hero != NULL && monster->kind->missile == 0 &&
            distance <= monster->kind->reach &&
            Walker_IsWayFree(&monster->walker, grid, (PathPoint){(int)floor(hero_x), (int)floor(hero_y)})) {
            Monsters__SetState(monster, monster->attack_time == 0 ? MONSTER_STATE_ATTACK : MONSTER_STATE_CHASE);
            Walker_Stop(&monster->walker);
            Character_LookAt(monster->character, hero_x - monster->walker.x, hero_y - monster->walker.y);
            if (monster->state == MONSTER_STATE_ATTACK) {
                Character_Play(monster->character, CHARACTER_MODE_ATTACK);
                Monsters__MakeNoise(monsters, monster, NOISE_ATTACK);
            } else {
                Character_SetMode(monster->character, CHARACTER_MODE_NEUTRAL);
            }
            break;
        }
        if (monster->think_time == 0) {
            Monsters__Think(monsters, monster, grid, hero != NULL, hero_x, hero_y);
        }
        Monsters__Walk(monsters, monster, delta, hero_x, hero_y);
        break;
    }
    return result;
}

// Finds a free place from where the way to the center is free
static PathPoint Monsters__FindPlace(Monsters *monsters, double x, double y) {
    const PathGrid  grid   = LevelMap_GetCollision(monsters->map);
    const PathPoint center = {(int)floor(x), (int)floor(y)};
    for (int i = 0; i < PLACE_ATTEMPTS; i++) {
        const PathPoint cell   = {center.x + Monsters__Random(monsters, -ALLY_PLACE, ALLY_PLACE),
                                  center.y + Monsters__Random(monsters, -ALLY_PLACE, ALLY_PLACE)};
        Walker          walker = {0};
        Walker_Place(&walker, cell);
        if (!PathFinder_IsBlocked(&grid, cell.x, cell.y) && Walker_IsWayFree(&walker, &grid, center)) {
            return cell;
        }
    }
    return center;
}

static void Monsters__RemoveAlly(Monsters *monsters, int index) {
    Monster *ally = &monsters->allies[index];
    Walker_Stop(&ally->walker);
    Character_Destroy(&ally->character);
    for (int i = 0; i < MAX_VARIANTS; i++) {
        Character_Destroy(&ally->own_kind->images[i]);
    }
    free(ally->own_kind);
    monsters->ally_count--;
    memmove(ally, ally + 1, (size_t)(monsters->ally_count - index) * sizeof(Monster));
}

// Puts other things on somebody whose look is known. Without images of them everything stays as it was.
static void Monsters__Dress(const Monsters *monsters, MonsterKind *kind, const DataTable *table, int row,
                            const HeroLook *look) {
    HeroLook own = *look;
    snprintf(own.weapon_class, sizeof(own.weapon_class), "%s", DataTable_GetString(table, row, "BaseW"));
    Character *image = Character_CreateMonster(DataTable_GetString(table, row, "Code"), &own, monsters->palette_name);
    for (int i = 0; image != NULL && i < MAX_VARIANTS; i++) {
        Character_Destroy(&kind->images[i]);
        kind->images[i] = Character_Clone(image);
    }
    Character_Destroy(&image);
}

// Adds what the skill gives to what the table says
static void Monsters__Strengthen(MonsterKind *kind, const Summon *summon) {
    Fighter  *fighter        = &kind->fighter;
    const int percent        = 100 + summon->damage_percent;
    fighter->level           = summon->level;
    fighter->min_chance      = 0;
    fighter->attack_rating  += summon->attack;
    fighter->defense        += summon->defense;
    fighter->min_damage      = (fighter->min_damage * percent / 100) + summon->min_damage;
    fighter->max_damage      = (fighter->max_damage * percent / 100) + summon->max_damage;
    kind->max_life           = (kind->max_life * (100 + summon->life_percent) / 100) + summon->life;
    kind->min_life           = kind->max_life;
    kind->run_speed          = SDL_max(kind->run_speed, ALLY_MIN_SPEED);
    kind->summon             = *summon;
    fighter->thorns_percent  = summon->thorns;
    fighter->thorns          = summon->thorns_points;
}

void Monsters_HealAlly(Monsters *monsters, int skill, double life) {
    for (int i = 0; i < monsters->ally_count; i++) {
        Monster *ally = &monsters->allies[i];
        if (ally->skill == skill && ally->state != MONSTER_STATE_DYING) {
            ally->life = SDL_min(ally->life + life, ally->max_life);
        }
    }
}

void Monsters_ImproveAlly(Monsters *monsters, const Summon *summon) {
    for (int i = 0; i < monsters->ally_count; i++) {
        Monster *ally = &monsters->allies[i];
        if (ally->skill != summon->skill || ally->state == MONSTER_STATE_DYING) {
            continue;
        }
        DataTable *table = Monsters__LoadTable(TABLE_MONSTERS);
        if (summon->dressed && memcmp(&summon->look, &ally->own_kind->summon.look, sizeof(HeroLook)) != 0) {
            Monsters__Dress(monsters, ally->own_kind, table, ally->own_kind->id, &summon->look);
            Character *character = Character_Clone(ally->own_kind->images[0]);
            Character_CopyState(character, ally->character);
            Character_Destroy(&ally->character);
            ally->character = character;
        }
        if (Monsters__ReadKind(ally->own_kind, table, ally->own_kind->id, monsters->palette_name, DIFFICULTY_NORMAL)) {
            Monsters__Strengthen(ally->own_kind, summon);
            const double part = ally->life / ally->max_life;
            ally->max_life    = ally->own_kind->max_life;
            ally->life        = ally->max_life * part;
        }
        DataTable_Destroy(&table);
        return;
    }
}

void Monsters_DismissAllies(Monsters *monsters) {
    while (monsters->ally_count > 0) {
        Monsters__RemoveAlly(monsters, monsters->ally_count - 1);
    }
}

// Things that only stand in the way are not shown on the map
static bool Monsters__IsWall(const Monster *ally) {
    return ally->own_kind->summon.rooted && ally->own_kind->summon.idle;
}

bool Monsters_GetAllyPosition(const Monsters *monsters, int index, double *x, double *y) {
    const Monster *ally = &monsters->allies[index];
    *x                  = ally->walker.x;
    *y                  = ally->walker.y;
    return ally->state < MONSTER_STATE_DYING && !Monsters__IsWall(ally);
}

int Monsters_GetAllyCount(const Monsters *monsters) { return monsters->ally_count; }

double Monsters_GetAllyLife(const Monsters *monsters, int skill) {
    for (int i = 0; i < monsters->ally_count; i++) {
        const Monster *ally = &monsters->allies[i];
        if (ally->skill == skill && ally->state != MONSTER_STATE_DYING) {
            return ally->life / ally->max_life;
        }
    }
    return 0;
}

int Monsters_CountAllies(const Monsters *monsters, int skill) {
    int result = 0;
    for (int i = 0; i < monsters->ally_count; i++) {
        result += monsters->allies[i].skill == skill && monsters->allies[i].state != MONSTER_STATE_DYING;
    }
    return result;
}

void Monsters_MoveAllies(Monsters *from, Monsters *to, PathPoint place) {
    for (int i = from->ally_count - 1; from != to && i >= 0; i--) {
        if (from->allies[i].own_kind->summon.rooted) {
            Monsters__RemoveAlly(from, i);
        }
    }
    for (int i = 0; from != to && i < from->ally_count && to->ally_count < MONSTERS_MAX_ALLIES; i++) {
        Monster *ally = &to->allies[to->ally_count++];
        Walker_Stop(&from->allies[i].walker);
        *ally        = from->allies[i];
        ally->target = NOBODY;
        Walker_Place(&ally->walker, Monsters__FindPlace(to, place.x + 0.5, place.y + 0.5));
        if (ally->state != MONSTER_STATE_DYING) {
            Monsters__SetState(ally, MONSTER_STATE_IDLE);
            Character_SetMode(ally->character, CHARACTER_MODE_NEUTRAL);
        }
    }
    if (from != to) {
        from->ally_count = 0;
    }
}

void Monsters_ShiftAllies(Monsters *from, Monsters *to, PathPoint place, int x, int y) {
    double    places[MONSTERS_MAX_ALLIES][2];
    const int first = to->ally_count;
    int       count = 0;
    for (int i = 0; i < from->ally_count; i++) {
        if (!from->allies[i].own_kind->summon.rooted) { // The others stay behind
            places[count][0]   = from->allies[i].walker.x - x;
            places[count++][1] = from->allies[i].walker.y - y;
        }
    }
    Monsters_MoveAllies(from, to, place);
    const PathGrid grid = LevelMap_GetCollision(to->map);
    for (int i = 0; i < to->ally_count - first; i++) {
        Walker *walker = &to->allies[first + i].walker;
        if (!PathFinder_IsBlocked(&grid, (int)floor(places[i][0]), (int)floor(places[i][1]))) {
            walker->x = places[i][0];
            walker->y = places[i][1];
        }
    }
}

void Monsters_Animate(Monsters *monsters, uint64_t delta) {
    for (size_t i = 0; i < monsters->count; i++) {
        if (monsters->monsters[i].state != MONSTER_STATE_DEAD) {
            Character_Update(monsters->monsters[i].character, delta);
        }
    }
}

// Creates what all allies called by the skill have in common, or copies it from another one
static MonsterKind *Monsters__CreateAllyKind(const Monsters *monsters, const Summon *summon, int corpse,
                                             const Character *hero) {
    MonsterKind *result = calloc(1, sizeof(MonsterKind));
    FAIL_IF_NULL(result);
    DataTable *table = Monsters__LoadTable(TABLE_MONSTERS);
    const int  row   = summon->name != NULL      ? DataTable_FindRowByText(table, "namco", summon->name)
                       : summon->monster != NULL ? DataTable_FindRowByText(table, "Class", summon->monster)
                       : summon->code != NULL    ? DataTable_FindRowByText(table, "Code", summon->code)
                                                 : corpse;
    bool       found = false;
    for (int i = 0; i < MAX_VARIANTS && summon->shadow && hero != NULL; i++) {
        result->images[i] = Character_Clone(hero);
        Character_SetMode(result->images[i], CHARACTER_MODE_NEUTRAL);
    }
    for (int i = 0; i < monsters->ally_count && !found && !summon->shadow; i++) {
        found = monsters->allies[i].skill == summon->skill && monsters->allies[i].own_kind->id == row;
        for (int variant = 0; found && variant < MAX_VARIANTS; variant++) {
            result->images[variant] = Character_Clone(monsters->allies[i].own_kind->images[variant]);
        }
    }
    if (row != DATA_TABLE_NOT_FOUND && summon->dressed) {
        Monsters__Dress(monsters, result, table, row, &summon->look);
    }
    if (row == DATA_TABLE_NOT_FOUND ||
        !Monsters__ReadKind(result, table, row, monsters->palette_name, DIFFICULTY_NORMAL)) {
        LOG_ERROR("Monster '%s' cannot be called", summon->monster == NULL ? "?" : summon->monster);
        free(result);
        result = NULL;
    }
    DataTable_Destroy(&table);
    if (result == NULL) {
        return NULL;
    }
    Monsters__Strengthen(result, summon);
    return result;
}

// Returns false if there are too many allies already. Nobody has to leave for those of another group.
static bool Monsters__MakeRoom(Monsters *monsters, const Summon *summon) {
    int same   = 0;
    int oldest = NOBODY;
    for (int i = monsters->ally_count - 1; i >= 0; i--) {
        if (monsters->allies[i].own_kind->summon.group == summon->group) {
            same++;
            oldest = i;
        }
    }
    if (oldest != NOBODY && (same >= summon->limit || monsters->ally_count == MONSTERS_MAX_ALLIES)) {
        Monsters__RemoveAlly(monsters, oldest);
    }
    return monsters->ally_count < MONSTERS_MAX_ALLIES;
}

// Where the members of a pack stand
static void Monsters__FindPackPlace(const Monsters *monsters, const Summon *summon, int index, double *x, double *y) {
    if (summon->ring) {
        const double angle  = 2 * PACK_PI * index / summon->pack;
        *x                 += cos(angle) * PACK_RING;
        *y                 += sin(angle) * PACK_RING;
    } else if (summon->pack > 1) { // Across the way from the hero
        const double way_x  = *x - monsters->hero_x;
        const double way_y  = *y - monsters->hero_y;
        const double way    = hypot(way_x, way_y);
        const double side   = (index - ((summon->pack - 1) / 2.0)) * PACK_STEP;
        *x                 -= way > 0 ? way_y / way * side : side;
        *y                 += way > 0 ? way_x / way * side : 0;
    }
}

static bool Monsters__AddAlly(Monsters *monsters, const Summon *summon, double x, double y, int corpse,
                              const Character *hero) {
    const PathGrid grid = LevelMap_GetCollision(monsters->map);
    if (!Monsters__MakeRoom(monsters, summon)) {
        return false;
    }
    MonsterKind *kind = Monsters__CreateAllyKind(monsters, summon, corpse, hero);
    if (kind == NULL) {
        return false;
    }
    static int last_number = 0;
    const int  variant     = Monsters__Random(monsters, 0, MAX_VARIANTS - 1);
    Monster   *ally        = &monsters->allies[monsters->ally_count++];
    *ally                  = (Monster){.kind      = kind,
                                       .own_kind  = kind,
                                       .skill     = summon->skill,
                                       .blows     = summon->blows,
                                       .shield    = summon->resistance,
                                       .life      = kind->max_life,
                                       .max_life  = kind->max_life,
                                       .life_time = (uint32_t)summon->milliseconds,
                                       .shot      = summon->shot,
                                       .raising   = NOBODY,
                                       .target    = NOBODY,
                                       .number    = ++last_number,
                                       .variant   = variant,
                                       .character = Character_Clone(kind->images[variant])};
    if (summon->shot == SUMMON_SHOT_MAGE) {
        ally->shot = (SummonShot)Monsters__Random(monsters, SUMMON_SHOT_FIRE, SUMMON_SHOT_POISON);
    }
    if (summon->shadow) {
        Character_SetColor(ally->character, 0x50, 0x50, 0x70);
    }
    // Skeletons stand up where the corpse is
    const PathPoint cell = {(int)floor(x), (int)floor(y)};
    Walker_Place(&ally->walker, (summon->needs_corpse || summon->rooted) && !PathFinder_IsBlocked(&grid, cell.x, cell.y)
                                    ? cell
                                    : Monsters__FindPlace(monsters, x, y));
    Character_LookAt(ally->character, monsters->hero_x - ally->walker.x, monsters->hero_y - ally->walker.y);
    if (Character_HasMode(ally->character, CHARACTER_MODE_SPAWN) && !summon->shadow && summon->monster != NULL) {
        Monsters__SetState(ally, MONSTER_STATE_APPEARING);
        Character_Play(ally->character, CHARACTER_MODE_SPAWN);
    }
    return true;
}

bool Monsters_Summon(Monsters *monsters, const Summon *summon, Circle place, const Character *hero) {
    const PathGrid grid   = LevelMap_GetCollision(monsters->map);
    double         x      = place.x;
    double         y      = place.y;
    int            corpse = NOBODY;
    Walker         start  = {0};
    Walker_Place(&start, (PathPoint){(int)floor(monsters->hero_x), (int)floor(monsters->hero_y)});
    if (summon->needs_corpse) {
        corpse = Monsters_TakeCorpse(monsters, place);
        if (corpse == NOBODY) {
            return false;
        }
        Monsters_GetPosition(monsters, corpse, &x, &y);
        corpse = monsters->monsters[corpse].kind->id;
    } else if (!Walker_IsWayFree(&start, &grid, (PathPoint){(int)floor(x), (int)floor(y)})) {
        x = monsters->hero_x;
        y = monsters->hero_y;
    }
    bool result = false;
    for (int i = 0; i < summon->pack; i++) {
        double pack_x = x;
        double pack_y = y;
        Monsters__FindPackPlace(monsters, summon, i, &pack_x, &pack_y);
        result |= Monsters__AddAlly(monsters, summon, pack_x, pack_y, corpse, hero);
    }
    if (result && summon->sound != NULL) {
        GameSound  variants[MAX_NOISES];
        DataTable *sounds = GameSound_LoadTable();
        const int  count  = GameSound_FindAll(sounds, summon->sound, variants, MAX_NOISES);
        DataTable_Destroy(&sounds);
        if (count > 0) {
            GameSound_Play(&variants[Combat_Random(&monsters->noise_random, (uint32_t)count)]);
        }
    }
    return result;
}

static void Monsters__HurtAlly(Monsters *monsters, Monster *ally, int damage) {
    if (damage <= 0 || ally->state == MONSTER_STATE_DYING) {
        return;
    }
    ally->life -= damage;
    if (ally->life < 1) {
        Monsters__Kill(monsters, ally);
    } else if (Combat_IsStaggering(damage, ally->max_life) &&
               Character_HasMode(ally->character, CHARACTER_MODE_GET_HIT)) {
        Monsters__SetState(ally, MONSTER_STATE_HIT);
        Character_Play(ally->character, CHARACTER_MODE_GET_HIT);
        Monsters__MakeNoise(monsters, ally, NOISE_HIT);
    }
}

bool Monsters_HurtAllyAt(Monsters *monsters, double x, double y, double radius, int damage) {
    for (int i = 0; i < monsters->ally_count; i++) {
        Monster *ally = &monsters->allies[i];
        if (ally->state != MONSTER_STATE_DYING && !ally->own_kind->summon.ignored &&
            Monsters__GetDistance(ally, x, y) <= radius) {
            Monsters__HurtAlly(monsters, ally, damage * (100 - ally->shield) / 100);
            return true;
        }
    }
    return false;
}

bool Monsters_TakeAllyShot(Monsters *monsters, AllyShot *shot) {
    if (monsters->ally_shot_count == 0) {
        return false;
    }
    *shot = monsters->ally_shots[--monsters->ally_shot_count];
    return true;
}

static void Monsters__AddAllyShot(Monsters *monsters, SummonShot kind, int count, const Hit *hit, double x, double y,
                                  double direction_x, double direction_y) {
    if (monsters->ally_shot_count < MAX_SHOTS) {
        monsters->ally_shots[monsters->ally_shot_count++] =
            (AllyShot){kind, count, *hit, x, y, direction_x, direction_y};
    }
}

// Hits everybody around on behalf of an ally
static void Monsters__HitAround(Monsters *monsters, Circle circle, const Hit *hit) {
    for (int i = 0; i < (int)monsters->count; i++) {
        if (!Monsters_IsAlive(monsters, i) ||
            Monsters__GetDistance(&monsters->monsters[i], circle.x, circle.y) > circle.radius) {
            continue;
        }
        Monsters_Hit(monsters, i, hit);
        if (!Monsters_IsAlive(monsters, i) && monsters->pierced_count < MAX_SHOTS) {
            monsters->pierced[monsters->pierced_count++] = i;
        }
    }
}

static void Monsters__ShootForHero(Monsters *monsters, Monster *ally) {
    const Summon *summon = &ally->own_kind->summon;
    const Circle  sight  = {ally->walker.x, ally->walker.y, CORPSE_SIGHT};
    const int     corpse = summon->explodes_corpses ? Monsters_TakeCorpse(monsters, sight) : NOBODY;
    Hit           hit    = summon->hit;
    if (corpse != NOBODY) {
        double x;
        double y;
        Monsters_GetPosition(monsters, corpse, &x, &y);
        hit                       = (Hit){0};
        hit.min[ELEMENT_PHYSICAL] = hit.max[ELEMENT_PHYSICAL] = Monsters_GetMaxLife(monsters, corpse) * CORPSE_PART;
        Monsters__AddAllyShot(monsters, SUMMON_SHOT_EXPLOSION, 1, &hit, x, y, 1, 0);
        Monsters__HitAround(monsters, (Circle){x, y, CORPSE_SIGHT / 2.0}, &hit);
    } else if (ally->target != NOBODY && Monsters_IsAlive(monsters, ally->target)) {
        const Monster *target = &monsters->monsters[ally->target];
        if (summon->shot == SUMMON_SHOT_MAGE) { // Everyone has another element
            static const Element elements[] = {[SUMMON_SHOT_FIRE]      = ELEMENT_FIRE,
                                               [SUMMON_SHOT_COLD]      = ELEMENT_COLD,
                                               [SUMMON_SHOT_LIGHTNING] = ELEMENT_LIGHTNING,
                                               [SUMMON_SHOT_POISON]    = ELEMENT_POISON};
            const Element        element    = elements[ally->shot];
            hit.min[element]                = hit.min[ELEMENT_MAGIC];
            hit.max[element]                = hit.max[ELEMENT_MAGIC];
            hit.min[ELEMENT_MAGIC] = hit.max[ELEMENT_MAGIC] = 0;
            hit.chill                                       = element == ELEMENT_COLD ? MAGE_CHILL : 0;
        }
        const bool special = Monsters__Random(monsters, 0, 99) < summon->special_chance;
        hit                = special ? summon->special_hit : hit;
        Monsters__AddAllyShot(monsters, special ? summon->special : ally->shot, summon->shot_count, &hit,
                              ally->walker.x, ally->walker.y, target->walker.x - ally->walker.x,
                              target->walker.y - ally->walker.y);
    } else {
        return;
    }
    if (ally->blows > 0 && --ally->blows == 0) {
        Monsters__Kill(monsters, ally);
    }
}

static bool Monsters__IsLucky(Monsters *monsters, int percent);

static void Monsters__StrikeForHero(Monsters *monsters, Monster *ally) {
    if (ally->target == NOBODY || !Monsters_IsAlive(monsters, ally->target)) {
        return;
    }
    const Monster *target = &monsters->monsters[ally->target];
    if (Monsters__GetDistance(ally, target->walker.x, target->walker.y) > ally->kind->reach + 1) {
        return;
    }
    const Summon *summon = &ally->own_kind->summon;
    Hit           hit    = {0};
    if (summon->aura <= 0) { // Otherwise the magic belongs to the aura
        hit = summon->hit;
    }
    hit.fighter = ally->kind->fighter;
    if (summon->special_chance > 0 && Monsters__IsLucky(monsters, summon->special_chance)) {
        hit = summon->special_hit;
    }
    hit.weapon           = true;
    const double damage  = Monsters_Hit(monsters, ally->target, &hit);
    monsters->healing   += damage * summon->life_part / 100;
    ally->life           = SDL_min(ally->life + (damage * summon->life_part / 100), ally->max_life);
    if (!Monsters_IsAlive(monsters, ally->target) && monsters->pierced_count < MAX_SHOTS) {
        monsters->pierced[monsters->pierced_count++] = ally->target;
    }
    if (ally->blows > 0 && --ally->blows == 0) {
        Monsters__Kill(monsters, ally);
    }
}

static void Monsters__FindTarget(const Monsters *monsters, Monster *ally) {
    ally->target = NOBODY;
    if (ally->own_kind->summon.idle) {
        return;
    }
    double shortest = ALLY_SIGHT;
    for (int i = 0; i < (int)monsters->count; i++) {
        const Monster *monster  = &monsters->monsters[i];
        const double   distance = Monsters__GetDistance(monster, ally->walker.x, ally->walker.y);
        if (distance < shortest && Monsters_IsAlive(monsters, i) &&
            Monsters__GetDistance(monster, monsters->hero_x, monsters->hero_y) < ALLY_LEASH) {
            ally->target = i;
            shortest     = distance;
        }
    }
}

// Returns true if the ally shoots now
static bool Monsters__AimForHero(Monsters *monsters, Monster *ally) {
    const PathGrid cover = LevelMap_GetCover(monsters->map);
    if (ally->think_time == 0) {
        ally->think_time = THINK_TIME;
        Monsters__FindTarget(monsters, ally);
    }
    if (ally->attack_time > 0 || ally->target == NOBODY || !Monsters_IsAlive(monsters, ally->target)) {
        return false;
    }
    const Walker *target = &monsters->monsters[ally->target].walker;
    if (!Walker_IsWayFree(&ally->walker, &cover, (PathPoint){(int)floor(target->x), (int)floor(target->y)})) {
        return false;
    }
    Walker_Stop(&ally->walker);
    Character_LookAt(ally->character, target->x - ally->walker.x, target->y - ally->walker.y);
    Monsters__SetState(ally, MONSTER_STATE_ATTACK);
    Character_Play(ally->character, Character_HasMode(ally->character, CHARACTER_MODE_CAST) ? CHARACTER_MODE_CAST
                                                                                            : CHARACTER_MODE_ATTACK);
    return true;
}

// Allies attack what is close and follow the hero otherwise
static void Monsters__GuideAlly(Monsters *monsters, Monster *ally, const PathGrid *grid, uint64_t delta) {
    const Summon *summon = &ally->own_kind->summon;
    if (summon->shot != SUMMON_SHOT_NONE && Monsters__AimForHero(monsters, ally)) {
        return;
    }
    if (summon->rooted) {
        return;
    }
    const double far = Monsters__GetDistance(ally, monsters->hero_x, monsters->hero_y);
    if (far > ALLY_RECALL) {
        Walker_Stop(&ally->walker);
        Walker_Place(&ally->walker, Monsters__FindPlace(monsters, monsters->hero_x, monsters->hero_y));
    }
    if (ally->think_time == 0) {
        Monsters__FindTarget(monsters, ally);
    }
    const Monster *target =
        ally->target != NOBODY && Monsters_IsAlive(monsters, ally->target) ? &monsters->monsters[ally->target] : NULL;
    if (target != NULL && Monsters__GetDistance(ally, target->walker.x, target->walker.y) <= ally->kind->reach &&
        Walker_IsWayFree(&ally->walker, grid,
                         (PathPoint){(int)floor(target->walker.x), (int)floor(target->walker.y)})) {
        Walker_Stop(&ally->walker);
        Character_LookAt(ally->character, target->walker.x - ally->walker.x, target->walker.y - ally->walker.y);
        Character_SetMode(ally->character, CHARACTER_MODE_NEUTRAL);
        if (ally->attack_time == 0) {
            Monsters__SetState(ally, MONSTER_STATE_ATTACK);
            Character_Play(ally->character, CHARACTER_MODE_ATTACK);
            Monsters__MakeNoise(monsters, ally, NOISE_ATTACK);
        }
        return;
    }
    if (ally->think_time == 0) {
        ally->think_time     = THINK_TIME + (uint32_t)Monsters__Random(monsters, 0, THINK_TIME);
        const PathGrid cover = LevelMap_GetCover(monsters->map);
        const bool     stays = target != NULL && summon->archer &&
                           Walker_IsWayFree(&ally->walker, &cover,
                                            (PathPoint){(int)floor(target->walker.x), (int)floor(target->walker.y)});
        if (stays) {
            Walker_Stop(&ally->walker);
        } else if (target != NULL) {
            Monsters__GoNear(monsters, ally, grid, target->walker.x, target->walker.y, 1);
        } else if (far > ALLY_FOLLOW) {
            Monsters__GoNear(monsters, ally, grid, monsters->hero_x, monsters->hero_y, ALLY_PLACE);
        }
    }
    double     move_x  = 0;
    double     move_y  = 0;
    const bool walking = Walker_Move(&ally->walker, ally->kind->run_speed * (double)delta / 1000.0, &move_x, &move_y);
    Character_LookAt(ally->character, move_x, move_y);
    const CharacterMode fast =
        Character_HasMode(ally->character, CHARACTER_MODE_RUN) ? CHARACTER_MODE_RUN : CHARACTER_MODE_WALK;
    Character_SetMode(ally->character, walking ? fast : CHARACTER_MODE_NEUTRAL);
}

// Auras, and the time an ally still has. Returns false if it leaves.
static bool Monsters__UpdateSummon(Monsters *monsters, Monster *ally, uint32_t step) {
    const Summon *summon = &ally->own_kind->summon;
    const Circle  circle = {ally->walker.x, ally->walker.y, summon->aura};
    if (summon->milliseconds > 0) {
        ally->life_time -= SDL_min(ally->life_time, step);
        if (ally->life_time == 0) {
            return false;
        }
    }
    if (ally->state < MONSTER_STATE_DYING) {
        ally->life = SDL_min(ally->life + (summon->regeneration * step / 1000.0), ally->max_life);
    }
    ally->pulse_time -= SDL_min(ally->pulse_time, step);
    if (summon->aura > 0 && ally->pulse_time == 0 && ally->state < MONSTER_STATE_DYING) {
        ally->pulse_time = ALLY_PULSE;
        if (summon->scares) {
            Monsters_Scare(monsters, circle, SCARE_TIME);
        } else {
            Monsters__HitAround(monsters, circle, &summon->hit);
        }
    }
    return true;
}

static void Monsters__UpdateAllies(Monsters *monsters, const PathGrid *grid, uint64_t delta) {
    const uint32_t step = (uint32_t)delta;
    for (int i = monsters->ally_count - 1; i >= 0; i--) {
        Monster *ally = &monsters->allies[i];
        Character_Update(ally->character, delta);
        ally->think_time  -= SDL_min(ally->think_time, step);
        ally->attack_time -= SDL_min(ally->attack_time, step);
        if (!Monsters__UpdateSummon(monsters, ally, step)) {
            Monsters__RemoveAlly(monsters, i);
            continue;
        }
        if (ally->state == MONSTER_STATE_ATTACK && Character_TakeAction(ally->character)) {
            if (ally->shot != SUMMON_SHOT_NONE) {
                Monsters__ShootForHero(monsters, ally);
            } else {
                Monsters__StrikeForHero(monsters, ally);
            }
        }
        if (ally->state < MONSTER_STATE_ATTACK) {
            Monsters__GuideAlly(monsters, ally, grid, delta);
        } else if (Character_IsFinished(ally->character)) {
            if (ally->state == MONSTER_STATE_DYING) {
                Monsters__RemoveAlly(monsters, i);
                continue;
            }
            const int pause   = ally->shot != SUMMON_SHOT_NONE ? ally->own_kind->summon.pause : ATTACK_PAUSE;
            ally->attack_time = ally->state == MONSTER_STATE_ATTACK ? (uint32_t)pause : 0;
            Monsters__SetState(ally, MONSTER_STATE_IDLE);
        }
    }
}

// Returns the closest one that is closer than the given distance, or NULL
static Monster *Monsters__FindAlly(Monsters *monsters, const Monster *monster, double distance) {
    Monster *result = NULL;
    for (int i = 0; i < monsters->guest_count; i++) {
        Monster     *guest = &monsters->guests[i];
        const double away  = Monsters__GetDistance(guest, monster->walker.x, monster->walker.y);
        if (guest->state != MONSTER_STATE_DYING && !guest->own_kind->summon.ignored && away < distance) {
            result   = guest;
            distance = away;
        }
    }
    for (int i = 0; i < monsters->ally_count; i++) {
        Monster     *ally = &monsters->allies[i];
        const double away = Monsters__GetDistance(ally, monster->walker.x, monster->walker.y);
        if (ally->state != MONSTER_STATE_DYING && !ally->own_kind->summon.ignored && away < distance) {
            result   = ally;
            distance = away;
        }
    }
    return result;
}

// Those who are confused attack the closest monster, and everybody attacks one that attracts them. Returns NULL if the
// monster goes for the hero.
static Monster *Monsters__FindEnemy(Monsters *monsters, const Monster *monster) {
    Monster   *result   = NULL;
    double     shortest = TRAITOR_SIGHT;
    const bool traitor  = Monsters__IsTraitor(monster);
    if (monster->state >= MONSTER_STATE_DYING || (!traitor && !monsters->attraction)) {
        return NULL;
    }
    for (size_t i = 0; i < monsters->count; i++) {
        Monster     *other    = &monsters->monsters[i];
        const double distance = Monsters__GetDistance(other, monster->walker.x, monster->walker.y);
        if (other != monster && other->state < MONSTER_STATE_DYING && distance < shortest &&
            (traitor || Monsters__GetCurse(other, CURSE_ATTRACT) > 0)) {
            result   = other;
            shortest = distance;
        }
    }
    return result;
}

static void Monsters__HurtMonster(Monsters *monsters, Monster *monster, int damage) {
    if (damage <= 0 || monster->state >= MONSTER_STATE_DYING) {
        return;
    }
    monster->life -= damage;
    if (monster->life >= 1) {
        return;
    }
    Monsters__KillLater(monsters, monster);
}

int Monsters_CollectAllies(const Monsters *monsters, AllyRecord result[ALLY_RECORDS_MAX]) {
    int count = 0;
    for (int i = 0; i < monsters->ally_count && count < ALLY_RECORDS_MAX; i++) {
        const Monster        *ally   = &monsters->allies[i];
        const Summon         *summon = &ally->own_kind->summon;
        const CharacterMotion motion = Character_GetMotion(ally->character);
        result[count++] =
            (AllyRecord){.number         = (uint16_t)ally->number,
                         .row            = (uint16_t)SDL_max(ally->own_kind->id, 0),
                         .variant        = (uint8_t)ally->variant,
                         .x              = ally->walker.x,
                         .y              = ally->walker.y,
                         .mode           = (uint8_t)motion.mode,
                         .once           = motion.once,
                         .plays          = motion.plays,
                         .facing         = motion.facing,
                         .life           = (uint8_t)SDL_clamp(ally->life * 100 / SDL_max(ally->max_life, 1), 0, 100),
                         .shadow         = summon->shadow,
                         .ignored        = summon->ignored,
                         .dying          = ally->state == MONSTER_STATE_DYING,
                         .dressed        = summon->dressed,
                         .look           = summon->look,
                         .level          = (uint8_t)SDL_clamp(ally->own_kind->fighter.level, 1, UINT8_MAX),
                         .defense        = (uint32_t)SDL_max(ally->own_kind->fighter.defense, 0),
                         .thorns         = (uint16_t)SDL_clamp(ally->own_kind->fighter.thorns, 0, UINT16_MAX),
                         .thorns_percent = (uint16_t)SDL_clamp(ally->own_kind->fighter.thorns_percent, 0, UINT16_MAX)};
    }
    return count;
}

static void Monsters__RemoveGuest(Monsters *monsters, int index) {
    Monster *guest = &monsters->guests[index];
    Character_Destroy(&guest->character);
    for (int i = 0; i < MAX_VARIANTS; i++) {
        Character_Destroy(&guest->own_kind->images[i]);
    }
    free(guest->own_kind);
    monsters->guest_count--;
    memmove(guest, guest + 1, (size_t)(monsters->guest_count - index) * sizeof(Monster));
}

void Monsters_DismissGuests(Monsters *monsters, int player) {
    for (int i = monsters->guest_count - 1; i >= 0; i--) {
        if (player == NOBODY || monsters->guests[i].player == player) {
            Monsters__RemoveGuest(monsters, i);
        }
    }
}

// The images are loaded once for all that look alike
static MonsterKind *Monsters__CreateGuestKind(const Monsters *monsters, const AllyRecord *record,
                                              const Character *hero) {
    MonsterKind *result = calloc(1, sizeof(MonsterKind));
    FAIL_IF_NULL(result);
    DataTable *table = Monsters__LoadTable(TABLE_MONSTERS);
    for (int i = 0; i < monsters->guest_count && !record->shadow && result->images[0] == NULL; i++) {
        const MonsterKind *other = monsters->guests[i].own_kind;
        if (other->id == record->row && !other->summon.shadow && other->summon.dressed == record->dressed &&
            (!record->dressed || memcmp(&other->summon.look, &record->look, sizeof(HeroLook)) == 0)) {
            for (int k = 0; k < MAX_VARIANTS; k++) {
                result->images[k] = Character_Clone(other->images[k]);
            }
        }
    }
    for (int i = 0; i < MAX_VARIANTS && record->shadow && hero != NULL; i++) {
        result->images[i] = Character_Clone(hero);
        Character_SetMode(result->images[i], CHARACTER_MODE_NEUTRAL);
    }
    if (record->dressed && result->images[0] == NULL && record->row < DataTable_GetRowCount(table)) {
        Monsters__Dress(monsters, result, table, record->row, &record->look);
    }
    if (record->row >= DataTable_GetRowCount(table) ||
        !Monsters__ReadKind(result, table, record->row, monsters->palette_name, DIFFICULTY_NORMAL)) {
        for (int i = 0; i < MAX_VARIANTS; i++) {
            Character_Destroy(&result->images[i]);
        }
        free(result);
        result = NULL;
    } else {
        result->summon.shadow  = record->shadow;
        result->summon.ignored = record->ignored;
        result->summon.dressed = record->dressed;
        result->summon.look    = record->look;
    }
    DataTable_Destroy(&table);
    return result;
}

static Monster *Monsters__FindGuest(Monsters *monsters, int player, int number) {
    for (int i = 0; i < monsters->guest_count; i++) {
        if (monsters->guests[i].player == player && monsters->guests[i].number == number) {
            return &monsters->guests[i];
        }
    }
    return NULL;
}

static Monster *Monsters__AddGuest(Monsters *monsters, int player, const AllyRecord *record, const Character *hero) {
    if (monsters->guest_count >= MAX_GUESTS || record->row == monsters->strange_row ||
        (record->shadow && hero == NULL)) {
        return NULL;
    }
    MonsterKind *kind = Monsters__CreateGuestKind(monsters, record, hero);
    if (kind == NULL) {
        monsters->strange_row = record->row; // Do not try it again and again
        return NULL;
    }
    Monster *result  = &monsters->guests[monsters->guest_count++];
    *result          = (Monster){.kind      = kind,
                                 .own_kind  = kind,
                                 .player    = player,
                                 .number    = record->number,
                                 .guest     = true,
                                 .raising   = NOBODY,
                                 .target    = NOBODY,
                                 .max_life  = 100,
                                 .character = Character_Clone(kind->images[record->variant % MAX_VARIANTS])};
    result->walker.x = record->x;
    result->walker.y = record->y;
    if (record->shadow) {
        Character_SetColor(result->character, 0x50, 0x50, 0x70);
    }
    return result;
}

void Monsters_SetGuests(Monsters *monsters, int player, const AllyRecord *records, int count, const Character *hero) {
    const PathGrid grid = LevelMap_GetCollision(monsters->map);
    for (int i = 0; i < monsters->guest_count; i++) {
        monsters->guests[i].known = monsters->guests[i].player != player;
    }
    for (int i = 0; i < count; i++) {
        AllyRecord record = records[i];
        record.x          = SDL_min(record.x, grid.width - 1);
        record.y          = SDL_min(record.y, grid.height - 1);
        Monster   *guest  = Monsters__FindGuest(monsters, player, record.number);
        const bool changed =
            guest != NULL && (guest->own_kind->id != record.row ||
                              memcmp(&guest->own_kind->summon.look, &record.look, sizeof(HeroLook)) != 0);
        if (changed) { // Wears something else now
            Monsters__RemoveGuest(monsters, (int)(guest - monsters->guests));
            guest = NULL;
        }
        guest = guest == NULL ? Monsters__AddGuest(monsters, player, &record, hero) : guest;
        if (guest == NULL || record.mode >= CHARACTER_MODE_COUNT) {
            continue;
        }
        const CharacterMotion motion     = {(CharacterMode)record.mode, record.once, record.plays, record.facing};
        guest->known                     = true;
        guest->seen_x                    = record.x;
        guest->seen_y                    = record.y;
        guest->life                      = SDL_max(record.life, 1);
        guest->state                     = record.dying ? MONSTER_STATE_DYING : MONSTER_STATE_IDLE;
        guest->own_kind->fighter.level   = SDL_max(record.level, 1);
        guest->own_kind->fighter.defense = (int)record.defense;
        guest->own_kind->fighter.thorns  = record.thorns;
        guest->own_kind->fighter.thorns_percent = record.thorns_percent;
        if (Monsters__GetDistance(guest, record.x, record.y) > JUMP_DISTANCE) {
            guest->walker.x = record.x;
            guest->walker.y = record.y;
        }
        Character_SetMotion(guest->character, &motion);
    }
    for (int i = monsters->guest_count - 1; i >= 0; i--) {
        if (!monsters->guests[i].known) {
            Monsters__RemoveGuest(monsters, i);
        }
    }
}

static void Monsters__UpdateGuests(Monsters *monsters, uint64_t delta) {
    const double part = SDL_min((double)delta / CATCH_UP_TIME, 1);
    for (int i = 0; i < monsters->guest_count; i++) {
        Monster *guest   = &monsters->guests[i];
        guest->walker.x += (guest->seen_x - guest->walker.x) * part;
        guest->walker.y += (guest->seen_y - guest->walker.y) * part;
        Character_Update(guest->character, delta);
    }
}

bool Monsters_TakeWound(Monsters *monsters, GuestWound *wound) {
    if (monsters->wound_count == 0) {
        return false;
    }
    *wound = monsters->wounds[--monsters->wound_count];
    return true;
}

void Monsters_HurtAlly(Monsters *monsters, int number, int damage) {
    for (int i = 0; i < monsters->ally_count; i++) {
        if ((uint16_t)monsters->allies[i].number == number) {
            Monsters__HurtAlly(monsters, &monsters->allies[i], damage);
            return;
        }
    }
}

// Those who can be attacked come first, then the closest ones
static MonsterTarget *Monsters__ChooseTarget(const Monster *monster, MonsterTarget *targets, int count) {
    MonsterTarget *result = &targets[0];
    for (int i = 1; i < count; i++) {
        const bool   ready = targets[i].fighter != NULL;
        const double way   = Monsters__GetDistance(monster, targets[i].x, targets[i].y);
        if (ready == (result->fighter != NULL) ? way < Monsters__GetDistance(monster, result->x, result->y) : ready) {
            result = &targets[i];
        }
    }
    return result;
}

static bool Monsters__IsActive(const Monster *monster, const MonsterTarget *targets, int count) {
    for (int i = 0; i < count; i++) {
        if (Monsters__GetDistance(monster, targets[i].x, targets[i].y) < ACTIVE_DISTANCE) {
            return true;
        }
    }
    return false;
}

void Monsters_Update(Monsters *monsters, uint64_t delta, MonsterTarget *targets, int target_count) {
    const PathGrid grid       = LevelMap_GetCollision(monsters->map);
    monsters->hero_x          = targets[0].x;
    monsters->hero_y          = targets[0].y;
    monsters->shot_count      = 0;
    monsters->ally_shot_count = 0;
    monsters->pierced_count   = 0;
    monsters->attraction      = false;
    Monsters__UpdateGuests(monsters, delta);
    if (monsters->remote) {
        Monsters__Follow(monsters, delta);
        Monsters__UpdateAllies(monsters, &grid, delta);
        return;
    }
    for (size_t i = 0; i < monsters->count; i++) {
        monsters->attraction |= monsters->monsters[i].curse == CURSE_ATTRACT;
    }
    for (size_t i = 0; i < monsters->count; i++) {
        Monster *monster = &monsters->monsters[i];
        if (!Monsters__IsActive(monster, targets, target_count)) {
            continue;
        }
        MonsterTarget *target   = Monsters__ChooseTarget(monster, targets, target_count);
        const double   distance = Monsters__GetDistance(monster, target->x, target->y);
        Monster       *enemy    = Monsters__FindEnemy(monsters, monster);
        if (enemy != NULL) {
            const int damage = Monsters__UpdateOne(monsters, monster, &grid, delta, &enemy->kind->fighter,
                                                   enemy->walker.x, enemy->walker.y);
            Monsters__HurtMonster(monsters, enemy, damage);
            continue;
        }
        if (Monsters__IsTraitor(monster)) { // There is nobody left to fight
            Monsters__UpdateOne(monsters, monster, &grid, delta, NULL, target->x, target->y);
            continue;
        }
        Monster *ally = Monsters__FindAlly(monsters, monster, target->fighter == NULL ? LOSE_DISTANCE : distance);
        if (ally == NULL) {
            target->damage +=
                Monsters__UpdateOne(monsters, monster, &grid, delta, target->fighter, target->x, target->y);
        } else {
            const int damage = Monsters__UpdateOne(monsters, monster, &grid, delta, &ally->kind->fighter,
                                                   ally->walker.x, ally->walker.y);
            if (!ally->guest) {
                Monsters__HurtAlly(monsters, ally, damage);
            } else if (damage > 0 && monsters->wound_count < MAX_WOUNDS) {
                monsters->wounds[monsters->wound_count++] = (GuestWound){ally->player, ally->number, damage};
            }
        }
    }
    Monsters__UpdateAllies(monsters, &grid, delta);
}

// Like a corpse of which nothing is left
void Monsters_Hide(Monsters *monsters, int index) {
    Monster *monster = &monsters->monsters[index];
    monster->state   = MONSTER_STATE_DEAD;
    monster->life    = 0;
    monster->used    = true;
    monster->asleep  = true;
}

bool Monsters_IsAsleep(const Monsters *monsters, int index) { return monsters->monsters[index].asleep; }

void Monsters_Show(Monsters *monsters, int index) {
    Monster *monster = &monsters->monsters[index];
    if (monsters->remote || !monster->asleep) {
        return;
    }
    monster->asleep = false;
    monster->life   = monster->max_life;
    monster->used   = false;
    monster->fresh  = true;
    Monsters__SetState(monster, MONSTER_STATE_CHASE);
    Character_SetMode(monster->character, CHARACTER_MODE_NEUTRAL);
}

bool Monsters_IsRemote(const Monsters *monsters) { return monsters->remote; }

void Monsters_SetRemote(Monsters *monsters, bool remote) {
    if (monsters->remote == remote) {
        return;
    }
    monsters->remote = remote;
    for (size_t i = 0; i < monsters->count; i++) {
        Monster *monster = &monsters->monsters[i];
        monster->fresh   = true;
        monster->raising = NOBODY;
        monster->side    = NOBODY;
        monster->casting = false;
        monster->calling = false;
        Walker_Stop(&monster->walker);
        if (remote) {
            monster->seen_x = monster->walker.x;
            monster->seen_y = monster->walker.y;
            continue;
        }
        monster->walker.x = monster->seen_x; // The image may still be on its way
        monster->walker.y = monster->seen_y;
        if (monster->state == MONSTER_STATE_ATTACK) { // Nobody knows at whom, so it begins again
            monster->state = MONSTER_STATE_CHASE;
        }
        // Only the other player knew these times
        monster->curse_time = monster->curse != CURSE_NONE ? UNKNOWN_TIME : 0;
        monster->aura_time  = monster->aura != CURSE_NONE ? UNKNOWN_TIME : 0;
        monster->chill_time = SDL_min(monster->chill_time, UNKNOWN_TIME);
        monster->flee_time  = monster->state == MONSTER_STATE_FLEE ? FLEE_TIME : 0;
        if (monster->state < MONSTER_STATE_DYING && !(monster->life >= 1)) {
            monster->life = 1;
        }
    }
}

bool Monsters_TakeOrder(Monsters *monsters, MonsterOrder *order) {
    if (monsters->order_count == 0) {
        return false;
    }
    *order = monsters->orders[0];
    monsters->order_count--;
    memmove(&monsters->orders[0], &monsters->orders[1], (size_t)monsters->order_count * sizeof(MonsterOrder));
    return true;
}

static void Monsters__AddOrder(Monsters *monsters, const MonsterOrder *order) {
    if (monsters->order_count < MAX_ORDERS) {
        monsters->orders[monsters->order_count++] = *order;
    }
}

static MonsterRecord Monsters__CreateRecord(const Monster *monster, int index) {
    const CharacterMotion motion = Character_GetMotion(monster->character);
    const double          life   = SDL_max(monster->life, 0) * RECORD_LIFE / SDL_max(monster->max_life, 1);
    return (MonsterRecord){.index         = (uint16_t)index,
                           .x             = (uint32_t)(monster->walker.x * RECORD_UNIT),
                           .y             = (uint32_t)(monster->walker.y * RECORD_UNIT),
                           .state         = (uint8_t)monster->state,
                           .mode          = (uint8_t)motion.mode,
                           .once          = motion.once,
                           .plays         = motion.plays,
                           .facing        = motion.facing,
                           .life          = monster->asleep ? RECORD_ASLEEP : (uint16_t)SDL_min(life, RECORD_LIFE),
                           .curse         = (uint8_t)monster->curse,
                           .curse_percent = (uint16_t)SDL_clamp(monster->curse_percent, 0, UINT16_MAX),
                           .aura          = (uint8_t)monster->aura,
                           .aura_percent  = (uint16_t)SDL_clamp(monster->aura_percent, 0, UINT16_MAX),
                           .used          = monster->used,
                           .raised        = monster->raised,
                           .called        = monster->called,
                           .chilled       = monster->chill_time > 0,
                           .poison = (uint32_t)SDL_clamp(monster->poison * monster->poison_time * RECORD_UNIT, 0, 1e9),
                           .poison_time = (uint16_t)SDL_min(monster->poison_time, UINT16_MAX)};
}

int Monsters_CollectChanges(Monsters *monsters, MonsterRecord *result, int max) {
    const int total = (int)monsters->count;
    const int first = monsters->next_change;
    int       count = 0;
    for (int i = 0; i < total && count < max; i++) {
        const int           index   = (first + i) % total;
        Monster            *monster = &monsters->monsters[index];
        const MonsterRecord record  = Monsters__CreateRecord(monster, index);
        if (monster->fresh || !MonsterRecord_IsSame(&record, &monster->sent)) {
            monster->fresh        = false;
            monster->sent         = record;
            result[count++]       = record;
            monsters->next_change = index + 1;
        }
    }
    return count;
}

bool Monsters_ApplyRecord(Monsters *monsters, const MonsterRecord *record, bool old) {
    const PathGrid grid = LevelMap_GetCollision(monsters->map);
    const double   x    = SDL_min(record->x / RECORD_UNIT, grid.width - 1);
    const double   y    = SDL_min(record->y / RECORD_UNIT, grid.height - 1);
    if (record->index >= MAX_MONSTERS || record->state > MONSTER_STATE_DEAD || record->mode >= CHARACTER_MODE_COUNT ||
        record->curse >= CURSE_COUNT || record->aura >= CURSE_COUNT) {
        return false;
    }
    // Those out of graves come one after the other
    while (record->index >= monsters->count) {
        if (!record->called || monsters->kind_count == 0 || monsters->called_kind == NOBODY ||
            monsters->called_kind >= monsters->kind_count) {
            return false;
        }
        Monsters__Add(monsters, &monsters->kinds[monsters->called_kind], (PathPoint){(int)x, (int)y});
        monsters->monsters[monsters->count - 1].called = true;
        monsters->called_count++;
    }
    Monster              *monster = &monsters->monsters[record->index];
    const CharacterMotion motion  = {(CharacterMode)record->mode, record->once, record->plays, record->facing};
    const CharacterMotion before  = Character_GetMotion(monster->character);
    const bool            alive   = monster->state < MONSTER_STATE_DYING;
    const bool            dies    = alive && record->state >= MONSTER_STATE_DYING;
    monster->state                = (MonsterState)record->state;
    monster->asleep               = record->state == MONSTER_STATE_DEAD && record->life == RECORD_ASLEEP;
    monster->life                 = monster->asleep ? 0 : monster->max_life * (record->life / RECORD_LIFE);
    monster->curse                = (Curse)record->curse;
    monster->curse_percent        = record->curse_percent;
    monster->aura                 = (Curse)record->aura;
    monster->aura_percent         = record->aura_percent;
    monster->used                 = record->used;
    monster->raised               = record->raised;
    monster->chill_time           = record->chilled ? UNKNOWN_TIME : 0;
    monster->poison_time          = record->poison_time;
    monster->poison               = record->poison_time > 0 ? record->poison / RECORD_UNIT / record->poison_time : 0;
    monster->seen_x               = x;
    monster->seen_y               = y;
    if (old || Monsters__GetDistance(monster, x, y) > JUMP_DISTANCE) {
        monster->walker.x = x;
        monster->walker.y = y;
    }
    Character_SetMotion(monster->character, &motion);
    if (old || !motion.once || motion.plays == before.plays) {
        return dies && !old;
    }
    if (motion.mode == CHARACTER_MODE_DEATH) {
        Monsters__MakeNoise(monsters, monster, NOISE_DEATH);
    } else if (motion.mode == CHARACTER_MODE_GET_HIT) {
        Monsters__MakeNoise(monsters, monster, NOISE_HIT);
    } else if (monster->state == MONSTER_STATE_ATTACK && !monster->kind->shaman) {
        Monsters__MakeNoise(monsters, monster, NOISE_ATTACK);
    }
    return dies;
}

// Moves the images of those that somebody else controls
static void Monsters__Follow(Monsters *monsters, uint64_t delta) {
    const double part = SDL_min((double)delta / CATCH_UP_TIME, 1);
    for (size_t i = 0; i < monsters->count; i++) {
        Monster *monster = &monsters->monsters[i];
        if (Monsters__GetDistance(monster, monsters->hero_x, monsters->hero_y) >= ACTIVE_DISTANCE) {
            monster->walker.x = monster->seen_x;
            monster->walker.y = monster->seen_y;
            continue;
        }
        monster->walker.x += (monster->seen_x - monster->walker.x) * part;
        monster->walker.y += (monster->seen_y - monster->walker.y) * part;
        Monsters__UpdateColor(monster);
        Character_Update(monster->character, delta);
    }
}

int Monsters_TakePierced(Monsters *monsters) {
    return monsters->pierced_count == 0 ? NOBODY : monsters->pierced[--monsters->pierced_count];
}

bool Monsters_TakeShot(Monsters *monsters, MonsterShot *shot) {
    if (monsters->shot_count == 0) {
        return false;
    }
    *shot = monsters->shots[--monsters->shot_count];
    return true;
}

// Throws a monster away from somebody until something is in the way
static void Monsters__Push(const Monsters *monsters, Monster *monster, double distance, double from_x, double from_y) {
    const PathGrid grid   = LevelMap_GetCollision(monsters->map);
    Flight         flight = Flight_Start(monster->walker.x, monster->walker.y, monster->walker.x - from_x,
                                         monster->walker.y - from_y, distance);
    while (Flight_Move(&flight, &grid, PUSH_STEP) && !LevelMap_IsTownAt(monsters->map, flight.x, flight.y)) {
        monster->walker.x = flight.x;
        monster->walker.y = flight.y;
    }
    Walker_Stop(&monster->walker);
}

static void Monsters__Kill(Monsters *monsters, Monster *monster) {
    monster->life    = 0;
    monster->casting = false;
    Monsters__SetState(monster, MONSTER_STATE_DYING);
    Character_Play(monster->character, CHARACTER_MODE_DEATH);
    Monsters__MakeNoise(monsters, monster, NOISE_DEATH);
    for (size_t i = 0; monster->kind->raven && i < monsters->count; i++) {
        if (monsters->monsters[i].called && monsters->monsters[i].state < MONSTER_STATE_DYING) {
            Monsters__Kill(monsters, &monsters->monsters[i]); // They fall back into their graves
        }
    }
    for (size_t i = 0; monster->kind->coward && i < monsters->count; i++) {
        Monster *friend = &monsters->monsters[i];
        if (friend->kind == monster->kind && friend->state <= MONSTER_STATE_CHASE &&
            Monsters__GetDistance(friend, monster->walker.x, monster->walker.y) < SIGHT_DISTANCE) {
            friend->flee_time = FLEE_TIME + (uint32_t)Monsters__Random(monsters, 0, FLEE_TIME);
            Monsters__SetState(friend, MONSTER_STATE_FLEE);
        }
    }
}

static void Monsters__TakeBlow(Monsters *monsters, Monster *monster, const MonsterOrder *blow) {
    if (blow->poison > monster->poison * monster->poison_time && blow->poison_time > 0) { // The stronger one stays
        monster->poison      = blow->poison / blow->poison_time;
        monster->poison_time = blow->poison_time;
    }
    if (blow->convert_time > 0 && !monster->kind->unique) {
        monster->curse         = CURSE_CONVERT;
        monster->curse_percent = 100;
        monster->curse_time    = blow->convert_time;
    }
    monster->life -= blow->damage;
    if (monster->life < 1) { // Less than one point would be shown as nothing
        Monsters__Kill(monsters, monster);
        return;
    }
    // Unique monsters shake off effects sooner
    const uint32_t part = monster->kind->unique ? 2 : 1;
    monster->chill_time = SDL_max(monster->chill_time, blow->chill / part);
    monster->stun_time  = SDL_max(monster->stun_time, blow->stun / part);
    if (blow->push > 0 && !monster->kind->unique && !monster->kind->nest && !monster->kind->machine) {
        Monsters__Push(monsters, monster, blow->push, blow->x, blow->y);
    }
    if (monster->kind->nest || monster->kind->machine) {
        return; // It does not even move
    }
    // The dead know no fear, and the great ones are too proud
    const bool gives_up = !monster->gave_up && monster->life < monster->max_life * HURT_PART &&
                          !monster->kind->undead && !monster->kind->unique && !monster->kind->raven &&
                          Monsters__GetCurse(monster, CURSE_TAUNT) == 0 && !Monsters__IsTraitor(monster);
    if (gives_up) {
        monster->gave_up   = true; // Or not, but only once
        monster->flee_time = Monsters__IsLucky(monsters, HURT_CHANCE) ? HURT_TIME : monster->flee_time;
    }
    if (Combat_IsStaggering((int)blow->damage, monster->max_life)) {
        monster->casting = false;
        Monsters__SetState(monster, MONSTER_STATE_HIT);
        Character_Play(monster->character, CHARACTER_MODE_GET_HIT);
        Monsters__MakeNoise(monsters, monster, NOISE_HIT);
    } else if (gives_up && monster->flee_time > 0) {
        monster->warned  = false; // Brings those it finds
        monster->casting = false;
        Monsters__SetState(monster, MONSTER_STATE_FLEE);
    } else if (monster->state == MONSTER_STATE_IDLE) {
        Monsters__SetState(monster, MONSTER_STATE_CHASE); // Shots come from further away than it can see
    }
}

static bool Monsters__IsLucky(Monsters *monsters, int percent) {
    return percent > 0 && Monsters__Random(monsters, 0, 99) < percent;
}

// Takes a part of the life that is left, so it is best against those who have a lot of it
static double Monsters__Crush(Monsters *monsters, const Monster *monster, const Hit *hit,
                              const int resistances[ELEMENT_COUNT]) {
    if (!Monsters__IsLucky(monsters, hit->crush)) {
        return 0;
    }
    const int part = (monster->kind->unique ? CRUSH_UNIQUE : CRUSH_PART) / (hit->far ? 2 : 1);
    return monster->life * part * (100 - SDL_clamp(resistances[ELEMENT_PHYSICAL], -100, 100)) / 10000.0;
}

double Monsters_Hit(Monsters *monsters, int index, const Hit *hit) {
    Monster *monster = &monsters->monsters[index];
    if (!Monsters_IsAlive(monsters, index) || (hit->undead_only && !monster->kind->undead)) {
        return 0;
    }
    Fighter target = monster->kind->fighter;
    int     resistances[ELEMENT_COUNT];
    memcpy(resistances, monster->kind->resistances, sizeof(resistances));
    resistances[ELEMENT_PHYSICAL] -=
        Monsters__GetCurse(monster, CURSE_AMPLIFY) + Monsters__GetCurse(monster, CURSE_DECREPIFY);
    for (int i = ELEMENT_FIRE; i < ELEMENT_COUNT; i++) {
        const int lower =
            Monsters__GetCurse(monster, CURSE_LOWER_RESIST) + Monsters__GetCurse(monster, CURSE_CONVICTION);
        resistances[i] -= i == ELEMENT_MAGIC ? 0 : lower;
    }
    const Curse naked[] = {CURSE_CLOAK, CURSE_SIGHT, CURSE_BATTLE_CRY, CURSE_CONVICTION};
    for (size_t i = 0; i < sizeof(naked) / sizeof(naked[0]); i++) {
        target.defense -= target.defense * SDL_min(Monsters__GetCurse(monster, naked[i]), 100) / 100;
    }
    Hit against = *hit;
    if (monster->kind->undead) {
        against.fighter.attack_rating += hit->undead_attack;
        against.fighter.min_damage    += against.fighter.min_damage * hit->undead_damage / 100;
        against.fighter.max_damage    += against.fighter.max_damage * hit->undead_damage / 100;
    }
    if (monster->kind->demon) {
        against.fighter.attack_rating += hit->demon_attack;
        against.fighter.min_damage    += against.fighter.min_damage * hit->demon_damage / 100;
        against.fighter.max_damage    += against.fighter.max_damage * hit->demon_damage / 100;
    }
    target.defense -= target.defense * SDL_clamp(hit->defense_cut, 0, 100) / 100;
    if (hit->ignores_defense && !monster->kind->unique) {
        target.defense = 0;
    }
    double damage = Combat_Hit(&against, &target, resistances, &monsters->random);
    if (hit->weapon && damage <= 0) {
        return 0;
    }
    double poison      = Combat_GetPoison(&against, resistances, &monsters->random);
    int    poison_time = hit->poison_time > 0 ? hit->poison_time : POISON_TIME;
    if (hit->weapon) {
        damage += Monsters__Crush(monsters, monster, hit, resistances);
        if (Monsters__IsLucky(monsters, hit->wounds)) {
            poison      += WOUND_DAMAGE + (hit->fighter.level * WOUND_GAIN);
            poison_time  = SDL_max(poison_time, WOUND_TIME);
        }
    }
    const int stun =
        hit->weapon && Monsters__IsLucky(monsters, hit->freeze) ? SDL_max(hit->stun, FREEZE_TIME) : hit->stun;
    const double result = damage > 0 ? damage : (poison > 0 ? 1 : 0);
    if (result <= 0) {
        return 0;
    }
    const bool converts =
        hit->convert > 0 && !monster->kind->unique && Monsters__Random(monsters, 0, 99) < hit->convert;
    const MonsterOrder blow = {.type         = MONSTER_ORDER_BLOW,
                               .index        = (uint16_t)index,
                               .x            = monsters->hero_x,
                               .y            = monsters->hero_y,
                               .damage       = SDL_max(damage, 0),
                               .poison       = poison,
                               .poison_time  = (uint32_t)poison_time,
                               .chill        = (uint32_t)hit->chill,
                               .stun         = (uint32_t)stun,
                               .push         = hit->push,
                               .convert_time = converts ? (uint32_t)hit->convert_time : 0};
    if (hit->weapon) {
        monsters->healing += result * Monsters__GetCurse(monster, CURSE_LIFE_TAP) / 100;
    }
    if (monsters->remote) {
        Monsters__AddOrder(monsters, &blow);
        monster->life = SDL_max(monster->life - blow.damage, 1); // Until the next record tells the truth
    } else {
        Monsters__TakeBlow(monsters, monster, &blow);
    }
    if (hit->weapon && Monsters_IsAlive(monsters, index)) {
        // Where another computer moves them, they may be a few steps further already
        const double radius = monsters->remote ? REMOTE_RADIUS : EFFECT_RADIUS;
        const Circle here   = {monster->walker.x, monster->walker.y, radius};
        if (Monsters__IsLucky(monsters, hit->blind)) {
            Monsters_Curse(monsters, here, CURSE_BLIND, 100, BLIND_TIME);
        }
        if (Monsters__IsLucky(monsters, hit->scare)) {
            Monsters_Scare(monsters, here, FRIGHT_TIME);
        }
    }
    return result;
}

static bool Monsters__IsInside(const Monsters *monsters, int index, const Circle *circle) {
    const Monster *monster = &monsters->monsters[index];
    return Monsters_IsAlive(monsters, index) && Monsters__GetDistance(monster, circle->x, circle->y) <= circle->radius;
}

void Monsters_HitAll(Monsters *monsters, Circle circle, int except, const Hit *hit, MonsterKillCallback on_kill,
                     void *context) {
    const PathGrid  cover  = LevelMap_GetCover(monsters->map);
    const PathPoint center = {(int)floor(circle.x), (int)floor(circle.y)};
    for (int i = 0; i < (int)monsters->count; i++) {
        if (i == except || !Monsters__IsInside(monsters, i, &circle) ||
            !Walker_IsWayFree(&monsters->monsters[i].walker, &cover, center)) {
            continue;
        }
        Monsters_Hit(monsters, i, hit);
        if (!Monsters_IsAlive(monsters, i)) {
            on_kill(context, i);
        }
    }
}

void Monsters_Drain(Monsters *monsters, Circle circle, int percent) {
    if (monsters->remote) {
        Monsters__AddOrder(monsters, &(MonsterOrder){.type    = MONSTER_ORDER_DRAIN,
                                                     .x       = circle.x,
                                                     .y       = circle.y,
                                                     .radius  = circle.radius,
                                                     .percent = (uint16_t)percent});
        return;
    }
    for (int i = 0; i < (int)monsters->count; i++) {
        Monster *monster = &monsters->monsters[i];
        if (Monsters__IsInside(monsters, i, &circle)) {
            const int resistance = SDL_clamp(monster->kind->resistances[ELEMENT_LIGHTNING], 0, 100);
            monster->life        = SDL_max(monster->life * (1 - (percent * (100 - resistance) / 10000.0)), 1);
            if (monster->state == MONSTER_STATE_IDLE) {
                Monsters__SetState(monster, MONSTER_STATE_CHASE);
            }
        }
    }
}

void Monsters_Scare(Monsters *monsters, Circle circle, int milliseconds) {
    if (monsters->remote) {
        Monsters__AddOrder(monsters, &(MonsterOrder){.type   = MONSTER_ORDER_SCARE,
                                                     .x      = circle.x,
                                                     .y      = circle.y,
                                                     .radius = circle.radius,
                                                     .time   = (uint32_t)milliseconds});
        return;
    }
    for (int i = 0; i < (int)monsters->count; i++) {
        Monster *monster = &monsters->monsters[i];
        if (Monsters__IsInside(monsters, i, &circle) && !monster->kind->unique) {
            monster->flee_time = (uint32_t)milliseconds;
            monster->casting   = false;
            Monsters__SetState(monster, MONSTER_STATE_FLEE);
        }
    }
}

void Monsters_Curse(Monsters *monsters, Circle circle, Curse curse, int percent, int milliseconds) {
    if (monsters->remote) {
        Monsters__AddOrder(monsters, &(MonsterOrder){.type    = MONSTER_ORDER_CURSE,
                                                     .x       = circle.x,
                                                     .y       = circle.y,
                                                     .radius  = circle.radius,
                                                     .curse   = (uint8_t)curse,
                                                     .percent = (uint16_t)percent,
                                                     .time    = (uint32_t)milliseconds});
        return;
    }
    for (int i = 0; i < (int)monsters->count; i++) {
        Monster *monster = &monsters->monsters[i];
        if (Monsters__IsInside(monsters, i, &circle)) {
            monster->curse         = curse;
            monster->curse_percent = percent;
            monster->curse_time    = (uint32_t)milliseconds;
            if (curse == CURSE_TAUNT && monster->state < MONSTER_STATE_ATTACK) {
                Monsters__SetState(monster, MONSTER_STATE_CHASE);
            }
        }
    }
}

void Monsters_Touch(Monsters *monsters, Circle circle, Curse aura, int percent, int milliseconds) {
    if (monsters->remote) {
        Monsters__AddOrder(monsters, &(MonsterOrder){.type    = MONSTER_ORDER_AURA,
                                                     .x       = circle.x,
                                                     .y       = circle.y,
                                                     .radius  = circle.radius,
                                                     .curse   = (uint8_t)aura,
                                                     .percent = (uint16_t)percent,
                                                     .time    = (uint32_t)milliseconds});
        return;
    }
    for (int i = 0; i < (int)monsters->count; i++) {
        if (Monsters__IsInside(monsters, i, &circle)) {
            Monster *monster      = &monsters->monsters[i];
            monster->aura         = aura;
            monster->aura_percent = percent;
            monster->aura_time    = (uint32_t)milliseconds;
        }
    }
}

double Monsters_TakeHealing(Monsters *monsters) {
    const double result = monsters->healing;
    monsters->healing   = 0;
    return result;
}

int Monsters_FindCorpse(const Monsters *monsters, Circle circle) {
    int result = NOBODY;
    for (int i = 0; i < (int)monsters->count; i++) {
        const Monster *monster  = &monsters->monsters[i];
        const double   distance = Monsters__GetDistance(monster, circle.x, circle.y);
        if (monster->state == MONSTER_STATE_DEAD && !monster->used && distance <= circle.radius) {
            result        = i;
            circle.radius = distance;
        }
    }
    return result;
}

int Monsters_TakeCorpse(Monsters *monsters, Circle circle) {
    const int result = Monsters_FindCorpse(monsters, circle);
    if (result != NOBODY) {
        monsters->monsters[result].used = true;
        if (monsters->remote) {
            Monsters__AddOrder(monsters, &(MonsterOrder){.type = MONSTER_ORDER_USE, .index = (uint16_t)result});
        }
    }
    return result;
}

void Monsters_Obey(Monsters *monsters, const MonsterOrder *order, MonsterKillCallback on_kill, void *context) {
    const Circle circle  = {order->x, order->y, order->radius};
    const int    time    = (int)SDL_min(order->time, 3600000);
    Monster     *monster = order->index < monsters->count ? &monsters->monsters[order->index] : NULL;
    if (monsters->remote || order->curse >= CURSE_COUNT) {
        return; // The other player will repeat what matters
    }
    switch (order->type) {
    case MONSTER_ORDER_BLOW:
        if (monster != NULL && monster->state < MONSTER_STATE_DYING) {
            Monsters__TakeBlow(monsters, monster, order);
            if (monster->state == MONSTER_STATE_DYING) {
                on_kill(context, order->index);
            }
        }
        break;
    case MONSTER_ORDER_CURSE:
        Monsters_Curse(monsters, circle, (Curse)order->curse, order->percent, time);
        break;
    case MONSTER_ORDER_AURA:
        Monsters_Touch(monsters, circle, (Curse)order->curse, order->percent, time);
        break;
    case MONSTER_ORDER_SCARE:
        Monsters_Scare(monsters, circle, time);
        break;
    case MONSTER_ORDER_DRAIN:
        Monsters_Drain(monsters, circle, SDL_min(order->percent, 100));
        break;
    case MONSTER_ORDER_USE:
        if (monster != NULL && monster->state == MONSTER_STATE_DEAD) {
            monster->used = true;
        }
        break;
    default:
        break;
    }
}

static void Monsters__Draw(void *context, int screen_x, int screen_y) { Character_Draw(context, screen_x, screen_y); }

static void Monsters__DrawShadow(void *context, int screen_x, int screen_y) {
    Character_DrawShadow(context, screen_x, screen_y);
}

static void Monsters__DrawNothing(void *context, int screen_x, int screen_y) {
    (void)context;
    (void)screen_x;
    (void)screen_y;
}

size_t Monsters_GetCount(const Monsters *monsters) { return monsters->count; }

size_t Monsters_GetObjectCount(const Monsters *monsters) {
    return monsters->count + (size_t)monsters->ally_count + (size_t)monsters->guest_count;
}

void Monsters_GetMapObjects(Monsters *monsters, MapObject *result) {
    for (size_t i = 0; i < monsters->count; i++) {
        const Monster *monster = &monsters->monsters[i];
        result[i]              = (MapObject){monster->walker.x,
                                             monster->walker.y,
                                             Monsters__Draw,
                                             monster->character,
                                             monster->state == MONSTER_STATE_DEAD,
                                             NULL};
        if (monster->used) {
            result[i].draw = Monsters__DrawNothing;
        }
        if (monster->state != MONSTER_STATE_DEAD) {
            result[i].draw_shadow = Monsters__DrawShadow;
        }
    }
    for (int i = 0; i < monsters->ally_count; i++) {
        const Monster *ally = &monsters->allies[i];
        result[monsters->count + i] =
            (MapObject){ally->walker.x, ally->walker.y, Monsters__Draw, ally->character, false, Monsters__DrawShadow};
    }
    for (int i = 0; i < monsters->guest_count; i++) {
        const Monster *guest                               = &monsters->guests[i];
        result[monsters->count + monsters->ally_count + i] = (MapObject){
            guest->walker.x, guest->walker.y, Monsters__Draw, guest->character, false, Monsters__DrawShadow};
    }
}

int Monsters_GetLight(const Monsters *monsters, int index, double *x, double *y) {
    const int      count   = (int)monsters->count;
    const int      allies  = count + monsters->ally_count;
    const Monster *monster = index < count    ? &monsters->monsters[index]
                             : index < allies ? &monsters->allies[index - count]
                                              : &monsters->guests[index - allies];
    *x                     = monster->walker.x;
    *y                     = monster->walker.y;
    return monster->state < MONSTER_STATE_DYING ? monster->kind->light : 0;
}

int Monsters_FindAt(Monsters *monsters, int world_x, int world_y) {
    int    result = NOBODY;
    double depth  = 0;
    for (size_t i = 0; i < monsters->count; i++) {
        const Monster *monster = &monsters->monsters[i];
        double         x;
        double         y;
        LevelMap_SubtileToWorld(monster->walker.x, monster->walker.y, &x, &y);
        // Do not decode images of those far away
        if (monster->state >= MONSTER_STATE_DYING || fabs(x - world_x) > 200 || fabs(y - world_y) > 200) {
            continue;
        }
        SDL_Rect        bounds  = Character_GetBounds(monster->character);
        const SDL_Point point   = {world_x, world_y};
        bounds.x               += (int)floor(x);
        bounds.y               += (int)floor(y);
        if (SDL_PointInRect(&point, &bounds) && (result == NOBODY || y > depth)) {
            result = (int)i;
            depth  = y;
        }
    }
    return result;
}

int Monsters_FindNear(const Monsters *monsters, double x, double y, double radius) {
    int result = NOBODY;
    for (size_t i = 0; i < monsters->count; i++) {
        const double distance = Monsters__GetDistance(&monsters->monsters[i], x, y);
        if (distance <= radius && Monsters_IsAlive(monsters, (int)i)) {
            result = (int)i;
            radius = distance;
        }
    }
    return result;
}

const char *Monsters_GetName(const Monsters *monsters, int index) { return monsters->monsters[index].kind->name; }

bool Monsters_WasRaised(const Monsters *monsters, int index) { return monsters->monsters[index].raised; }

bool Monsters_IsUnique(const Monsters *monsters, int index) { return monsters->monsters[index].kind->unique; }

bool Monsters_IsAlive(const Monsters *monsters, int index) {
    return monsters->monsters[index].state < MONSTER_STATE_DYING;
}

double Monsters_GetLife(const Monsters *monsters, int index) {
    return monsters->monsters[index].life / monsters->monsters[index].max_life;
}

int Monsters_GetMaxLife(const Monsters *monsters, int index) { return monsters->monsters[index].max_life; }

int Monsters_GetLevel(const Monsters *monsters, int index) { return monsters->monsters[index].kind->fighter.level; }

const char *Monsters_GetTreasure(const Monsters *monsters, int index) {
    return monsters->monsters[index].kind->treasure;
}

int Monsters_GetExperience(const Monsters *monsters, int index) { return monsters->monsters[index].kind->experience; }

void Monsters_GetPosition(const Monsters *monsters, int index, double *x, double *y) {
    *x = monsters->monsters[index].walker.x;
    *y = monsters->monsters[index].walker.y;
}
