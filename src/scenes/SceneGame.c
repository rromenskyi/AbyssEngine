#include "SceneGame.h"
#include "../audio/GameSound.h"
#include "../audio/Voice.h"
#include "../common/Chests.h"
#include "../common/Combat.h"
#include "../common/FileManager.h"
#include "../common/Flight.h"
#include "../common/GameText.h"
#include "../common/Globals.h"
#include "../common/HeroPace.h"
#include "../common/HeroSync.h"
#include "../common/Hirelings.h"
#include "../common/ItemMagic.h"
#include "../common/Logging.h"
#include "../common/Quests.h"
#include "../common/Regions.h"
#include "../common/ResourcePaths.h"
#include "../common/Shop.h"
#include "../common/Treasure.h"
#include "../common/Updater.h"
#include "../common/Walker.h"
#include "../common/WeaponSounds.h"
#include "../common/Wilderness.h"
#include "../common/World.h"
#include "../drawing/Button.h"
#include "../drawing/Character.h"
#include "../drawing/ChatPanel.h"
#include "../drawing/Companions.h"
#include "../drawing/Dialog.h"
#include "../drawing/Draw.h"
#include "../drawing/GameMenu.h"
#include "../drawing/GamePanels.h"
#include "../drawing/Halo.h"
#include "../drawing/HelpPanel.h"
#include "../drawing/Label.h"
#include "../drawing/LevelMap.h"
#include "../drawing/Lights.h"
#include "../drawing/Loot.h"
#include "../drawing/Missiles.h"
#include "../drawing/Monsters.h"
#include "../drawing/Population.h"
#include "../drawing/QuestPanel.h"
#include "../drawing/Screen.h"
#include "../drawing/SkillEffects.h"
#include "../managers/AudioManager.h"
#include "../managers/InputManager.h"
#include "../managers/TouchManager.h"
#include "../managers/VideoManager.h"
#include "SceneHeroList.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define REVIVE_DELAY       1500 // Milliseconds in which touches still belong to the fight
#define PI                 3.14159265358979323846
#define VIEW_WIDTH         800
#define MAX_PENDING        512
#define GOODBYE_STEP       10 // Milliseconds
#define GOODBYE_STEPS      30
#define SHARE_DISTANCE     60  // How far away from the hero others may kill something for both of them
#define CHANGES_INTERVAL   100 // Milliseconds between two reports about monsters
#define VIEW_HEIGHT        600
#define THING_RANGE        4.5
#define STASH_RANGE        3 // Subtiles
#define WARP_RANGE         3
#define WARP_LIMIT         10  // The way may end a bit earlier
#define MIN_REGION         500 // Smaller places without a way out are not entered
#define SHOT_RANGE         25
#define CAST_SIGHT         12 // Of skills that answer a blow
#define AIM_RANGE          20 // In which buttons find somebody to fight
#define AIM_AHEAD          8  // Without anybody, in front of the hero
#define AIM_SCALE          4  // How much further than the finger the hero aims
#define THROW_RANGE        14 // Our own choice
#define SWING_REACH        1.5
#define LOOT_RANGE         2
#define MAX_PLATES         64
#define MAX_LIGHTS         256   // As many as there can be missiles
#define CAVE_BRIGHTNESS    0.18F // These are our own choice
#define ECLIPSE_BRIGHTNESS 0.38F
#define HERO_LIGHT         420  // Pixels
#define DAWN_BRIGHTNESS    0.5F // Of the Den of Evil after it was cleared
#define DAWN_TIME          4000 // Milliseconds until it is that bright
#define RAY_DISTANCE       22   // Subtiles between two rays
#define RAY_COUNT          256
#define RAY_LIGHT          300
#define MIN_LIGHT          160
#define LIGHT_UNIT         40
#define TORCH_LIGHT        260
#define MISSILE_LIGHT      140
#define PLATE_HEIGHT       17
#define GOLD_CODE          "gld"
#define DASH_RANGE         25 // Subtiles
#define DASH_STEP          0.25
#define CHARGE_SPEED       28 // Subtiles per second
#define LEAP_SPEED         26
#define WHIRL_SPEED        13
#define WHIRL_PAUSE        160 // Milliseconds between two blows
#define WHIRL_TURN         40.0
#define LANDING_RADIUS     2.5
#define LANDING_STUN       400
#define SEARCH_RADIUS      3
#define POTION_LEVELS      12 // Better potions come with every step of this many levels
#define TELEPORT_SOUND     "ESOUND_SORCERESS_TELEPORT"
#define SEARCH_SOUND       "ESOUND_BARBARIAN_FINDOBJECT"
#define HIT_RANGE          2.6
#define HIDDEN_ROLLS       2   // How often a body or a hiding place may have something
#define BODY_ROLLS         50  // Until something falls out
#define BODY_LUCK          200 // Percent, as if the hero had things for it
#define FLIES_SOUND        "ESOUND_OBJECT_FLIES_LOOP"
#define FLIES_RANGE        14 // Subtiles
#define FEW_LEFT           5  // From this number on every kill in the Den of Evil is announced

#define RING_CODE       "rin"
#define RING_LEVEL      15
#define PORTAL_RANGE    2 // Subtiles
#define PORTAL_DISTANCE 4 // Between a new portal and the hero
#define PORTAL_TOKEN    "tp"
#define PORTAL_MODE     "on"
#define PORTAL_SPEED    200
#define PORTAL_SOUND    "ESOUND_PLAYER_TOWNPORTAL_CAST"
#define KICK_SOUND      "ESOUND_WEAPON_KICK"
#define MAX_NOISES      8
#define WAYPOINT_SOUND  "ESOUND_OBJECT_WAYPOINT_OPEN"
#define TRAVEL_SOUND    "ESOUND_PLAYER_TOWNPORTAL_ENTER"
#define SACRIFICE_PART  2 // The parameter with the percent of the damage it costs
#define HELP_HINT       "H: help"
#define HIRE_LEVEL      8 // Kashya offers rogues to those who are as experienced, or have killed Blood Raven
#define OFFER_COUNT     3

enum PortalEnd { PORTAL_IN_TOWN, PORTAL_OUTSIDE, PORTAL_END_COUNT };

// Everybody can use all portals. An end is named by a single number: twice that of the player plus the end.
#define NO_PORTAL         (-1)
#define PORTAL_ENDS       (SESSION_MAX_PLAYERS * PORTAL_END_COUNT)
#define PORTAL_SPACE      5   // Subtiles between the portals of two players in the town
#define NEIGHBOR_SIGHT    26  // Tiles to the edge from where one can look behind it
#define NEIGHBOR_INTERVAL 300 // Milliseconds
#define RACK_LEVEL        84  // There are no groups of better weapons
#define FORGE_GIFTS       4
#define FORGE_RUNES       11
#define MAX_SLEEPERS      3
#define WAVE_COUNT        5
#define THRONE_SIGHT      40 // Subtiles
#define CAPTIVES          5  // In each cage
#define CAGE_ID           58 // Numbers in the layouts
#define LARZUK_ID         126
#define FIRST_ANCIENT_ID  24
#define CAGE_TABLE_ID     508
#define CATAPULT_EAST_ID  12
#define CATAPULT_SOUTH_ID 13
#define WIRT_TABLE_ID     268
#define WIRT_X            47 // Where his body lies in Tristram, in subtiles
#define WIRT_Y            177
#define REST_TIME         3000 // Milliseconds until the Ancients go back to sleep
#define ANYA_TABLE_ID     558
#define FROZEN_ANYA       "Frozen Anya" // Not the name of a person, nobody can talk to her
#define GIFT_LEVEL        35
#define SEAL_LORDS        3
#define MAP_WAYS          16   // To other levels that the map shows at most
#define TITLE_TIME        3200 // Milliseconds that the name of a new level stays in the middle
#define TITLE_RISE        400
#define TITLE_FADE        1000
#define TITLE_Y           150  // Above the head of the hero
#define COMPLAINT_PAUSE   4000 // Milliseconds, whoever holds the button does not want to hear it all the time
#define PORTAL_INTERVAL   2000 // Milliseconds, for those who came later

// Areas have the ids of their levels. The town of the first act is on the map of the Blood Moor.
#define AREA_COUNT SESSION_MAX_AREAS
#define NO_AREA    0

// A map with everything on it. Areas stay as they are while the hero is in another one.
// Monsters that come together
typedef struct Wave {
    int first;
    int count;
} Wave;

typedef struct Area {
    LevelMap   *map; // NULL until the hero gets there
    Population *population;
    Monsters   *monsters;
    Loot       *loot;
    int         bosses[REGION_GUARDS + 2]; // Their death ends a quest
    int         boss_count;
    bool        boss_dead;
    int         lords[SEAL_LORDS];      // Guard the seals of Diablo
    int         sleepers[MAX_SLEEPERS]; // Diablo himself, or the Ancients
    int         sleeper_count;
    Wave        waves[WAVE_COUNT]; // The servants of Baal
    bool        awake;
} Area;

// The name of something on the ground
typedef struct NamePlate {
    SDL_Rect area; // On the screen
    int      loot;
} NamePlate;

// Connects a place outside with the town
typedef struct Portal {
    bool      open;
    int       areas[PORTAL_END_COUNT];
    PathPoint cells[PORTAL_END_COUNT];
} Portal;

typedef struct SceneGame {
    World       *world;
    Area         areas[AREA_COUNT];
    unsigned     passages; // Bits of Passage that somebody else in the company has opened
    int          area;     // The hero is in, the next four belong to it
    LevelMap    *map;
    Population  *population;
    Monsters    *monsters;
    Loot        *loot;
    Missiles    *missiles;
    DataTable   *treasures;
    uint32_t     random;
    MapObject   *objects; // The population, the monsters, the loot and the hero, sorted by depth
    size_t       object_capacity;
    Character   *hero;
    HeroLook     look; // What the images of the hero show
    DataTable   *sounds;
    GameSound    portal_sound;
    GameSound    travel_sound;
    GameSound    waypoint_sound;
    GameSound    flies_sound;
    Halo        *bones;        // Around the hero, NULL until they are needed
    Character   *portal_image; // Shared by all, NULL until one is opened
    Portal       portals[SESSION_MAX_PLAYERS];
    PathPoint    rays[RAY_COUNT]; // Where light falls into the Den of Evil after it was cleared
    int          ray_count;
    uint64_t     dawn; // Milliseconds since then
    int          slot; // Of the own portal, the number of the player
    uint64_t     portal_time;
    uint64_t     neighbor_time;
    uint64_t     complaint_time; // Milliseconds until the hero may complain again
    MapPanel    *map_panel;
    GameMenu    *menu;
    HelpPanel   *help;
    Lights      *lights;
    int          found_portal;  // The end below the mouse, or NO_PORTAL
    int          wanted_portal; // The hero is walking to
    int          found_warp;    // The way to another area below the mouse, or NO_WARP
    int          wanted_warp;   // The hero is walking to, or NO_WARP
    int          service;       // The quest whose giver waits for an item, or zero
    bool         rescuer;       // Has opened a cage in the highlands
    bool         has_leg;       // Of Wirt, there is only one in each game
    uint64_t     rest_time;     // How long nobody is with the Ancients
    bool         escorted;      // The hireling is on the map
    bool         promoted;      // The hireling has a new level
    HeroHireling offers[OFFER_COUNT];
    Person       offer_agent;
    int          offer_level; // Of the hero when they were made, or zero
    int          stones;      // How many of the Cairn Stones were touched in the right order
    HeroShape    shape;       // The hero looks like that
    bool         dashing;     // On the way to another place, faster than walking
    double       dash_x;      // Where it ends
    double       dash_y;
    double       dash_speed;
    double       dash_time; // Until the next blow on the way, in milliseconds
    Hit          dash_hit;
    int          pulse_times[SKILL_SLOT_COUNT]; // Until auras and buffs do something again, in milliseconds
    bool         in_pass;                       // The hero was there at the last update, so it was not entered just now
    Companions  *companions;                    // NULL if the hero is alone
    ChatPanel   *chat;                          // The same
    bool         talking;
    int16_t      voice[VOICE_PACKET];
    size_t       voice_count;
    int          player_count;
    int          entered;      // The area the others know about
    uint64_t     changes_time; // Since the monsters were sent
    int          hurt;         // By monsters that another player controls
    bool         had_allies;   // The others think so
    uint32_t     visits[SESSION_MAX_PLAYERS];
    bool         asked; // The host for an item that lies on the ground
    GamePanels  *panels;
    Dialog      *dialog;
    unsigned     gossip[PERSON_COUNT]; // How often they were asked
    Label       *level_label;
    Label       *title_label; // The same name, large for a moment
    uint64_t     title_time;  // Milliseconds left
    Label       *help_label;
    Label       *waiting_label; // For the host
    Button      *alone_button;
    Label       *name_label;
    Label       *foe_label;
    Label       *loot_label;
    int          found; // The loot below the mouse, or NO_LOOT
    NamePlate    plates[MAX_PLATES];
    int          plate_count;
    int          wanted;    // The loot the hero is walking to, or NO_LOOT
    int          foe;       // The monster below the mouse, or NOBODY
    int          named_foe; // The monster the label is for, or NOBODY
    int          victim;    // The monster the hero attacks, or NOBODY
    PathPoint    victim_cell;
    bool         attacking;
    bool         shooting; // The attack is a shot
    bool         standing; // The hero attacks without walking as long as the button and Shift are held
    bool         swing;    // At least one such attack is still to come
    bool         busy;     // The hero attacks or was hit and cannot walk
    bool         dead;
    int          skill;   // The hero attacks with, or NO_SKILL
    bool         casting; // The right mouse button is held and repeats its skill
    bool         right_was_down;
    int          hovered; // Whoever is below the mouse, or NOBODY
    int          named;   // Whoever the name label is for, or NOBODY
    int          visited; // The stash, chest or trader the hero is walking to, or NOBODY
    int          trader;  // Whoever the hero talks to or trades with, or NOBODY
    int          name_x;  // In the world
    int          name_y;
    int          level;     // Id of the level the hero is in
    Walker       walker;    // The hero, in subtiles
    PathPoint    target;    // The subtile the current path was made for
    bool         following; // The hero walks to the mouse until the button is released
    bool         mouse_was_down;
    bool         escape_was_down;
    TouchButton  button; // The one of the fight that is used, or TOUCH_BUTTON_COUNT
    bool         resume; // The finger that was walking before is still there
    double       aim_x;  // Where the button fights, instead of the mouse
    double       aim_y;
    int          aim_foe;
    double       face_x; // Where the hero went last
    double       face_y;
    bool         revive_was_down; // For fingers, which have no Escape
    uint64_t     dead_time;
    bool         run_was_down;
    double       hero_time; // Milliseconds of the animation that were not shown yet
    bool         tab_was_down;
} SceneGame;

static HeroSave current_hero;
static Network *current_network;
static uint32_t shared_seed; // Of the world of the host. It stays when the connection breaks
static bool     has_shared_seed;

DEFINE_SCENE_CALLBACKS(Game);

void Game_SetHero(const HeroSave *hero) {
    current_hero = *hero;
    HeroSync_StartGame(hero->id); // From now on no other copy may replace it
}

Difficulty Game_GetDifficulty(void) { return current_hero.difficulty; }

bool Game_SetDifficulty(Difficulty difficulty) {
    if (!HeroSave_IsOpen(&current_hero, difficulty)) {
        return false;
    }
    HeroSave_SetDifficulty(&current_hero, difficulty);
    return true;
}

void Game_SetNetwork(Network *network) {
    Network_Destroy(&current_network);
    current_network = network;
    has_shared_seed = network != NULL;
    shared_seed     = network == NULL ? 0 : Session_GetSeed(Network_GetSession(network));
}

SessionHero Game_GetSessionHero(void) {
    static const Inventory nothing;
    SessionHero            result = {.build      = (uint32_t)Updater_GetOwnBuild(),
                                     .hero_class = (uint8_t)current_hero.hero_class,
                                     .level      = (uint8_t)current_hero.level,
                                     .look       = HeroLook_Create(&nothing)};
    snprintf(result.name, sizeof(result.name), "%s", current_hero.name);
    return result;
}

// The same hero always gets the same map
uint32_t Game_GetHeroSeed(void) {
    uint32_t seed = 5381;
    for (const char *ch = current_hero.name; *ch != '\0'; ch++) {
        seed = (seed * 33) ^ (uint8_t)*ch;
    }
    return seed;
}

static uint32_t Game__GetSeed(void) { return has_shared_seed ? shared_seed : Game_GetHeroSeed(); }

static void Game__SetHeroPosition(SceneGame *scene, PathPoint subtile) {
    Walker_Place(&scene->walker, subtile);
    scene->target = subtile;
}

// The entrance itself may be blocked, use the closest free subtile then
static PathPoint Game__FindFreeSubtile(const LevelMap *map, PathPoint origin) {
    const PathGrid grid   = LevelMap_GetCollision(map);
    PathPoint      result = origin;
    int            best   = -1;
    for (int y = 0; y < grid.height; y++) {
        for (int x = 0; x < grid.width; x++) {
            const int distance = ((x - origin.x) * (x - origin.x)) + ((y - origin.y) * (y - origin.y));
            if (!PathFinder_IsBlocked(&grid, x, y) && (best < 0 || distance < best)) {
                best   = distance;
                result = (PathPoint){x, y};
            }
        }
    }
    return result;
}

static bool Game__IsInTown(const SceneGame *scene) { return LevelMap_IsTown(scene->map, scene->level); }

// Shows the name and plays the music of the level the hero is in
static void Game__UpdateLevel(SceneGame *scene) {
    const int level = LevelMap_GetLevelAt(scene->map, scene->walker.x, scene->walker.y);
    if (level == scene->level) {
        return;
    }
    scene->level = level;
    Label_SetText(scene->level_label, LevelMap_GetName(scene->map, level));
    Label_SetText(scene->title_label, LevelMap_GetName(scene->map, level));
    scene->title_time = TITLE_TIME;
    GamePanels_SetInTown(scene->panels, Game__IsInTown(scene));
    GamePanels_SetAct(scene->panels, LevelMap_GetAct(scene->map));
    const LevelInfo *info = World_Find(scene->world, level);
    char             music[128];
    if (info != NULL && GameSound_FindMusic(scene->sounds, info->sound, music, sizeof(music))) {
        AudioManager_PlayMusic(music, true);
    }
}

// Finds the free subtile closest to the way to another area from where the hero can go on
static PathPoint Game__FindArrival(const LevelMap *map, PathPoint warp) {
    const PathGrid grid   = LevelMap_GetCollision(map);
    const size_t   cells  = (size_t)grid.width * (size_t)grid.height;
    uint8_t       *closed = malloc(cells); // Everything that is blocked or too small
    PathPoint      result = warp;
    FAIL_IF_NULL(closed);
    memcpy(closed, grid.blocked, cells);
    const PathGrid rest = {grid.width, grid.height, closed};
    for (;;) {
        int best = -1;
        for (int y = 0; y < grid.height; y++) {
            for (int x = 0; x < grid.width; x++) {
                const int distance = ((x - warp.x) * (x - warp.x)) + ((y - warp.y) * (y - warp.y));
                if (!PathFinder_IsBlocked(&rest, x, y) && (best < 0 || distance < best)) {
                    best   = distance;
                    result = (PathPoint){x, y};
                }
            }
        }
        if (best < 0) {
            break;
        }
        bool *reachable = PathFinder_FindReachable(&rest, result);
        FAIL_IF_NULL(reachable);
        size_t size = 0;
        for (size_t i = 0; i < cells; i++) {
            size      += reachable[i];
            closed[i] |= reachable[i];
        }
        free(reachable);
        if (size >= MIN_REGION) {
            break;
        }
    }
    free(closed);
    return result;
}

// Finds a free place in sight of the center, some steps away if possible
static PathPoint Game__FindPortalPlace(const LevelMap *map, PathPoint center) {
    const PathGrid grid   = LevelMap_GetCollision(map);
    const Walker   origin = {.x = center.x + 0.5, .y = center.y + 0.5};
    PathPoint      result = center;
    double         best   = PORTAL_DISTANCE;
    for (int y = -PORTAL_DISTANCE; y <= PORTAL_DISTANCE; y++) {
        for (int x = -PORTAL_DISTANCE; x <= PORTAL_DISTANCE; x++) {
            const PathPoint cell  = {center.x + x, center.y + y};
            const double    error = fabs(hypot(x, y) - PORTAL_DISTANCE);
            if (error < best && !PathFinder_IsBlocked(&grid, cell.x, cell.y) &&
                Walker_IsWayFree(&origin, &grid, cell)) {
                best   = error;
                result = cell;
            }
        }
    }
    return result;
}

// Portals that quests open. They are there for everybody in the company, also for those who have not got that far.
#define CAGE_COUNT 3
#define ANYA_X     94 // Where she stands in the town, in subtiles
#define ANYA_Y     40
#define SEAL_COUNT 5 // Of Diablo. Each one counts as a passage that is open from then on

typedef enum Passage {
    PASSAGE_TRISTRAM,
    PASSAGE_CANYON,
    PASSAGE_DURIEL,
    PASSAGE_HELL,
    PASSAGE_DURANCE,
    PASSAGE_SEAL,
    PASSAGE_CAGE      = PASSAGE_SEAL + SEAL_COUNT,
    PASSAGE_HARROGATH = PASSAGE_CAGE + CAGE_COUNT, // From the fortress
    PASSAGE_TEMPLE,                                // Of Nihlathak
    PASSAGE_ALTAR,                                 // The Ancients have come to life
    PASSAGE_KEEP,                                  // Behind them
    PASSAGE_WORLDSTONE,                            // Where Baal went
    PASSAGE_END,                                   // Back to Harrogath
    PASSAGE_COWS,                                  // From the camp of the rogues
    PASSAGE_COUNT
} Passage;

static int Game__GetPassageArea(Passage passage) {
    if (passage >= PASSAGE_SEAL && passage < PASSAGE_CAGE) {
        return LEVEL_ID_SANCTUARY;
    }
    if (passage >= PASSAGE_CAGE && passage < PASSAGE_HARROGATH) {
        return LEVEL_ID_HIGHLANDS;
    }
    switch (passage) {
    case PASSAGE_HARROGATH:
        return LEVEL_ID_FORTRESS;
    case PASSAGE_TEMPLE:
        return LEVEL_ID_ACT_5_TOWN;
    case PASSAGE_ALTAR:
    case PASSAGE_KEEP:
        return LEVEL_ID_SUMMIT;
    case PASSAGE_WORLDSTONE:
        return LEVEL_ID_THRONE;
    case PASSAGE_END:
        return LEVEL_ID_WORLDSTONE;
    case PASSAGE_COWS:
        return LEVEL_ID_BLOOD_MOOR;
    case PASSAGE_TRISTRAM:
        return LEVEL_ID_STONY_FIELD;
    case PASSAGE_CANYON:
        return LEVEL_ID_ARCANE;
    case PASSAGE_HELL:
        return LEVEL_ID_MEPHISTO;
    case PASSAGE_DURANCE:
        return LEVEL_ID_TRAVINCAL;
    default:
        return Quests_GetTrueTomb(Game__GetSeed());
    }
}

static bool Game__IsPassageOpen(const SceneGame *scene, Passage passage) {
    bool own = (scene->passages & (1U << passage)) != 0;
    switch (passage) {
    case PASSAGE_TRISTRAM:
        own |= GamePanels_GetQuest(scene->panels, QUEST_CAIN) >= CAIN_QUEST_OPENED;
        break;
    case PASSAGE_CANYON:
        own |= GamePanels_GetQuest(scene->panels, QUEST_ARCANE) >= QUEST_STAGE_DONE;
        break;
    case PASSAGE_HELL:
        own |= GamePanels_GetQuest(scene->panels, QUEST_GUARDIAN) >= QUEST_STAGE_DONE;
        break;
    case PASSAGE_DURANCE:
        own |= (GamePanels_GetQuest(scene->panels, QUEST_KHALIM) & KHALIM_QUEST_SMASHED) != 0;
        break;
    case PASSAGE_DURIEL:
        own |= (GamePanels_GetQuest(scene->panels, QUEST_STAFF) & STAFF_QUEST_PLACED) != 0;
        break;
    case PASSAGE_HARROGATH:
        own |= GamePanels_GetQuest(scene->panels, QUEST_DIABLO) >= QUEST_STAGE_DONE;
        break;
    case PASSAGE_TEMPLE:
        own |= GamePanels_GetQuest(scene->panels, QUEST_BETRAYAL) >= QUEST_STAGE_GIVEN;
        break;
    case PASSAGE_KEEP:
        own |= GamePanels_GetQuest(scene->panels, QUEST_ANCIENTS) >= QUEST_STAGE_DONE;
        break;
    default: // Seals and cages are closed again in the next game
        break;
    }
    return own;
}

// Does nothing if there is one already
static void Game__AddPortal(const Area *area, PathPoint cell, int level, const char *palette) {
    for (int i = 0; i < (int)Population_GetCount(area->population); i++) {
        int other;
        if (Population_GetUse(area->population, i, &other) == THING_USE_PORTAL && other == level) {
            return;
        }
    }
    Population_AddPortal(area->population, cell, level, palette);
}

static void Game__Wake(Area *area) {
    area->awake = true;
    for (int i = 0; i < area->sleeper_count; i++) {
        Monsters_Show(area->monsters, area->sleepers[i]);
    }
}

// Behind the gates in the mountains, NO_AREA elsewhere
static int Game__GetHell(int area) {
    if (area == LEVEL_ID_HIGHLANDS || area == LEVEL_ID_PLATEAU) {
        return LEVEL_ID_HELL_1 + area - LEVEL_ID_HIGHLANDS;
    }
    return area == LEVEL_ID_TUNDRA ? LEVEL_ID_HELL_1 + 2 : NO_AREA;
}

static bool Game__HasPerson(const Area *area, const char *name) {
    for (int i = 0; i < (int)Population_GetCount(area->population); i++) {
        const char *other = Population_GetName(area->population, i);
        if (other != NULL && strcmp(name, other) == 0) {
            return true;
        }
    }
    return false;
}

static void Game__AddPerson(const Area *area, PathPoint cell, const char *token, const char *name) {
    if (!Game__HasPerson(area, name)) {
        Population_AddPerson(area->population, Game__FindFreeSubtile(area->map, cell), token, name, PEOPLE_GROUP_NONE,
                             PALETTE_ACT_5);
    }
}

// Larzuk is in no layout, only the place where he stands. Anya comes after she was freed, and then the traitor leaves.
static void Game__PlaceTownspeople(const SceneGame *scene, const Area *area) {
    uint32_t         count;
    const DS1Object *objects = LevelMap_GetObjects(area->map, &count);
    for (uint32_t i = 0; i < count; i++) {
        if (objects[i].type == DS1_OBJECT_ITEM && objects[i].id == LARZUK_ID) {
            Game__AddPerson(area, (PathPoint){objects[i].position.x, objects[i].position.y}, "XR", "Larzuk");
        }
    }
    if (GamePanels_GetQuest(scene->panels, QUEST_ICE) >= ICE_QUEST_FREE) {
        Population_RemoveGroup(area->population, PEOPLE_GROUP_TRAITOR);
        Game__AddPerson(area, (PathPoint){ANYA_X, ANYA_Y}, "XS", "Anya");
    }
}

// Three cages with soldiers in the highlands
static void Game__PlaceCages(const Area *area) {
    uint32_t         count;
    int              cage    = 0;
    const DS1Object *objects = LevelMap_GetObjects(area->map, &count);
    for (uint32_t i = 0; i < count && cage < CAGE_COUNT; i++) {
        if (objects[i].type != DS1_OBJECT_ITEM || objects[i].id != CAGE_ID) {
            continue;
        }
        const PathPoint cell = {objects[i].position.x, objects[i].position.y};
        for (int k = 0; k < CAPTIVES; k++) {
            const PathPoint place = {cell.x - 4 + (k % 3 * 4), cell.y + 4 + (k / 3 * 4)};
            Population_AddPerson(area->population, place, "0A", NULL, (PeopleGroup)(PEOPLE_GROUP_CAPTIVES + cage),
                                 PALETTE_ACT_5);
        }
        Population_AddThing(area->population, cell, CAGE_TABLE_ID, "Cage", THING_USE_CAGE, cage, PALETTE_ACT_5);
        cage++;
    }
}

// The last ones to come are those who served Baal best
static void Game__AddWaves(Area *area, PathPoint start, PathPoint home) {
    for (int i = 0; i < WAVE_COUNT; i++) {
        char name[32];
        snprintf(name, sizeof(name), "Baal Subject %d", i + 1);
        const int first = Monsters_AddUnique(area->monsters, name, start, &home);
        area->waves[i]  = (Wave){first, first == NOBODY ? 0 : (int)Monsters_GetCount(area->monsters) - first};
        for (int k = 0; k < area->waves[i].count; k++) {
            Monsters_Hide(area->monsters, first + k);
        }
    }
}

static bool Game__IsWaveOver(const Area *area, int wave) {
    for (int i = 0; i < area->waves[wave].count; i++) {
        const int index = area->waves[wave].first + i;
        if (Monsters_IsAsleep(area->monsters, index) || Monsters_IsAlive(area->monsters, index)) {
            return false;
        }
    }
    return true;
}

// The cage opens for everybody
static void Game__OpenCage(const SceneGame *scene, int cage) {
    const Area *area = &scene->areas[LEVEL_ID_HIGHLANDS];
    for (int i = 0; i < (int)Population_GetCount(area->population); i++) {
        int number;
        if (Population_GetUse(area->population, i, &number) == THING_USE_CAGE && number == cage) {
            Population_Activate(area->population, i);
        }
    }
    Population_RemoveGroup(area->population, (PeopleGroup)(PEOPLE_GROUP_CAPTIVES + cage));
}

// Lets a seal look open. Behind the last one Diablo waits.
static void Game__OpenSeal(SceneGame *scene, int seal) {
    Area *area  = &scene->areas[LEVEL_ID_SANCTUARY];
    bool  awake = true;
    for (int i = 0; i < (int)Population_GetCount(area->population); i++) {
        int number;
        if (Population_GetUse(area->population, i, &number) == THING_USE_SEAL && number == seal) {
            Population_Activate(area->population, i);
        }
    }
    for (int i = 0; i < SEAL_COUNT; i++) {
        awake = awake && (scene->passages & (1U << (PASSAGE_SEAL + i))) != 0;
    }
    if (awake && !area->awake && area->sleeper_count > 0) {
        Game__Wake(area);
        GamePanels_ShowMessage(scene->panels, "Diablo is here");
        Dialog_PlayVoice(scene->dialog, "ESOUND_MONSTER_DIABLO_TAUNT_1");
    }
}

// Those that lead into the fifth act and through it
static void Game__PlaceLastPassage(SceneGame *scene, Passage passage) {
    Area           *area = &scene->areas[Game__GetPassageArea(passage)];
    const PathPoint goal = LevelMap_GetGoal(area->map);
    if (passage == PASSAGE_COWS) {
        const PathPoint start = LevelMap_GetStart(area->map);
        Game__AddPortal(area, Game__FindFreeSubtile(area->map, (PathPoint){start.x + 8, start.y + 8}), LEVEL_ID_COWS,
                        PALETTE_ACT_1);
    } else if (passage == PASSAGE_HARROGATH) {
        Game__AddPortal(area, Game__FindPortalPlace(area->map, LevelMap_GetStart(area->map)), LEVEL_ID_ACT_5_TOWN,
                        PALETTE_ACT_4);
    } else if (passage == PASSAGE_TEMPLE) {
        const PathPoint place = Game__FindFreeSubtile(area->map, (PathPoint){ANYA_X + 8, ANYA_Y + 4});
        Game__AddPortal(area, place, LEVEL_ID_TEMPLE, PALETTE_ACT_5);
    } else if (passage == PASSAGE_ALTAR) {
        Population_RemoveGroup(area->population, PEOPLE_GROUP_STATUES);
        if (!area->awake && area->sleeper_count > 0) {
            Game__Wake(area);
        }
    } else if (passage == PASSAGE_WORLDSTONE) {
        Population_RemoveGroup(area->population, PEOPLE_GROUP_THRONE);
        Game__AddPortal(area, Game__FindPortalPlace(area->map, Game__FindFreeSubtile(area->map, goal)),
                        LEVEL_ID_WORLDSTONE, PALETTE_ACT_5);
    } else if (passage == PASSAGE_END) {
        Game__AddPerson(area, (PathPoint){goal.x + 5, goal.y}, "TY", "Tyrael");
        Game__AddPortal(area, Game__FindPortalPlace(area->map, Game__FindFreeSubtile(area->map, goal)),
                        LEVEL_ID_ACT_5_TOWN, PALETTE_ACT_5);
    }
}

static void Game__PlacePassage(SceneGame *scene, Passage passage) {
    const Area *area = &scene->areas[Game__GetPassageArea(passage)];
    if (area->map == NULL || !Game__IsPassageOpen(scene, passage)) {
        return;
    }
    if (passage == PASSAGE_TRISTRAM) {
        const PathPoint goal = LevelMap_GetGoal(area->map);
        Game__AddPortal(area, (PathPoint){goal.x + 2, goal.y + 2}, LEVEL_ID_TRISTRAM, PALETTE_ACT_1);
        return;
    }
    if (passage >= PASSAGE_SEAL && passage < PASSAGE_CAGE) {
        Game__OpenSeal(scene, (int)passage - PASSAGE_SEAL);
        return;
    }
    if (passage >= PASSAGE_CAGE && passage < PASSAGE_HARROGATH) {
        Game__OpenCage(scene, (int)passage - PASSAGE_CAGE);
        return;
    }
    if (passage >= PASSAGE_HARROGATH) {
        Game__PlaceLastPassage(scene, passage);
        return;
    }
    if (passage == PASSAGE_DURANCE) { // It is there all the time, only the orb has to be gone
        const int orb = Population_FindUse(area->population, THING_USE_ORB);
        if (orb != NOBODY) {
            Population_Activate(area->population, orb);
        }
        return;
    }
    if (passage == PASSAGE_HELL) {
        Game__AddPortal(area, Game__FindPortalPlace(area->map, LevelMap_GetGoal(area->map)), LEVEL_ID_FORTRESS,
                        PALETTE_ACT_3);
        return;
    }
    const int thing =
        Population_FindUse(area->population, passage == PASSAGE_DURIEL ? THING_USE_ORIFICE : THING_USE_JOURNAL);
    if (thing != NOBODY) {
        const PathPoint place = Game__FindFreeSubtile(area->map, Population_GetSubtile(area->population, thing));
        Game__AddPortal(area, Game__FindPortalPlace(area->map, place),
                        passage == PASSAGE_DURIEL ? LEVEL_ID_DURIEL : LEVEL_ID_CANYON, PALETTE_ACT_2);
    }
}

// What was used for a quest looks like that
static void Game__UpdateQuestThings(const SceneGame *scene, const Area *area) {
    const int staff  = GamePanels_GetQuest(scene->panels, QUEST_STAFF);
    const int khalim = GamePanels_GetQuest(scene->panels, QUEST_KHALIM);
    for (int i = 0; i < (int)Population_GetCount(area->population); i++) {
        int            number;
        const ThingUse use = Population_GetUse(area->population, i, &number);
        const bool     done =
            (use == THING_USE_PART && (staff & number) != 0) || (use == THING_USE_RELIC && (khalim & number) != 0) ||
            (use == THING_USE_ICE && GamePanels_GetQuest(scene->panels, QUEST_ICE) >= ICE_QUEST_FREE) ||
            (use == THING_USE_FORGE && GamePanels_GetQuest(scene->panels, QUEST_FORGE) >= QUEST_STAGE_DONE) ||
            (use == THING_USE_ORB && (khalim & KHALIM_QUEST_SMASHED) != 0) ||
            (use == THING_USE_TOME && GamePanels_GetQuest(scene->panels, QUEST_TOME) >= QUEST_STAGE_DONE) ||
            (use == THING_USE_GIDBINN && GamePanels_GetQuest(scene->panels, QUEST_GIDBINN) >= QUEST_STAGE_DONE) ||
            (use == THING_USE_ORIFICE && (staff & STAFF_QUEST_PLACED) != 0) ||
            (use == THING_USE_ALTAR && GamePanels_GetQuest(scene->panels, QUEST_SUN) >= QUEST_STAGE_DONE) ||
            (use == THING_USE_GIBBET && GamePanels_GetQuest(scene->panels, QUEST_CAIN) >= CAIN_QUEST_RESCUED);
        if (done) {
            Population_Activate(area->population, i);
        }
    }
}

// The same in all areas that are loaded
static void Game__UpdateAllQuestThings(SceneGame *scene) {
    for (int i = 0; i < AREA_COUNT; i++) {
        if (scene->areas[i].population != NULL) {
            Game__UpdateQuestThings(scene, &scene->areas[i]);
        }
    }
    for (int i = 0; i < PASSAGE_COUNT; i++) {
        Game__PlacePassage(scene, (Passage)i);
    }
}

// Puts what quests have changed into an area that is loaded already
static void Game__PlaceQuestThings(SceneGame *scene, int id) {
    const Area *area = &scene->areas[id];
    Game__UpdateQuestThings(scene, area);
    for (int i = 0; i < PASSAGE_COUNT; i++) {
        if (Game__GetPassageArea((Passage)i) == id) {
            Game__PlacePassage(scene, (Passage)i);
        }
    }
    if (id == LEVEL_ID_ACT_5_TOWN) {
        Game__PlaceTownspeople(scene, area);
    } else if (id == LEVEL_ID_COWS) {
        Game__AddPortal(area, Game__FindPortalPlace(area->map, LevelMap_GetStart(area->map)), LEVEL_ID_BLOOD_MOOR,
                        PALETTE_ACT_1);
    } else if (id == LEVEL_ID_TEMPLE) {
        Game__AddPortal(area, Game__FindPortalPlace(area->map, LevelMap_GetStart(area->map)), LEVEL_ID_ACT_5_TOWN,
                        PALETTE_ACT_5);
    } else if (id == LEVEL_ID_WORLDSTONE) {
        Game__AddPortal(area, Game__FindPortalPlace(area->map, LevelMap_GetStart(area->map)), LEVEL_ID_THRONE,
                        PALETTE_ACT_5);
    } else if (id >= LEVEL_ID_HELL_1 && id < LEVEL_ID_KEEP) {
        const int outside = id == LEVEL_ID_HELL_1 + 2 ? LEVEL_ID_TUNDRA : LEVEL_ID_HIGHLANDS + id - LEVEL_ID_HELL_1;
        Game__AddPortal(area, Game__FindPortalPlace(area->map, LevelMap_GetStart(area->map)), outside, PALETTE_ACT_5);
    } else if (id == LEVEL_ID_DURIEL) {
        Game__AddPortal(area, Game__FindPortalPlace(area->map, LevelMap_GetStart(area->map)),
                        Game__GetPassageArea(PASSAGE_DURIEL), PALETTE_ACT_2);
    } else if (id == LEVEL_ID_TRISTRAM) {
        Game__AddPortal(area, LevelMap_GetStart(area->map), LEVEL_ID_STONY_FIELD, PALETTE_ACT_1);
    } else if (id == LEVEL_ID_BLOOD_MOOR && GamePanels_GetQuest(scene->panels, QUEST_CAIN) >= CAIN_QUEST_RESCUED) {
        Population_AddCain(area->population, Game__FindPortalPlace(area->map, LevelMap_GetStart(area->map)),
                           PALETTE_ACT_1);
    }
}

// The way to the town leads to the map it shares with another level
static int Game__GetAreaOf(int level) { return level == LEVEL_ID_ACT_1_TOWN ? LEVEL_ID_BLOOD_MOOR : level; }

// The area with the town of the act that another area belongs to
static int Game__GetTownOf(const SceneGame *scene, int area) {
    const LevelInfo *info = World_Find(scene->world, area);
    const LevelInfo *town = info == NULL ? NULL : World_GetTown(scene->world, info->act);
    return town == NULL ? LEVEL_ID_BLOOD_MOOR : Game__GetAreaOf(town->id);
}

// The town itself, if it shares its area
static int Game__GetTownLevel(const SceneGame *scene, int area) {
    const LevelInfo *info = World_Find(scene->world, area);
    const LevelInfo *town = info == NULL ? NULL : World_GetTown(scene->world, info->act);
    return town == NULL ? LEVEL_ID_ACT_1_TOWN : town->id;
}

static const char *Game__GetAreaName(const SceneGame *scene, int area) {
    const LevelInfo *info = World_Find(scene->world, area);
    return info == NULL ? "" : GameText_Get(info->name, info->name);
}

// The one of the town belongs to the area with the town
static int Game__GetWaypoint(const SceneGame *scene, int area) {
    const LevelInfo *info = World_Find(scene->world, area == LEVEL_ID_BLOOD_MOOR ? LEVEL_ID_ACT_1_TOWN : area);
    return info == NULL ? NO_WAYPOINT : info->waypoint;
}

static World *Game__CreateWorld(void) {
    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(TABLE_LEVELS, &size);
    DataTable *levels = DataTable_Parse((const char *)data, size);
    free(data);
    data             = FileManager_ReadFile(TABLE_LEVEL_MAZES, &size);
    DataTable *mazes = DataTable_Parse((const char *)data, size);
    free(data);
    FAIL_IF_NULL(levels);
    FAIL_IF_NULL(mazes);
    World *result = World_Create(levels, mazes);
    FAIL_IF_NULL(result);
    DataTable_Destroy(&mazes);
    DataTable_Destroy(&levels);
    return result;
}

// Heroes, their things and all panels always have the colors of the first act
static const char *Game__GetPalette(const SceneGame *scene, int area) {
    static const char *const palettes[WORLD_ACTS] = {PALETTE_ACT_1, PALETTE_ACT_2, PALETTE_ACT_3, PALETTE_ACT_4,
                                                     PALETTE_ACT_5};
    const LevelInfo         *info                 = World_Find(scene->world, area);
    return palettes[info == NULL ? 0 : SDL_clamp(info->palette, 1, WORLD_ACTS) - 1];
}

static void Game__JoinAreas(SceneGame *scene, int id) {
    const Region *region = Regions_Find(id);
    for (int i = 0; i < WILDERNESS_MAX_PASSES; i++) {
        const int other = region->passes[i];
        const int back  = Regions_FindPass(other, id);
        if (other != NO_AREA && scene->areas[other].map != NULL && back >= 0 &&
            LevelMap_Join(scene->areas[id].map, i, scene->areas[other].map, back)) {
            LevelMap_Join(scene->areas[other].map, back, scene->areas[id].map, i);
        }
    }
}

static void Game__AddBoss(Area *area, int monster) {
    if (monster != NOBODY) {
        area->bosses[area->boss_count++] = monster;
    }
}

static bool Game__AreBossesDead(const Area *area) {
    bool result = area->boss_count > 0;
    for (int i = 0; i < area->boss_count; i++) {
        result = result && !Monsters_IsAlive(area->monsters, area->bosses[i]);
    }
    return result;
}

// The catapults of Baal. Those in the strips of the battlefield look to the east.
static void Game__PlaceMachines(Area *area) {
    uint32_t         count;
    const DS1Object *objects = LevelMap_GetObjects(area->map, &count);
    for (uint32_t i = 0; i < count; i++) {
        const DS1Object *object = &objects[i];
        if (object->type == DS1_OBJECT_CHARACTER &&
            (object->id == CATAPULT_EAST_ID || object->id == CATAPULT_SOUTH_ID)) {
            Monsters_AddMachine(area->monsters, object->id == CATAPULT_EAST_ID ? "CatapultE" : "CatapultS",
                                (PathPoint){object->position.x, object->position.y});
        }
    }
}

static void Game__AddSleeper(Area *area, const char *name, PathPoint home) {
    const int sleeper = area->sleeper_count < MAX_SLEEPERS ? Monsters_AddBoss(area->monsters, name, home) : NOBODY;
    if (sleeper != NOBODY) {
        area->sleepers[area->sleeper_count++] = sleeper;
        Monsters_Hide(area->monsters, sleeper);
    }
}

// Three lords of hell stand at the seals, Diablo sleeps in the middle
static void Game__AddLords(Area *area, PathPoint start, PathPoint home) {
    static const struct {
        const char *name;
        int         seal;
    } lords[SEAL_LORDS] = {
        {"Grand Vizier of Chaos", 0},
        {"Lord De Seis",          2},
        {"Infector of Souls",     3}
    };
    for (int i = 0; i < SEAL_LORDS; i++) {
        area->lords[i] = NOBODY;
        for (int k = 0; k < (int)Population_GetCount(area->population); k++) {
            int number;
            if (Population_GetUse(area->population, k, &number) == THING_USE_SEAL && number == lords[i].seal) {
                const PathPoint place = Population_GetSubtile(area->population, k);
                area->lords[i]        = Monsters_AddUnique(area->monsters, lords[i].name, start, &place);
            }
        }
    }
    Game__AddSleeper(area, "Diablo", home);
}

// They stand on the summit as statues, until somebody touches the altar
static void Game__AddAncients(Area *area) {
    uint32_t         count;
    const DS1Object *objects = LevelMap_GetObjects(area->map, &count);
    for (uint32_t i = 0; i < count; i++) {
        if (objects[i].type == DS1_OBJECT_CHARACTER && objects[i].id >= FIRST_ANCIENT_ID &&
            objects[i].id < FIRST_ANCIENT_ID + MAX_SLEEPERS) {
            char name[32];
            snprintf(name, sizeof(name), "Ancient Barbarian %d", (int)objects[i].id - FIRST_ANCIENT_ID + 1);
            Game__AddSleeper(area, name, (PathPoint){objects[i].position.x, objects[i].position.y});
        }
    }
}

// The closest place to another one that heroes can walk to
static PathPoint Game__FindReachable(const LevelMap *map, PathPoint start, PathPoint wanted) {
    const PathGrid grid      = LevelMap_GetCollision(map);
    bool          *reachable = PathFinder_FindReachable(&grid, start);
    PathPoint      result    = start;
    FAIL_IF_NULL(reachable);
    double best = hypot(start.x - wanted.x, start.y - wanted.y);
    for (int i = 0; i < grid.width * grid.height; i++) {
        const double distance = hypot((i % grid.width) - wanted.x, (i / grid.width) - wanted.y);
        if (reachable[i] && distance < best) {
            best   = distance;
            result = (PathPoint){i % grid.width, i / grid.width};
        }
    }
    free(reachable);
    return result;
}

static bool Game__LoadArea(SceneGame *scene, int id) {
    Area          *area    = &scene->areas[id];
    const Region  *region  = Regions_Find(id);
    const uint32_t seed    = Game__GetSeed();
    const char    *palette = Game__GetPalette(scene, id);
    if (area->map != NULL) {
        return true;
    }
    area->map = LevelMap_Create(scene->world, palette, id, seed);
    if (area->map == NULL) {
        return false;
    }
    area->population      = Population_Create(area->map, palette, seed);
    const PathPoint start = LevelMap_IsCave(area->map) ? Game__FindArrival(area->map, LevelMap_GetStart(area->map))
                                                       : Game__FindFreeSubtile(area->map, LevelMap_GetStart(area->map));
    Population_AddChests(area->population, area->map, id, start, palette, seed);
    area->monsters       = Monsters_Create(area->map, id, start, palette, seed, current_hero.difficulty);
    const PathPoint home = LevelMap_GetGoal(area->map);
    if (region->unique != NULL) {
        Game__AddBoss(area, Monsters_AddUnique(area->monsters, region->unique, start, region->has_home ? &home : NULL));
    }
    for (int i = 0; i < REGION_GUARDS && region->guards[i] != NULL; i++) {
        Game__AddBoss(area,
                      Monsters_AddUnique(area->monsters, region->guards[i], start, region->has_home ? &home : NULL));
    }
    if (region->boss != NULL) {
        area->boss_count = 0; // Nobody else matters
        Game__AddBoss(area, Monsters_AddBoss(area->monsters, region->boss, home));
    }
    if (id == LEVEL_ID_SANCTUARY) {
        Game__AddLords(area, start, home);
    } else if (id == LEVEL_ID_SUMMIT) {
        Game__AddAncients(area);
    } else if (id == LEVEL_ID_THRONE) {
        Game__AddWaves(area, start, home);
    } else if (id == LEVEL_ID_HIGHLANDS) {
        Game__PlaceCages(area);
    } else if (id == LEVEL_ID_TRISTRAM) {
        Population_AddThing(area->population, Game__FindReachable(area->map, start, (PathPoint){WIRT_X, WIRT_Y}),
                            WIRT_TABLE_ID, "Wirt's Body", THING_USE_LEG, 0, palette);
    } else if (id == LEVEL_ID_FOOTHILLS || id == LEVEL_ID_HIGHLANDS || id == LEVEL_ID_PLATEAU ||
               id == LEVEL_ID_TUNDRA) {
        Game__PlaceMachines(area);
    } else if (id == LEVEL_ID_ICE_CELLAR) {
        Population_AddThing(area->population, Game__FindReachable(area->map, start, home), ANYA_TABLE_ID, FROZEN_ANYA,
                            THING_USE_ICE, 0, palette);
    }
    area->loot = Loot_Create(area->map, palette);
    Game__JoinAreas(scene, id); // After the monsters have their places, which are the same for all players
    if (scene->panels != NULL) {
        Game__PlaceQuestThings(scene, id);
    }
    return true;
}

// Forgets everything the hero was going to do, all of it belongs to the current area
static void Game__ForgetGoals(SceneGame *scene) {
    scene->visited       = NOBODY;
    scene->wanted        = NO_LOOT;
    scene->wanted_portal = NO_PORTAL;
    scene->wanted_warp   = NO_WARP;
    scene->victim        = NOBODY;
    scene->swing         = false;
}

static void Game__UseArea(SceneGame *scene, int id) {
    const Area *area = &scene->areas[id];
    // Those of maps that can be seen from the new one stay
    for (int i = 0; i < AREA_COUNT && scene->map != area->map; i++) {
        const LevelMap *map  = scene->areas[i].map;
        bool            seen = map == area->map;
        for (int k = 0; k < WILDERNESS_MAX_PASSES && map != NULL; k++) {
            PathPoint place;
            seen |= LevelMap_GetNeighbor(map, k, &place) == area->map;
        }
        if (map != NULL && !seen) {
            LevelMap_ReleaseImages(scene->areas[i].map);
        }
    }
    scene->area       = id;
    scene->map        = area->map;
    scene->population = area->population;
    scene->monsters   = area->monsters;
    scene->loot       = area->loot;
    scene->in_pass    = true;
    Game__ForgetGoals(scene);
    scene->hovered      = NOBODY;
    scene->named        = NOBODY;
    scene->trader       = NOBODY;
    scene->foe          = NOBODY;
    scene->named_foe    = NOBODY;
    scene->found        = NO_LOOT;
    scene->found_portal = NO_PORTAL;
    scene->found_warp   = NO_WARP;
    scene->following    = false; // The mouse points to something else now
    scene->standing     = false;
    Missiles_Clear(scene->missiles);
}

// Lights the waypoint again if the hero found it in another game
static void Game__RecallWaypoint(const SceneGame *scene) {
    const int place = Population_FindWaypoint(scene->population);
    if (place != NOBODY && GamePanels_KnowsWaypoint(scene->panels, Game__GetWaypoint(scene, scene->area))) {
        Population_LightWaypoint(scene->population, place);
    }
}

// Those who fight for the hero come along
static void Game__EnterArea(SceneGame *scene, int id, PathPoint place) {
    scene->dashing = false;
    Monsters *old  = scene->monsters;
    Game__UseArea(scene, id);
    Game__SetHeroPosition(scene, place);
    Monsters_MoveAllies(old, scene->monsters, place);
    Game__RecallWaypoint(scene);
    Game__UpdateLevel(scene);
}

static bool Game__IsWaiting(const SceneGame *scene);

static TouchPlace Game__GetTouchPlace(void *context, int x, int y) {
    const SceneGame *scene = context;
    if (scene->panels == NULL || scene->dead || Dialog_IsOpen(scene->dialog) || GameMenu_IsOpen(scene->menu) ||
        Game__IsWaiting(scene)) {
        return TOUCH_PLACE_MENU;
    }
    if (!GamePanels_IsOver(scene->panels, x, y)) {
        return TOUCH_PLACE_WORLD;
    }
    return GamePanels_GetTouchPlace(scene->panels, x, y);
}

// The pictures of the buttons for fingers
static bool Game__DrawTouchIcon(void *context, TouchButton button, const SDL_Rect *area) {
    const SceneGame *scene = context;
    switch (button) {
    case TOUCH_BUTTON_ATTACK:
        GamePanels_DrawAttack(scene->panels, area);
        return true;
    case TOUCH_BUTTON_SKILL_1:
    case TOUCH_BUTTON_SKILL_2:
    case TOUCH_BUTTON_SKILL_3:
        return GamePanels_DrawSlot(scene->panels, (int)button - TOUCH_BUTTON_SKILL_1, area);
    case TOUCH_BUTTON_POTION:
        return GamePanels_DrawHealth(scene->panels, area);
    default:
        return false;
    }
}

// Tablets end programs in the background without asking them, so this must not wait for the next picture
static bool Game__OnSystemEvent(void *context, SDL_Event *event) {
    const SceneGame *scene = context;
    if (event->type == SDL_EVENT_WILL_ENTER_BACKGROUND && scene->panels != NULL) {
        GamePanels_Save(scene->panels);
        AudioManager_SetTalking(false);
    }
    if (current_network != NULL && event->type == SDL_EVENT_WILL_ENTER_BACKGROUND) {
        Network_SetAway(current_network, true); // The others wait then
    } else if (current_network != NULL && event->type == SDL_EVENT_DID_ENTER_FOREGROUND) {
        Network_SetAway(current_network, false);
    }
    return true;
}

void *Game_Create(void) {
    SceneGame *result = calloc(1, sizeof(SceneGame));
    FAIL_IF_NULL(result);
    result->escape_was_down = true;
    result->run_was_down    = true;
    result->button          = TOUCH_BUTTON_COUNT;
    result->aim_foe         = NOBODY;
    result->face_y          = 1;
    result->mouse_was_down  = true;
    result->tab_was_down    = true;
    result->hovered         = NOBODY;
    result->named           = NOBODY;
    result->visited         = NOBODY;
    result->trader          = NOBODY;
    result->foe             = NOBODY;
    result->named_foe       = NOBODY;
    result->victim          = NOBODY;
    result->found           = NO_LOOT;
    result->wanted          = NO_LOOT;
    result->found_portal    = NO_PORTAL;
    result->skill           = NO_SKILL;
    result->entered         = NO_AREA;
    result->right_was_down  = true;
    result->wanted_portal   = NO_PORTAL;

    result->level_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->level_label, LABEL_ALIGN_END, LABEL_ALIGN_BEGIN);
    result->title_label = Label_Create(FONTS_FONT42, PALETTE_UNITS);
    Label_SetAlignment(result->title_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);
    result->help_label    = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    result->waiting_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    result->alone_button  = Button_Create(BUTTON_STYLE_WIDE, "GO ON ALONE", (VIEW_WIDTH / 2) - 136, 280);
    Label_SetAlignment(result->waiting_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetAlignment(result->help_label, LABEL_ALIGN_BEGIN, LABEL_ALIGN_BEGIN);

    result->name_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->name_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_END);

    result->foe_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->foe_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);

    result->loot_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->loot_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_END);

    result->world = Game__CreateWorld();
    if (Game__LoadArea(result, LEVEL_ID_BLOOD_MOOR)) {
        result->panels = GamePanels_Create(&current_hero, PALETTE_ACT_1);
        result->look   = GamePanels_GetLook(result->panels);
        result->hero   = Character_CreateHero(current_hero.hero_class, &result->look, PALETTE_ACT_1);
    }
    if (result->hero == NULL) {
        GamePanels_Destroy(&result->panels);
        Label_SetText(result->help_label, TouchManager_IsActive()
                                              ? "The game could not be loaded. Touch the screen: exit"
                                              : "The game could not be loaded. Esc: exit");
        return result;
    }

    result->dialog   = Dialog_Create();
    result->missiles = Missiles_Create(PALETTE_ACT_1);
    result->menu     = GameMenu_Create(PALETTE_ACT_1);
    Game__UseArea(result, LEVEL_ID_BLOOD_MOOR);
    result->random = Game__GetSeed() ^ (uint32_t)time(NULL); // Other loot in every game
    size_t   size;
    uint8_t *data     = FileManager_ReadFile(TABLE_TREASURE, &size);
    result->treasures = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result->treasures);
    free(data);
    Game__SetHeroPosition(result, Game__FindFreeSubtile(result->map, LevelMap_GetStart(result->map)));
    result->help = HelpPanel_Create();
    int order[CAIRN_STONES];
    Conversation_GetCairnOrder(Game__GetSeed(), order);
    GamePanels_SetCairnOrder(result->panels, order);
    Game__PlaceQuestThings(result, LEVEL_ID_BLOOD_MOOR);
    if (!TouchManager_IsActive()) {
        GamePanels_ShowMessage(result->panels, HELP_HINT); // Disappears soon
    }

    result->map_panel = MapPanel_Create(PALETTE_ACT_1);
    if (current_network != NULL) {
        result->companions = Companions_Create(PALETTE_ACT_1);
        result->chat       = ChatPanel_Create();
        result->slot       = Session_GetOwnNumber(Network_GetSession(current_network));
    }
    result->lights = Lights_Create();

    result->sounds         = GameSound_LoadTable();
    result->portal_sound   = GameSound_Find(result->sounds, PORTAL_SOUND);
    result->travel_sound   = GameSound_Find(result->sounds, TRAVEL_SOUND);
    result->waypoint_sound = GameSound_Find(result->sounds, WAYPOINT_SOUND);
    result->flies_sound    = GameSound_Find(result->sounds, FLIES_SOUND);

    Game__UpdateLevel(result);
    TouchManager_SetQuery(Game__GetTouchPlace, Game__DrawTouchIcon, result);
    SDL_AddEventWatch(Game__OnSystemEvent, result);
    TouchManager_SetOnline(current_network != NULL);
    return result;
}

// Returns the world position of the top left corner of the view, the hero is in the center of its visible part
static void Game__GetCamera(const SceneGame *scene, int *x, int *y) {
    double world_x;
    double world_y;
    LevelMap_SubtileToWorld(scene->walker.x, scene->walker.y, &world_x, &world_y);
    *x = (int)floor(world_x) - GamePanels_GetViewCenter(scene->panels);
    *y = (int)floor(world_y) - (VIEW_HEIGHT / 2);
}

static void Game__DrawHero(void *context, int screen_x, int screen_y) {
    const SceneGame *scene = context;
    if (scene->bones != NULL) {
        Halo_DrawBack(scene->bones, screen_x, screen_y);
    }
    Character_Draw(scene->hero, screen_x, screen_y);
    if (scene->bones != NULL) {
        Halo_DrawFront(scene->bones, screen_x, screen_y);
    }
}

static void Game__DrawHeroShadow(void *context, int screen_x, int screen_y) {
    Character_DrawShadow(((const SceneGame *)context)->hero, screen_x, screen_y);
}

static void Game__DrawPortal(void *context, int screen_x, int screen_y) { Character_Draw(context, screen_x, screen_y); }

static int Game__CompareDepth(const void *left, const void *right) {
    const MapObject *a          = left;
    const MapObject *b          = right;
    const double     difference = (a->x + a->y) - (b->x + b->y);
    return (difference > 0) - (difference < 0);
}

static void Game__DrawTitle(const SceneGame *scene) {
    if (scene->title_time == 0) {
        return;
    }
    const uint64_t shown = TITLE_TIME - scene->title_time;
    const uint64_t rise  = SDL_min(shown * 0xFF / TITLE_RISE, 0xFF);
    const uint64_t fade  = SDL_min(scene->title_time * 0xFF / TITLE_FADE, 0xFF);
    const uint8_t  alpha = (uint8_t)SDL_min(rise, fade);
    Label_SetColor(scene->title_label, 0, 0, 0, alpha); // A shadow, for bright ground
    Label_Draw(scene->title_label, (VIEW_WIDTH / 2) + 2, TITLE_Y + 2);
    Label_SetColor(scene->title_label, 0xFF, 0x28, 0x20, alpha);
    Label_Draw(scene->title_label, VIEW_WIDTH / 2, TITLE_Y);
}

// Shows the name and the life of the monster below the mouse, or of the one the hero fights with
static void Game__DrawFoe(const SceneGame *scene) {
    if (scene->named_foe == NOBODY) {
        return;
    }
    const SDL_Rect back = {(VIEW_WIDTH / 2) - 80, 58, 160, 20};
    const SDL_Rect life = {back.x, back.y, (int)(back.w * Monsters_GetLife(scene->monsters, scene->named_foe)), back.h};
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xA0);
    Draw_Fill(&back);
    SDL_SetRenderDrawColor(sdl_renderer, 0x90, 0x10, 0x10, 0xC0);
    Draw_Fill(&life);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
    Label_Draw(scene->foe_label, VIEW_WIDTH / 2, back.y + 2);
}

// Alt shows the names of everything on the ground. On a Mac the key at its place is Command.
static bool Game__ShowsNames(void) {
#ifdef __APPLE__ // Also with a keyboard at an iPad
    if (InputManager_IsKeyPressed(SDL_SCANCODE_LGUI) || InputManager_IsKeyPressed(SDL_SCANCODE_RGUI) ||
        (SDL_GetModState() & SDL_KMOD_GUI) != 0) {
        return true;
    }
#endif
    return InputManager_IsKeyPressed(SDL_SCANCODE_LALT) || InputManager_IsKeyPressed(SDL_SCANCODE_RALT) ||
           (SDL_GetModState() & SDL_KMOD_ALT) != 0;
}

// Moves a name up until it does not cover any of the others
static void Game__PlaceName(const SceneGame *scene, SDL_Rect *area) {
    for (int i = 0; i < scene->plate_count;) {
        if (SDL_HasRectIntersection(area, &scene->plates[i].area)) {
            area->y = scene->plates[i].area.y - area->h - 1;
            i       = 0;
        } else {
            i++;
        }
    }
}

static void Game__DrawLootName(SceneGame *scene, int index, int camera_x, int camera_y) {
    const PathPoint cell = Loot_GetCell(scene->loot, index);
    const ItemKind *kind = Loot_GetKind(scene->loot, index);
    double          x;
    double          y;
    char            text[80];
    SDL_Color       color = {0xFF, 0xFF, 0xFF, 0xFF};
    LevelMap_SubtileToWorld(cell.x + 0.5, cell.y + 0.5, &x, &y);
    x -= camera_x;
    y -= camera_y;
    if (x < -Screen_GetMargin() || x >= VIEW_WIDTH + Screen_GetMargin() || y < 0 || y >= VIEW_HEIGHT ||
        scene->plate_count >= MAX_PLATES) {
        return;
    }
    if (strcmp(kind->code, GOLD_CODE) == 0) {
        snprintf(text, sizeof(text), "%d Gold", Loot_GetItem(scene->loot, index)->quantity);
    } else {
        const HeroItem *item = Loot_GetItem(scene->loot, index);
        color                = GamePanels_GetColor(item);
        ItemMagic_DescribeName(GamePanels_GetMagic(scene->panels), kind, item, text, sizeof(text));
    }
    Label_SetText(scene->loot_label, text);
    const int width = Label_GetWidth(scene->loot_label) + 8;
    SDL_Rect  area  = {(int)x - (width / 2), (int)y - 30 - PLATE_HEIGHT, width, PLATE_HEIGHT};
    Game__PlaceName(scene, &area);
    scene->plates[scene->plate_count++] = (NamePlate){area, index};
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, index == scene->found ? 0x60 : 0, 0xA0);
    Draw_Fill(&area);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
    Label_SetColor(scene->loot_label, color.r, color.g, color.b, color.a);
    Label_Draw(scene->loot_label, (int)x, area.y + area.h - 1);
    Label_SetColor(scene->loot_label, 0xFF, 0xFF, 0xFF, 0xFF); // Others use it, too
}

static void Game__DrawLootNames(SceneGame *scene, int camera_x, int camera_y) {
    const bool all     = Game__ShowsNames();
    scene->plate_count = 0;
    for (int i = 0; all && i < (int)Loot_GetCount(scene->loot); i++) {
        Game__DrawLootName(scene, i, camera_x, camera_y);
    }
    if (!all && scene->found != NO_LOOT) {
        Game__DrawLootName(scene, scene->found, camera_x, camera_y);
    }
}

// The names that were drawn last can be clicked, too
static int Game__FindPlateAt(const SceneGame *scene, int x, int y) {
    const SDL_Point point = {x, y};
    for (int i = 0; Game__ShowsNames() && i < scene->plate_count; i++) {
        if (SDL_PointInRect(&point, &scene->plates[i].area) &&
            scene->plates[i].loot < (int)Loot_GetCount(scene->loot)) {
            return scene->plates[i].loot;
        }
    }
    return NO_LOOT;
}

static PathPoint Game__GetPortalCell(const SceneGame *scene, int end) {
    return scene->portals[end / PORTAL_END_COUNT].cells[end % PORTAL_END_COUNT];
}

static void Game__DrawPortalName(const SceneGame *scene, int camera_x, int camera_y) {
    if (scene->found_portal == NO_PORTAL) {
        return;
    }
    const int       player = scene->found_portal / PORTAL_END_COUNT;
    const PathPoint cell   = Game__GetPortalCell(scene, scene->found_portal);
    const bool      town   = scene->found_portal % PORTAL_END_COUNT == PORTAL_IN_TOWN;
    const char     *name =
        Game__GetAreaName(scene, town ? scene->portals[player].areas[PORTAL_OUTSIDE]
                                      : Game__GetTownLevel(scene, scene->portals[player].areas[PORTAL_IN_TOWN]));
    char   text[96];
    double x;
    double y;
    LevelMap_SubtileToWorld(cell.x + 0.5, cell.y + 0.5, &x, &y);
    snprintf(text, sizeof(text), "%s", name);
    if (player != scene->slot && current_network != NULL) {
        snprintf(text, sizeof(text), "%s (%s)", name,
                 Session_GetPlayer(Network_GetSession(current_network), player)->hero.name);
    }
    Label_SetText(scene->loot_label, text);
    Label_Draw(scene->loot_label, (int)x - camera_x,
               (int)y - camera_y + Character_GetBounds(scene->portal_image).y - 5);
}

static void Game__DrawWarpName(const SceneGame *scene, int camera_x, int camera_y) {
    if (scene->found_warp != NO_WARP) {
        const SDL_Rect bounds = LevelMap_GetWarpBounds(scene->map, scene->found_warp);
        const int      area   = LevelMap_GetWarpLevel(scene->map, scene->found_warp);
        char           text[96];
        // The journal tells which of the seven tombs is the right one
        const bool real = area == Quests_GetTrueTomb(Game__GetSeed()) &&
                          GamePanels_GetQuest(scene->panels, QUEST_ARCANE) >= QUEST_STAGE_DONE;
        snprintf(text, sizeof(text), real ? "%s (the Seventh Sign)" : "%s", Game__GetAreaName(scene, area));
        Label_SetText(scene->loot_label, text);
        Label_Draw(scene->loot_label, bounds.x + (bounds.w / 2) - camera_x, SDL_max(bounds.y - camera_y, 30));
    }
}

static bool Game__IsPortalHere(const SceneGame *scene, int end) {
    const Portal *portal = &scene->portals[end / PORTAL_END_COUNT];
    return portal->open && scene->portal_image != NULL && portal->areas[end % PORTAL_END_COUNT] == scene->area;
}

static void Game__DrawMap(const SceneGame *scene) {
    MapMark marks[PERSON_COUNT + 1 + MAP_WAYS + MONSTERS_MAX_ALLIES + SESSION_MAX_PLAYERS];
    int     count = 0;
    for (int i = 0; i < (int)Population_GetCount(scene->population) && count < PERSON_COUNT; i++) {
        const char *name = Population_GetName(scene->population, i);
        if (name != NULL && Conversation_FindPerson(name, LevelMap_GetAct(scene->map)) != NO_PERSON) {
            const PathPoint cell = Population_GetSubtile(scene->population, i);
            marks[count++]       = (MapMark){cell.x + 0.5, cell.y + 0.5, name};
        }
    }
    const int waypoint = Population_FindWaypoint(scene->population);
    if (waypoint != NOBODY) {
        const PathPoint cell = Population_GetSubtile(scene->population, waypoint);
        marks[count++]       = (MapMark){cell.x + 0.5, cell.y + 0.5, Population_GetName(scene->population, waypoint)};
    }
    // Ways out of caves look all the same
    for (int i = 0; i < SDL_min(LevelMap_GetWarpCount(scene->map), MAP_WAYS); i++) {
        const PathPoint cell = LevelMap_GetWarp(scene->map, i);
        if (MapPanel_HasSeen(scene->map_panel, scene->map, cell)) {
            marks[count++] =
                (MapMark){cell.x + 0.5, cell.y + 0.5, Game__GetAreaName(scene, LevelMap_GetWarpLevel(scene->map, i))};
        }
    }
    for (int i = 0; i < Monsters_GetAllyCount(scene->monsters); i++) {
        double x;
        double y;
        if (Monsters_GetAllyPosition(scene->monsters, i, &x, &y)) {
            marks[count++] = (MapMark){x, y, NULL};
        }
    }
    if (scene->companions != NULL) {
        count += Companions_GetMarks(scene->companions, scene->area, &marks[count]);
    }
    MapPanel_Draw(scene->map_panel, scene->map, GamePanels_GetViewCenter(scene->panels), VIEW_HEIGHT / 2, marks, count);
}

static void Game__AddLight(const SceneGame *scene, double x, double y, int camera_x, int camera_y, int radius,
                           float strength) {
    double world_x;
    double world_y;
    LevelMap_SubtileToWorld(x, y, &world_x, &world_y);
    Lights_Add(scene->lights, (int)world_x - camera_x, (int)world_y - camera_y, radius, strength);
}

// Caves are dark. How far heroes see depends on what they wear.
// From 0 to 1 after the last monster of the Den of Evil is dead
static float Game__GetDawn(const SceneGame *scene) {
    return scene->area == LEVEL_ID_DEN_OF_EVIL ? (float)SDL_min(scene->dawn, DAWN_TIME) / DAWN_TIME : 0;
}

// The places are spread over the whole cave
static void Game__PlaceRays(SceneGame *scene) {
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    for (int i = 0; i < grid.width * grid.height && scene->ray_count < RAY_COUNT; i++) {
        const PathPoint cell = {i % grid.width, i / grid.width};
        bool            free = cell.x > 1 && cell.y > 1 && cell.x < grid.width - 2 && cell.y < grid.height - 2;
        for (int k = 0; k < 9 && free; k++) {
            free = !PathFinder_IsBlocked(&grid, cell.x + (k % 3) - 1, cell.y + (k / 3) - 1);
        }
        for (int k = 0; k < scene->ray_count && free; k++) {
            free = hypot(scene->rays[k].x - cell.x, scene->rays[k].y - cell.y) >= RAY_DISTANCE;
        }
        if (free) {
            scene->rays[scene->ray_count++] = cell;
        }
    }
}

static void Game__UpdateDawn(SceneGame *scene, uint64_t delta) {
    if (scene->area != LEVEL_ID_DEN_OF_EVIL || Monsters_CountAlive(scene->monsters) > 0) {
        return;
    }
    if (scene->ray_count == 0) {
        Game__PlaceRays(scene);
    }
    scene->dawn += delta;
}

static void Game__DrawRays(const SceneGame *scene, int camera_x, int camera_y) {
    const float dawn = Game__GetDawn(scene);
    for (int i = 0; dawn > 0 && i < scene->ray_count; i++) {
        double x;
        double y;
        LevelMap_SubtileToWorld(scene->rays[i].x + 0.5, scene->rays[i].y + 0.5, &x, &y);
        // They flicker a little, each one on its own
        const float wave = 0.85F + (0.15F * sinf(((float)scene->dawn / 900.0F) + ((float)i * 1.7F)));
        Lights_DrawRay((int)floor(x) - camera_x, (int)floor(y) - camera_y, dawn * wave);
    }
}

// The snakes have put out the sun of the desert
static bool Game__IsEclipse(const SceneGame *scene) {
    const int stage = GamePanels_GetQuest(scene->panels, QUEST_SUN);
    return LevelMap_GetAct(scene->map) == 2 && !LevelMap_IsCave(scene->map) &&
           (stage == QUEST_STAGE_GIVEN || stage == QUEST_STAGE_ENTERED);
}

static void Game__DrawDarkness(SceneGame *scene, int camera_x, int camera_y) {
    const int   light = GamePanels_GetItemStat(scene->panels, ITEM_STAT_LIGHT);
    MapObject   missiles[MAX_LIGHTS];
    const float dawn  = Game__GetDawn(scene);
    const float night = LevelMap_IsCave(scene->map) ? CAVE_BRIGHTNESS : ECLIPSE_BRIGHTNESS;
    Lights_Begin(scene->lights, night + ((DAWN_BRIGHTNESS - night) * dawn));
    for (int i = 0; dawn > 0 && i < scene->ray_count; i++) {
        Game__AddLight(scene, scene->rays[i].x, scene->rays[i].y, camera_x, camera_y, RAY_LIGHT, 0.6F * dawn);
    }
    Game__AddLight(scene, scene->walker.x, scene->walker.y, camera_x, camera_y,
                   SDL_max(HERO_LIGHT + (light * LIGHT_UNIT), MIN_LIGHT), 1);
    if (scene->companions != NULL) {
        MapMark   marks[SESSION_MAX_PLAYERS];
        const int count = Companions_GetMarks(scene->companions, scene->area, marks);
        for (int i = 0; i < count; i++) {
            Game__AddLight(scene, marks[i].x, marks[i].y, camera_x, camera_y, HERO_LIGHT, 1);
        }
    }
    for (int i = 0; i < (int)Population_GetCount(scene->population); i++) {
        if (Population_IsLight(scene->population, i)) {
            const PathPoint cell = Population_GetSubtile(scene->population, i);
            Game__AddLight(scene, cell.x + 0.5, cell.y + 0.5, camera_x, camera_y, TORCH_LIGHT, 0.7F);
        }
    }
    for (int i = 0; i < (int)Monsters_GetObjectCount(scene->monsters); i++) {
        double    x;
        double    y;
        const int units = Monsters_GetLight(scene->monsters, i, &x, &y);
        if (units > 0) {
            Game__AddLight(scene, x, y, camera_x, camera_y, units * LIGHT_UNIT, 0.6F);
        }
    }
    if (Missiles_GetCount(scene->missiles) <= MAX_LIGHTS) {
        Missiles_GetMapObjects(scene->missiles, missiles);
        for (size_t i = 0; i < Missiles_GetCount(scene->missiles); i++) {
            Game__AddLight(scene, missiles[i].x, missiles[i].y, camera_x, camera_y, MISSILE_LIGHT, 0.5F);
        }
    }
    for (int i = 0; i < PORTAL_ENDS; i++) {
        if (Game__IsPortalHere(scene, i)) {
            const PathPoint cell = Game__GetPortalCell(scene, i);
            Game__AddLight(scene, cell.x, cell.y, camera_x, camera_y, TORCH_LIGHT, 0.7F);
        }
    }
    Lights_End(scene->lights);
}

static const Area *Game__GetSeenNeighbor(const SceneGame *scene, int pass, PathPoint *place);

// Everybody and everything of another map, moved to its place. Returns how many there are.
static size_t Game__AddNeighbor(const Area *area, PathPoint place, MapObject *result) {
    const size_t people = Population_GetCount(area->population);
    const size_t alive  = people + Monsters_GetObjectCount(area->monsters);
    const size_t count  = alive + Loot_GetCount(area->loot);
    Population_GetMapObjects(area->population, result);
    Monsters_GetMapObjects(area->monsters, result + people);
    Loot_GetMapObjects(area->loot, result + alive);
    for (size_t i = 0; i < count; i++) {
        result[i].x += place.x;
        result[i].y += place.y;
    }
    return count;
}

void Game_Render(void *scene_ref) {
    SceneGame *scene = (SceneGame *)scene_ref;

    if (scene->map != NULL) {
        const size_t people = Population_GetCount(scene->population);
        const size_t alive  = people + Monsters_GetObjectCount(scene->monsters);
        const size_t items  = alive + Loot_GetCount(scene->loot);
        size_t       count  = items + Missiles_GetCount(scene->missiles);
        const size_t others =
            scene->companions == NULL ? 0 : (size_t)Companions_GetCount(scene->companions, scene->area);
        size_t beyond = 0; // On the maps behind the edges
        for (int i = 0; i < WILDERNESS_MAX_PASSES; i++) {
            PathPoint   place;
            const Area *neighbor  = Game__GetSeenNeighbor(scene, i, &place);
            beyond               += neighbor == NULL
                                        ? 0
                                        : Population_GetCount(neighbor->population) + Monsters_GetObjectCount(neighbor->monsters) +
                                Loot_GetCount(neighbor->loot);
        }
        if (count + others + beyond + PORTAL_ENDS + 1 > scene->object_capacity) {
            scene->object_capacity = (count + others + beyond + PORTAL_ENDS + 1) * 2;
            free(scene->objects);
            scene->objects = calloc(scene->object_capacity, sizeof(MapObject));
            FAIL_IF_NULL(scene->objects);
        }
        int x;
        int y;
        Population_GetMapObjects(scene->population, scene->objects);
        Monsters_GetMapObjects(scene->monsters, scene->objects + people);
        Loot_GetMapObjects(scene->loot, scene->objects + alive);
        Missiles_GetMapObjects(scene->missiles, scene->objects + items);
        if (others > 0) {
            Companions_GetMapObjects(scene->companions, scene->area, scene->objects + count);
            count += others;
        }
        for (int i = 0; i < WILDERNESS_MAX_PASSES; i++) {
            PathPoint   place;
            const Area *neighbor  = Game__GetSeenNeighbor(scene, i, &place);
            count                += neighbor == NULL ? 0 : Game__AddNeighbor(neighbor, place, &scene->objects[count]);
        }
        for (int i = 0; i < PORTAL_ENDS; i++) {
            if (!Game__IsPortalHere(scene, i)) {
                continue;
            }
            const PathPoint cell = Game__GetPortalCell(scene, i);
            scene->objects[count++] =
                (MapObject){cell.x + 0.5, cell.y + 0.5, Game__DrawPortal, scene->portal_image, false, NULL};
        }
        scene->objects[count++] =
            (MapObject){scene->walker.x, scene->walker.y, Game__DrawHero, scene, false, Game__DrawHeroShadow};
        qsort(scene->objects, count, sizeof(MapObject), Game__CompareDepth);
        Game__GetCamera(scene, &x, &y);
        // The world fills all of the window
        const int margin = Screen_GetMargin();
        const int offset = Draw_GetOffset();
        Draw_SetOffset(0);
        LevelMap_Draw(scene->map, x - margin, y, VIEW_WIDTH + (2 * margin), VIEW_HEIGHT, scene->objects, count);
        Draw_SetOffset(offset);
        if (LevelMap_IsCave(scene->map) || Game__IsEclipse(scene)) {
            Game__DrawDarkness(scene, x, y);
            Game__DrawRays(scene, x, y);
        }
        if (others > 0) {
            Companions_DrawNames(scene->companions, scene->area, x, y);
        }
        if (scene->hovered != NOBODY) {
            Label_Draw(scene->name_label, scene->name_x - x, scene->name_y - y - 5);
        }
        Game__DrawLootNames(scene, x, y);
        Game__DrawPortalName(scene, x, y);
        Game__DrawWarpName(scene, x, y);
        Game__DrawFoe(scene);
        Game__DrawMap(scene);
    }
    Label_Draw(scene->level_label, VIEW_WIDTH + Screen_GetMargin() - 10, 10);
    Game__DrawTitle(scene);
    if (scene->chat != NULL) {
        ChatPanel_Draw(scene->chat);
    }
    Label_Draw(scene->help_label, 10, 10);
    if (scene->panels != NULL) {
        GamePanels_Draw(scene->panels);
    }
    HelpPanel_Draw(scene->help);
    if (Game__IsWaiting(scene)) {
        const SDL_Rect back = {200, 230, 400, 110};
        SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xD0);
        Draw_Fill(&back);
        SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
        Label_Draw(scene->waiting_label, VIEW_WIDTH / 2, back.y + 20);
        Button_Draw(scene->alone_button);
    }
    GameMenu_Draw(scene->menu);
    if (scene->dialog != NULL) {
        Dialog_Draw(scene->dialog);
    }
}

// Returns the position on the ground below the mouse, in subtiles
static void Game__GetMouseSubtile(const SceneGame *scene, double *x, double *y) {
    if (scene->button != TOUCH_BUTTON_COUNT) {
        *x = scene->aim_x;
        *y = scene->aim_y;
        return;
    }
    int mouse_x;
    int mouse_y;
    int camera_x;
    int camera_y;
    InputManager_GetMousePosition(&mouse_x, &mouse_y);
    Game__GetCamera(scene, &camera_x, &camera_y);
    LevelMap_WorldToSubtile(camera_x + mouse_x, camera_y + mouse_y, x, y);
}

static void Game__WalkToMouse(SceneGame *scene) {
    double x;
    double y;
    Game__GetMouseSubtile(scene, &x, &y);

    const PathPoint target = {(int)floor(x), (int)floor(y)};
    if (target.x == scene->target.x && target.y == scene->target.y) {
        return;
    }
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    Walker_GoTo(&scene->walker, &grid, target);
    scene->target = target;
}

static int Game__FindPortalAt(const SceneGame *scene, int world_x, int world_y) {
    for (int i = 0; i < PORTAL_ENDS; i++) {
        if (!Game__IsPortalHere(scene, i)) {
            continue;
        }
        double          x;
        double          y;
        const PathPoint cell = Game__GetPortalCell(scene, i);
        LevelMap_SubtileToWorld(cell.x + 0.5, cell.y + 0.5, &x, &y);
        SDL_Rect        bounds  = Character_GetBounds(scene->portal_image);
        const SDL_Point point   = {world_x, world_y};
        bounds.x               += (int)floor(x);
        bounds.y               += (int)floor(y);
        if (SDL_PointInRect(&point, &bounds)) {
            return i;
        }
    }
    return NO_PORTAL;
}

static void Game__UpdateHovered(SceneGame *scene) {
    int mouse_x;
    int mouse_y;
    int camera_x;
    int camera_y;
    scene->foe          = NOBODY;
    scene->found        = NO_LOOT;
    scene->found_portal = NO_PORTAL;
    scene->found_warp   = NO_WARP;
    if (scene->button != TOUCH_BUTTON_COUNT) {
        scene->foe     = scene->aim_foe;
        scene->hovered = NOBODY;
        return;
    }
    if (Dialog_IsOpen(scene->dialog) || GamePanels_IsMouseOver(scene->panels)) {
        scene->hovered = NOBODY;
        return;
    }
    InputManager_GetMousePosition(&mouse_x, &mouse_y);
    Game__GetCamera(scene, &camera_x, &camera_y);
    scene->found = Game__FindPlateAt(scene, mouse_x, mouse_y);
    if (scene->found != NO_LOOT) {
        scene->hovered = NOBODY;
        return;
    }
    scene->foe = Monsters_FindAt(scene->monsters, camera_x + mouse_x, camera_y + mouse_y);
    if (scene->foe != NOBODY) {
        scene->hovered = NOBODY;
        return;
    }
    scene->found = Loot_FindAt(scene->loot, camera_x + mouse_x, camera_y + mouse_y);
    if (scene->found != NO_LOOT) {
        scene->hovered = NOBODY;
        return;
    }
    scene->found_portal = Game__FindPortalAt(scene, camera_x + mouse_x, camera_y + mouse_y);
    if (scene->found_portal != NO_PORTAL) {
        scene->hovered = NOBODY;
        return;
    }
    const SDL_Point point = {camera_x + mouse_x, camera_y + mouse_y};
    for (int i = 0; i < LevelMap_GetWarpCount(scene->map); i++) {
        const SDL_Rect bounds = LevelMap_GetWarpBounds(scene->map, i);
        scene->found_warp     = SDL_PointInRect(&point, &bounds) ? i : scene->found_warp;
    }
    if (scene->found_warp != NO_WARP) {
        scene->hovered = NOBODY;
        return;
    }
    scene->hovered =
        Population_FindAt(scene->population, camera_x + mouse_x, camera_y + mouse_y, &scene->name_x, &scene->name_y);
    if (scene->hovered != NOBODY && scene->hovered != scene->named) {
        Label_SetText(scene->name_label, Population_GetName(scene->population, scene->hovered));
        scene->named = scene->hovered;
    }
}

static void Game__UpdateFoeLabel(SceneGame *scene) {
    const int shown = scene->victim != NOBODY ? scene->victim : scene->foe;
    if (shown != NOBODY && shown != scene->named_foe) {
        const bool unique = Monsters_IsUnique(scene->monsters, shown);
        Label_SetText(scene->foe_label, Monsters_GetName(scene->monsters, shown));
        Label_SetColor(scene->foe_label, unique ? 0xC8 : 0xFF, unique ? 0xB0 : 0xFF, unique ? 0x70 : 0xFF, 0xFF);
    }
    scene->named_foe = shown;
}

static Trader Game__GetTrader(const SceneGame *scene, int index) {
    return Shop_FindTrader(Population_GetName(scene->population, index));
}

static Person Game__GetPerson(const SceneGame *scene, int index) {
    return Conversation_FindPerson(Population_GetName(scene->population, index), LevelMap_GetAct(scene->map));
}

static ThingUse Game__GetUse(const SceneGame *scene, int index) {
    int number;
    return Population_GetUse(scene->population, index, &number);
}

// Kashya has the rogues. Warriv knows those who travel with his caravan, until the hero gets to where they live.
static Person Game__GetAgent(const HeroHireling *hireling) {
    return Hirelings_GetOrigin(hireling->kind) == HIRELING_ORIGIN_ROGUES ? PERSON_KASHYA : PERSON_WARRIV;
}

// Lists the kinds that would follow somebody with the level of the hero. Asheara only has her wolves. The list may be
// NULL.
static int Game__CountTravellers(const SceneGame *scene, Person agent, HirelingKind *kinds) {
    int result = 0;
    for (int i = HIRELING_KIND_PRAYER; i < HIRELING_KIND_COUNT; i++) {
        const HirelingOrigin origin = Hirelings_GetOrigin((HirelingKind)i);
        const bool           known  = (agent != PERSON_ASHEARA || origin == HIRELING_ORIGIN_WOLVES) &&
                           (agent != PERSON_QUAL_KEHK || origin == HIRELING_ORIGIN_BARBARIANS);
        if (known && Hirelings_GetFirstLevel(GamePanels_GetHirelingTable(scene->panels), (HirelingKind)i) <=
                         GamePanels_GetHeroLevel(scene->panels)) {
            if (kinds != NULL) {
                kinds[result] = (HirelingKind)i;
            }
            result++;
        }
    }
    return result;
}

enum Progress {
    PROGRESS_DEN,
    PROGRESS_RAVEN,
    PROGRESS_CAIN,
    PROGRESS_STONE,
    PROGRESS_QUEST,
    PROGRESS_STAFF,
    PROGRESS_PASSAGE,
    PROGRESS_KHALIM,
    PROGRESS_BIRD,
    PROGRESS_ICE
};

// What somebody says about a quest, or false if there is nothing to say
static bool Game__GetQuestLine(const SceneGame *scene, int quest, Person person, SpokenLine *line) {
    const int *stages = GamePanels_GetQuests(scene->panels);
    if (quest == NO_QUEST || person == NO_PERSON) {
        return false;
    }
    if (quest == QUEST_STAFF) {
        return Quests_GetStaffLine(person, stages[QUEST_STAFF], line);
    }
    if (quest == QUEST_KHALIM) {
        return Quests_GetKhalimLine(person, stages[QUEST_KHALIM], line);
    }
    if (quest == QUEST_BIRD) {
        return Conversation_GetBirdLine(person, (BirdQuest)stages[QUEST_BIRD], line);
    }
    if (quest == QUEST_CAIN) {
        return Conversation_GetCainLine(person, Quests_IsOffered(QUEST_CAIN, stages), (CainQuest)stages[QUEST_CAIN],
                                        line);
    }
    const bool said = quest == QUEST_ICE ? Conversation_GetIceLine(person, stages[QUEST_SIEGE] >= QUEST_STAGE_DONE,
                                                                   (IceQuest)stages[QUEST_ICE], line)
                                         : Quests_GetLine((QuestId)quest, person, stages, line);
    return said && GameText_Get(line->text, NULL) != NULL; // Not everybody in the last act has something to say
}

// Returns the choices for all quests that somebody has something to say about
static unsigned Game__OfferQuests(const SceneGame *scene, Person person) {
    unsigned  result = 0;
    const int act    = LevelMap_GetAct(scene->map);
    for (int i = 0; i < QUESTS_PER_ACT; i++) {
        SpokenLine line;
        if (Game__GetQuestLine(scene, Quests_Find(act, i + 1), person, &line)) {
            char key[16];
            snprintf(key, sizeof(key), "qstsa%dq%d", act, i + 1);
            Dialog_SetChoiceText(scene->dialog, (DialogChoice)(DIALOG_CHOICE_QUEST_1 + i), GameText_Get(key, "quest"));
            result |= 1U << (DIALOG_CHOICE_QUEST_1 + i);
        }
    }
    return result;
}

// Where somebody takes the hero, or NO_AREA
static int Game__GetJourney(const SceneGame *scene, Person person) {
    if (person == PERSON_WARRIV_2) {
        return LEVEL_ID_BLOOD_MOOR;
    }
    if (person == PERSON_MESHIF_3) {
        return LEVEL_ID_ACT_2_TOWN;
    }
    if (person == PERSON_MESHIF) {
        return GamePanels_GetQuest(scene->panels, QUEST_TOMBS) >= QUEST_STAGE_DONE ? LEVEL_ID_ACT_3_TOWN : NO_AREA;
    }
    const bool free = GamePanels_GetQuest(scene->panels, QUEST_ANDARIEL) >= QUEST_STAGE_DONE;
    return person == PERSON_WARRIV && free ? LEVEL_ID_ACT_2_TOWN : NO_AREA;
}

static void Game__OpenDialog(SceneGame *scene, int index) {
    const Person   person   = Game__GetPerson(scene, index);
    const unsigned talk     = (1U << DIALOG_CHOICE_INTRODUCTION) | (1U << DIALOG_CHOICE_GOSSIP);
    unsigned       choices  = (1U << DIALOG_CHOICE_LEAVE) | (Conversation_IsSilent(person) ? 0 : talk);
    choices                |= Game__OfferQuests(scene, person);
    if (person == PERSON_KASHYA || person == PERSON_WARRIV || person == PERSON_ASHEARA || person == PERSON_QUAL_KEHK) {
        const HeroHireling *hireling = GamePanels_GetHireling(scene->panels);
        const bool          known    = GamePanels_GetQuest(scene->panels, QUEST_RAVEN) == QUEST_STAGE_REWARDED ||
                           GamePanels_GetHeroLevel(scene->panels) >= HIRE_LEVEL;
        const bool travels  = Game__CountTravellers(scene, person, NULL) > 0;
        choices            |= (person == PERSON_KASHYA ? known : travels) ? 1U << DIALOG_CHOICE_HIRE : 0;
        if (hireling->name != 0 && hireling->dead &&
            (Game__GetAgent(hireling) == person || person == PERSON_ASHEARA ||
             person == PERSON_QUAL_KEHK)) { // She can help everybody
            char text[64];
            snprintf(text, sizeof(text), "%s %s: %d", GameText_Get("hireresurrect", "resurrect"),
                     GamePanels_GetHirelingName(hireling), Hirelings_GetRevivalPrice(hireling));
            Dialog_SetChoiceText(scene->dialog, DIALOG_CHOICE_REVIVE, text);
            choices |= 1U << DIALOG_CHOICE_REVIVE;
        }
    }
    if (Game__GetTrader(scene, index) != NO_TRADER) {
        choices |= 1U << DIALOG_CHOICE_TRADE;
        choices |= Shop_CanGamble(Game__GetTrader(scene, index)) ? 1U << DIALOG_CHOICE_GAMBLE : 0;
    }
    if (Game__GetTrader(scene, index) == TRADER_CHARSI) {
        char text[64];
        snprintf(text, sizeof(text), "your name on an item: %d", GamePanels_GetNamePrice(scene->panels));
        Dialog_SetChoiceText(scene->dialog, DIALOG_CHOICE_NAME, text);
        choices |= 1U << DIALOG_CHOICE_NAME;
    }
    if (person == PERSON_CAIN || person == PERSON_CAIN_2 || person == PERSON_CAIN_3 || person == PERSON_CAIN_4 ||
        person == PERSON_CAIN_5) {
        choices |= 1U << DIALOG_CHOICE_IDENTIFY;
    }
    const int journey = Game__GetJourney(scene, person);
    if (journey != NO_AREA) {
        char text[64];
        snprintf(text, sizeof(text), "travel: %s", Game__GetAreaName(scene, Game__GetTownLevel(scene, journey)));
        Dialog_SetChoiceText(scene->dialog, DIALOG_CHOICE_TRAVEL, text);
        choices |= 1U << DIALOG_CHOICE_TRAVEL;
    }
    scene->trader = index;
    Dialog_Open(scene->dialog, Conversation_GetName(person), choices);
}

// Everything that falls goes through here. With others, the host tells everybody including this computer about it.
static void Game__DropIn(SceneGame *scene, int area, const ItemKind *kind, const HeroItem *item, double x, double y) {
    if (current_network == NULL) {
        Loot_Drop(scene->areas[area].loot, kind, item, x, y);
        return;
    }
    const PathPoint cell    = Loot_ReservePlace(scene->areas[area].loot, x, y);
    ItemRecord      record  = {.x = (uint16_t)SDL_max(cell.x, 0), .y = (uint16_t)SDL_max(cell.y, 0), .item = *item};
    Message         content = Session_StartEvent();
    snprintf(record.item.code, sizeof(record.item.code), "%s", kind->code);
    ItemRecord_Write(&content, &record);
    Session_SendEvent(Network_GetSession(current_network), SESSION_EVENT_DROP, area, &content);
}

static void Game__Drop(SceneGame *scene, const ItemKind *kind, const HeroItem *item, double x, double y) {
    Game__DropIn(scene, scene->area, kind, item, x, y);
}

// The reward for the rescue of Cain
static void Game__GiveRing(SceneGame *scene) {
    const ItemKind *kind = ItemTable_Find(GamePanels_GetItemTable(scene->panels), RING_CODE);
    HeroItem        ring = {.quantity = 0};
    if (kind == NULL) {
        return;
    }
    ItemMagic_Enchant(GamePanels_GetMagic(scene->panels), kind, RING_LEVEL, ITEM_QUALITY_RARE, &scene->random, &ring);
    ring.unidentified = false;
    if (!GamePanels_PickUp(scene->panels, kind, &ring)) {
        Game__Drop(scene, kind, &ring, scene->walker.x, scene->walker.y);
    }
}

// They always know the same ones until the hero learns something or hires one of them
static void Game__OpenOffers(SceneGame *scene, Person agent) {
    const DataTable *table   = GamePanels_GetHirelingTable(scene->panels);
    const int        level   = GamePanels_GetHeroLevel(scene->panels);
    unsigned         choices = 1U << DIALOG_CHOICE_LEAVE;
    HirelingKind     kinds[HIRELING_KIND_COUNT];
    const int        count = Game__CountTravellers(scene, agent, kinds);
    const bool       fresh = scene->offer_level != level || scene->offer_agent != agent;
    for (int i = 0; i < OFFER_COUNT; i++) {
        HeroHireling *offer = &scene->offers[i];
        char          text[96];
        if (fresh && agent != PERSON_KASHYA) {
            const int pick = (int)Combat_Random(&scene->random, (uint32_t)count);
            *offer         = Hirelings_RollKind(table, kinds[pick], level, &scene->random);
        } else if (fresh) {
            *offer = Hirelings_Roll(table, level, &scene->random);
        }
        snprintf(text, sizeof(text), "%s, level %d, %s: %d", GamePanels_GetHirelingName(offer), offer->level,
                 Hirelings_GetTrade(offer->kind), Hirelings_GetPrice(table, offer));
        Dialog_SetChoiceText(scene->dialog, (DialogChoice)(DIALOG_CHOICE_OFFER_1 + i), text);
        choices |= 1U << (DIALOG_CHOICE_OFFER_1 + i);
    }
    scene->offer_level = level;
    scene->offer_agent = agent;
    Dialog_Open(scene->dialog, Conversation_GetName(agent), choices);
}

// Takes the place of the one before
static bool Game__Hire(SceneGame *scene, const HeroHireling *hireling, int price) {
    if (!GamePanels_Hire(scene->panels, hireling, price)) {
        return false;
    }
    char text[96];
    snprintf(text, sizeof(text), "%s follows you now", GamePanels_GetHirelingName(hireling));
    GamePanels_ShowMessage(scene->panels, text);
    scene->escorted    = false;
    scene->offer_level = 0;
    return true;
}

// The hireling is wherever the hero is, unless somebody was faster
static void Game__UpdateHireling(SceneGame *scene) {
    const HeroHireling *hireling = GamePanels_GetHireling(scene->panels);
    if (hireling->name == 0 || hireling->dead) {
        return;
    }
    if (!scene->escorted) {
        const Summon summon = GamePanels_GetHirelingSummon(scene->panels);
        const Circle place  = {scene->walker.x, scene->walker.y, 0};
        scene->promoted     = false;
        scene->escorted     = Monsters_Summon(scene->monsters, &summon, place, NULL);
    } else if (Monsters_CountAllies(scene->monsters, HIRELING_SKILL) == 0) {
        char text[96];
        snprintf(text, sizeof(text), "%s has died. %s can help", GamePanels_GetHirelingName(hireling),
                 Conversation_GetName(Game__GetAgent(hireling)));
        GamePanels_ShowMessage(scene->panels, text);
        GamePanels_LoseHireling(scene->panels);
        scene->escorted = false;
    }
    Monsters_HealAlly(scene->monsters, HIRELING_SKILL, GamePanels_TakeHirelingHealing(scene->panels));
    if (GamePanels_TakeHirelingChange(scene->panels) && scene->escorted) {
        const Summon summon = GamePanels_GetHirelingSummon(scene->panels);
        Monsters_ImproveAlly(scene->monsters, &summon);
    }
    if (scene->promoted && scene->escorted) {
        const Summon summon = GamePanels_GetHirelingSummon(scene->panels);
        Monsters_ImproveAlly(scene->monsters, &summon);
        Monsters_HealAlly(scene->monsters, HIRELING_SKILL, summon.life);
        scene->promoted = false;
        char text[96];
        snprintf(text, sizeof(text), "%s is level %d now", GamePanels_GetHirelingName(hireling), hireling->level);
        GamePanels_ShowMessage(scene->panels, text);
    }
    GamePanels_SetHirelingLife(scene->panels, Monsters_GetAllyLife(scene->monsters, HIRELING_SKILL));
}

// Which quest it was, for the other players

// The whole company did it, wherever they are
static void Game__TellProgress(const SceneGame *scene, enum Progress progress, int stage) {
    Message content = Session_StartEvent();
    (void)scene;
    if (current_network == NULL) {
        return;
    }
    Message_WriteU8(&content, progress);
    Message_WriteU8(&content, (uint32_t)stage);
    Session_SendEvent(Network_GetSession(current_network), SESSION_EVENT_PROGRESS, 0, &content);
}

// Kashya sends somebody along, unless another one would lose the place. Returns false if the hero has to come again.
static bool Game__GiveHireling(SceneGame *scene) {
    const HeroHireling *current = GamePanels_GetHireling(scene->panels);
    if (current->name != 0 && !current->dead) {
        return true;
    }
    const HeroHireling gift = Hirelings_Roll(GamePanels_GetHirelingTable(scene->panels),
                                             GamePanels_GetHeroLevel(scene->panels), &scene->random);
    return Game__Hire(scene, &gift, 0);
}

// A weapon or a helmet that only heroes of this class can use
static void Game__GiveAnyasGift(SceneGame *scene) {
    static const char *const codes[HERO_CLASS_COUNT] = {
        [HERO_CLASS_AMAZON] = "am1",  [HERO_CLASS_SORCERESS] = "ob2", [HERO_CLASS_NECROMANCER] = "ne2",
        [HERO_CLASS_PALADIN] = "pa2", [HERO_CLASS_BARBARIAN] = "ba2", [HERO_CLASS_DRUID] = "dr2",
        [HERO_CLASS_ASSASSIN] = "ktr"};
    const char     *code = codes[current_hero.hero_class];
    const ItemKind *kind = ItemTable_Find(GamePanels_GetItemTable(scene->panels), code);
    HeroItem        gift = {.quantity = 0};
    if (kind == NULL) {
        Game__GiveRing(scene);
        return;
    }
    ItemMagic_Enchant(GamePanels_GetMagic(scene->panels), kind, GIFT_LEVEL, ITEM_QUALITY_RARE, &scene->random, &gift);
    gift.unidentified = false;
    if (!GamePanels_PickUp(scene->panels, kind, &gift)) {
        Game__Drop(scene, kind, &gift, scene->walker.x, scene->walker.y);
    }
}

// The stage of the quest after somebody spoke about it, with everything that comes with it
static void Game__AdvanceQuest(SceneGame *scene, int quest, Person person) {
    const int old = GamePanels_GetQuest(scene->panels, (QuestId)quest);
    if (quest == QUEST_CAIN) {
        // The reward comes first, because the quest is saved at once
        if (old == CAIN_QUEST_RESCUED && person == PERSON_AKARA) {
            Game__GiveRing(scene);
        }
        GamePanels_SetQuest(scene->panels, QUEST_CAIN, Conversation_AdvanceCain(person, (CainQuest)old));
        if (old == CAIN_QUEST_SCROLL && person == PERSON_AKARA) {
            Game__TellProgress(scene, PROGRESS_CAIN, CAIN_QUEST_KEY); // She only needs to read it once
        }
        return;
    }
    if (quest == QUEST_STAFF) {
        GamePanels_SetQuest(scene->panels, QUEST_STAFF, Quests_AdvanceStaff(person, old));
        return;
    }
    if (quest == QUEST_KHALIM) {
        GamePanels_SetQuest(scene->panels, QUEST_KHALIM, Quests_AdvanceKhalim(person, old));
        return;
    }
    if (quest == QUEST_BIRD) {
        GamePanels_SetQuest(scene->panels, QUEST_BIRD, (int)Conversation_AdvanceBird(person, (BirdQuest)old));
        return;
    }
    if (quest == QUEST_ICE) {
        const bool offered = GamePanels_GetQuest(scene->panels, QUEST_SIEGE) >= QUEST_STAGE_DONE;
        const int  next    = (int)Conversation_AdvanceIce(person, offered, (IceQuest)old);
        if (next != old && next == ICE_QUEST_REWARDED) {
            Game__GiveAnyasGift(scene);
        }
        GamePanels_SetQuest(scene->panels, QUEST_ICE, next);
        return;
    }
    const int stage = Quests_Advance((QuestId)quest, person, GamePanels_GetQuests(scene->panels));
    if (quest == QUEST_RESCUE && old != stage && stage == QUEST_STAGE_REWARDED) {
        static const char *const runes[] = {"r07", "r08", "r09"};
        for (size_t i = 0; i < SDL_arraysize(runes); i++) {
            const ItemKind *kind = ItemTable_Find(GamePanels_GetItemTable(scene->panels), runes[i]);
            const HeroItem  rune = {.quantity = 0};
            if (kind != NULL && !GamePanels_PickUp(scene->panels, kind, &rune)) {
                Game__Drop(scene, kind, &rune, scene->walker.x, scene->walker.y);
            }
        }
    }
    if (quest == QUEST_RAVEN && old != stage && stage == QUEST_STAGE_REWARDED && !Game__GiveHireling(scene)) {
        return;
    }
    if (quest == QUEST_GIDBINN && old != stage && stage == QUEST_STAGE_REWARDED) {
        Game__GiveRing(scene);
    }
    GamePanels_SetQuest(scene->panels, (QuestId)quest, stage);
    if (quest == QUEST_BETRAYAL && old != stage && stage == QUEST_STAGE_GIVEN) {
        scene->passages |= 1U << PASSAGE_TEMPLE;
        Game__PlacePassage(scene, PASSAGE_TEMPLE);
        Game__TellProgress(scene, PROGRESS_PASSAGE, PASSAGE_TEMPLE);
    }
}

static void Game__UpdateDialog(SceneGame *scene, uint64_t delta) {
    if (scene->service != 0 && !Dialog_IsOpen(scene->dialog)) {
        if (scene->service == QUEST_TOOLS) {
            GamePanels_StartImbuing(scene->panels);
        } else if (scene->service == QUEST_SIEGE) {
            GamePanels_StartDrilling(scene->panels);
        } else {
            GamePanels_StartEngraving(scene->panels);
        }
        scene->service = 0;
    }
    if (scene->dead || GamePanels_IsOpen(scene->panels)) {
        Dialog_Close(scene->dialog);
    }
    const DialogChoice choice = Dialog_Update(scene->dialog, delta);
    if (choice == NO_DIALOG_CHOICE) {
        return;
    }
    if (scene->trader == NOBODY) { // It is a book
        Dialog_Close(scene->dialog);
        return;
    }
    const int    index  = scene->trader;
    const Person person = Game__GetPerson(scene, index);
    SpokenLine   line;
    if (person == NO_PERSON) { // Has left in the meantime
        scene->trader = NOBODY;
        Dialog_Close(scene->dialog);
        return;
    }
    if (choice >= DIALOG_CHOICE_QUEST_1 && choice <= DIALOG_CHOICE_QUEST_6) {
        const int quest = Quests_Find(LevelMap_GetAct(scene->map), choice - DIALOG_CHOICE_QUEST_1 + 1);
        if (Game__GetQuestLine(scene, quest, person, &line)) {
            Game__AdvanceQuest(scene, quest, person);
            Game__OpenDialog(scene, index); // There may be something else to talk about now
            Dialog_Say(scene->dialog, &line);
            if (((quest == QUEST_TOOLS && person == PERSON_CHARSI) ||
                 (quest == QUEST_SIEGE && person == PERSON_LARZUK) ||
                 (quest == QUEST_BETRAYAL && person == PERSON_ANYA)) &&
                GamePanels_GetQuest(scene->panels, (QuestId)quest) == QUEST_STAGE_DONE) {
                scene->service = quest; // After it was said
            }
        }
        return;
    }
    switch (choice) {
    case DIALOG_CHOICE_HIRE:
        Game__OpenOffers(scene, person);
        return;
    case DIALOG_CHOICE_REVIVE: {
        const HeroHireling hireling = *GamePanels_GetHireling(scene->panels);
        Dialog_Close(scene->dialog);
        Game__Hire(scene, &hireling, Hirelings_GetRevivalPrice(&hireling));
        return;
    }
    case DIALOG_CHOICE_OFFER_1:
    case DIALOG_CHOICE_OFFER_2:
    case DIALOG_CHOICE_OFFER_3: {
        const HeroHireling hireling = scene->offers[choice - DIALOG_CHOICE_OFFER_1];
        Dialog_Close(scene->dialog);
        Game__Hire(scene, &hireling, Hirelings_GetPrice(GamePanels_GetHirelingTable(scene->panels), &hireling));
        return;
    }
    case DIALOG_CHOICE_TRAVEL: {
        const int journey = Game__GetJourney(scene, person);
        Dialog_Close(scene->dialog);
        if (journey == NO_AREA || !Game__LoadArea(scene, journey)) {
            GamePanels_ShowMessage(scene->panels, "The level could not be loaded");
            return;
        }
        if (GamePanels_GetQuest(scene->panels, QUEST_ANDARIEL) == QUEST_STAGE_DONE) {
            GamePanels_SetQuest(scene->panels, QUEST_ANDARIEL, QUEST_STAGE_REWARDED);
        }
        const LevelMap *map = scene->areas[journey].map;
        Game__EnterArea(scene, journey, Game__FindFreeSubtile(map, LevelMap_GetStart(map)));
        return;
    }
    case DIALOG_CHOICE_NAME:
        Dialog_Close(scene->dialog);
        GamePanels_StartNaming(scene->panels);
        return;
    case DIALOG_CHOICE_IDENTIFY: {
        char      text[64];
        const int count = GamePanels_IdentifyAll(scene->panels);
        snprintf(text, sizeof(text), count == 0 ? "There is nothing to identify" : "%d identified", count);
        GamePanels_ShowMessage(scene->panels, text);
        Dialog_Close(scene->dialog);
        return;
    }
    case DIALOG_CHOICE_INTRODUCTION:
        line = Conversation_GetIntroduction(person, current_hero.hero_class);
        break;
    case DIALOG_CHOICE_GOSSIP:
        line = Conversation_GetGossip(person, current_hero.hero_class, scene->gossip[person]++);
        break;
    case DIALOG_CHOICE_GAMBLE:
        Dialog_Close(scene->dialog);
        GamePanels_OpenGamble(scene->panels, Game__GetTrader(scene, index));
        return;
    case DIALOG_CHOICE_TRADE:
        Dialog_Close(scene->dialog);
        GamePanels_OpenShop(scene->panels, Game__GetTrader(scene, index));
        return;
    default:
        Dialog_Close(scene->dialog);
        return;
    }
    Game__OpenDialog(scene, index); // There may be something else to talk about now
    Dialog_Say(scene->dialog, &line);
}

// The hero says something about what happens in an act
static void Game__CommentAct(const SceneGame *scene, int act, const char *event) {
    char sound[64];
    snprintf(sound, sizeof(sound), "ESOUND_%s_ACT%d_%s", HeroClass_GetName(current_hero.hero_class), act, event);
    for (char *ch = sound; *ch != '\0'; ch++) {
        *ch = (char)toupper((unsigned char)*ch);
    }
    Dialog_PlayVoice(scene->dialog, sound);
}

static void Game__Comment(const SceneGame *scene, const char *event) { Game__CommentAct(scene, 1, event); }

static void Game__FinishDen(SceneGame *scene) {
    if (GamePanels_GetQuest(scene->panels, QUEST_DEN) < QUEST_STAGE_DONE) {
        GamePanels_SetQuest(scene->panels, QUEST_DEN, QUEST_STAGE_DONE);
        GamePanels_ShowMessage(scene->panels, "The Den of Evil is cleared. Return to Akara for a reward");
        Game__Comment(scene, "COMPLETE_DEN");
    }
}

// For everybody in the company, whoever did it
static void Game__FinishQuest(SceneGame *scene, QuestId quest) {
    static const struct {
        const char *message;
        const char *comment;
    } ends[QUEST_COUNT] = {
        [QUEST_RAVEN]    = {"Blood Raven is dead. Return to Kashya for a reward",   "COMPLETE_BURIAL"   },
        [QUEST_TOWER]    = {"The Countess is dead. Her treasure is yours",          "COMPLETE_TOWER"    },
        [QUEST_TOOLS]    = {"You found the Horadric Malus. Return to Charsi",       NULL                },
        [QUEST_ANDARIEL] = {"Andariel is dead. Warriv can take you to the east",    "COMPLETE_ANDARIEL" },
        [QUEST_RADAMENT] = {"Radament is dead. Return to Atma for a reward",        "COMPLETE_RADAMENT" },
        [QUEST_SUN]      = {"The sun shines again. Return to Drognan",              "COMPLETE_TAINTED"  },
        [QUEST_ARCANE]   = {"The journal opens a portal to the Canyon of the Magi", NULL                },
        [QUEST_SUMMONER] = {"The Summoner is dead. Return to Drognan",              "COMPLETE_SUMMONER" },
        [QUEST_TOMBS]    = {"Duriel is dead. Return to Jerhyn",                     "COMPLETE_TOMBS"    },
        [QUEST_TOME]     = {"You found the tome of Lam Esen. Return to Alkor",      "COMPLETE_LAMESEN"  },
        [QUEST_GIDBINN]  = {"You have the Gidbinn. Return to Ormus",                "COMPLETE_BLADE"    },
        [QUEST_COUNCIL]  = {"The High Council is dead. Ask Cain what to do",        "COMPLETE_BLACKENED"},
        [QUEST_GUARDIAN] = {"Mephisto is dead. A portal leads into hell",           "COMPLETE_GUARDIAN" },
        [QUEST_IZUAL]    = {"Izual is free. Return to Tyrael for a reward",         "FREE_IZUAL"        },
        [QUEST_DIABLO]   = {"Diablo is dead. Tyrael opens a portal to Harrogath",   "KILL_DIABLO"       },
        [QUEST_FORGE]    = {"The Soulstone of Mephisto is destroyed",               NULL                },
        [QUEST_SIEGE]    = {"Shenk is dead. Return to Larzuk for a reward",         "DEFEAT_OVERSEER"   },
        [QUEST_RESCUE]   = {"All soldiers are free. Return to Qual-Kehk",           "RESCUED_WUSSIES"   },
        [QUEST_BETRAYAL] = {"Nihlathak is dead. Return to Anya",                    "DEFEAT_NIHLATHAK"  },
        [QUEST_ANCIENTS] = {"You are worthy. The way to the Worldstone is open",    NULL                },
        [QUEST_BAAL]     = {"Baal is dead. You have saved the world",               "DEFEAT_BAAL"       },
    };
    if (quest == QUEST_BAAL) { // Also for those who have killed him before
        scene->passages |= 1U << PASSAGE_END;
        Game__PlacePassage(scene, PASSAGE_END);
    }
    if (GamePanels_GetQuest(scene->panels, quest) >= QUEST_STAGE_DONE) {
        return;
    }
    GamePanels_SetQuest(scene->panels, quest, QUEST_STAGE_DONE);
    if (ends[quest].message != NULL) {
        GamePanels_ShowMessage(scene->panels, ends[quest].message);
    }
    if (ends[quest].comment != NULL) {
        Game__CommentAct(scene, Quests_GetInfo(quest)->act, ends[quest].comment);
    }
    if (quest == QUEST_ANCIENTS) {
        GamePanels_RaiseLevel(scene->panels); // Their reward is what they know
        Dialog_PlayVoice(scene->dialog, "ESOUND_ANCIENT_ACT5_REWARD_SPIEL");
    }
    Game__UpdateAllQuestThings(scene);
}

// Parts of the staff, for everybody in the company
static void Game__AddStaffParts(SceneGame *scene, int parts) {
    const int old  = GamePanels_GetQuest(scene->panels, QUEST_STAFF);
    const int next = old | parts;
    if (next == old) {
        return;
    }
    GamePanels_SetQuest(scene->panels, QUEST_STAFF, next);
    Game__UpdateAllQuestThings(scene);
    if ((parts & STAFF_QUEST_PLACED) != 0) {
        GamePanels_ShowMessage(scene->panels, "The staff opens the way into the chamber of Tal Rasha");
    } else if ((next & STAFF_QUEST_WHOLE) == STAFF_QUEST_WHOLE && (old & STAFF_QUEST_WHOLE) != STAFF_QUEST_WHOLE) {
        GamePanels_ShowMessage(scene->panels, "The cube joins the shaft and the amulet: you have the Horadric Staff");
    } else if ((parts & STAFF_QUEST_CUBE) != 0) {
        GamePanels_ShowMessage(scene->panels, "You found the Horadric Cube");
    } else if ((parts & STAFF_QUEST_SHAFT) != 0) {
        GamePanels_ShowMessage(scene->panels, "You found the Staff of Kings");
    } else if ((parts & STAFF_QUEST_AMULET) != 0) {
        GamePanels_ShowMessage(scene->panels, "You found the Amulet of the Viper");
    } else if ((parts & STAFF_QUEST_SCROLL) != 0) {
        GamePanels_ShowMessage(scene->panels, "You found the Horadric Scroll. Cain may be able to read it");
    }
}

// The same for what is left of Khalim
static void Game__AddRelics(SceneGame *scene, int parts) {
    static const struct {
        int         part;
        const char *text;
    } relics[] = {
        {KHALIM_QUEST_EYE,   "You found Khalim's Eye"  },
        {KHALIM_QUEST_HEART, "You found Khalim's Heart"},
        {KHALIM_QUEST_BRAIN, "You found Khalim's Brain"},
        {KHALIM_QUEST_FLAIL, "You found Khalim's Flail"},
    };
    const int old  = GamePanels_GetQuest(scene->panels, QUEST_KHALIM);
    const int next = old | parts;
    if (next == old) {
        return;
    }
    GamePanels_SetQuest(scene->panels, QUEST_KHALIM, next);
    Game__UpdateAllQuestThings(scene);
    if ((parts & KHALIM_QUEST_SMASHED) != 0) {
        GamePanels_ShowMessage(scene->panels, "The orb is broken. The way to Mephisto is open");
        Game__CommentAct(scene, 3, "COMPLETE_BENEATH");
        return;
    }
    if ((next & KHALIM_QUEST_WHOLE) == KHALIM_QUEST_WHOLE) {
        GamePanels_ShowMessage(scene->panels, "The cube joins the relics: you have Khalim's Will");
        return;
    }
    for (size_t i = 0; i < SDL_arraysize(relics); i++) {
        if ((parts & relics[i].part) != 0) {
            GamePanels_ShowMessage(scene->panels, relics[i].text);
        }
    }
}

static void Game__FindFigurine(SceneGame *scene) {
    if (GamePanels_GetQuest(scene->panels, QUEST_BIRD) == BIRD_QUEST_UNKNOWN) {
        GamePanels_SetQuest(scene->panels, QUEST_BIRD, BIRD_QUEST_FIGURINE);
        GamePanels_ShowMessage(scene->panels, "You found a figurine of jade. Cain may know more about it");
        Game__CommentAct(scene, 3, "FIND_JADE");
    }
}

static void Game__FreeAnya(SceneGame *scene) {
    if (GamePanels_GetQuest(scene->panels, QUEST_ICE) < ICE_QUEST_FREE) {
        GamePanels_SetQuest(scene->panels, QUEST_ICE, ICE_QUEST_FREE);
        GamePanels_ShowMessage(scene->panels, "Anya is free. Return to Malah for a reward");
        Dialog_PlayVoice(scene->dialog, "ESOUND_ANYA_ACT5_Q3_RESCUE");
        Game__UpdateAllQuestThings(scene);
        if (scene->areas[LEVEL_ID_ACT_5_TOWN].map != NULL) {
            Game__PlaceQuestThings(scene, LEVEL_ID_ACT_5_TOWN);
        }
    }
}

// Lets things of the quest look as if they were used, in an area that is loaded
static void Game__ActivateThing(const SceneGame *scene, int area, ThingUse use, int wanted) {
    Population *population = scene->areas[area].population;
    for (int i = 0; population != NULL && i < (int)Population_GetCount(population); i++) {
        int number;
        if (Population_GetUse(population, i, &number) == use && (wanted < 0 || number == wanted)) {
            Population_Activate(population, i);
        }
    }
}

// Goes on with the search for Cain. The stages in between do not matter for those who come later.
static void Game__AdvanceCain(SceneGame *scene, CainQuest stage) {
    const CainQuest quest = (CainQuest)GamePanels_GetQuest(scene->panels, QUEST_CAIN);
    if (quest >= stage) {
        return;
    }
    GamePanels_SetQuest(scene->panels, QUEST_CAIN, stage);
    if (stage == CAIN_QUEST_SCROLL) {
        GamePanels_ShowMessage(scene->panels, "The Scroll of Inifuss was found. Akara may be able to read it");
        Game__ActivateThing(scene, LEVEL_ID_DARK_WOOD, THING_USE_TREE, -1);
    } else if (stage == CAIN_QUEST_KEY) {
        GamePanels_ShowMessage(scene->panels, "Akara could read the scroll. Go to the Cairn Stones");
    }
    if (quest < CAIN_QUEST_OPENED && stage >= CAIN_QUEST_OPENED && scene->areas[LEVEL_ID_STONY_FIELD].map != NULL) {
        scene->stones = 0;
        Dialog_PlayVoice(scene->dialog, "ESOUND_CAIRN_SUCCESS");
        Game__PlaceQuestThings(scene, LEVEL_ID_STONY_FIELD);
    }
    if (stage == CAIN_QUEST_RESCUED) {
        Game__ActivateThing(scene, LEVEL_ID_TRISTRAM, THING_USE_GIBBET, -1);
        Dialog_PlayVoice(scene->dialog, "ESOUND_OBJECT_GIBBET_DROP");
        Game__Comment(scene, "RESCUE_CAIN");
        GamePanels_ShowMessage(scene->panels, "Cain is free. He waits for you in the Rogue Encampment");
        Game__PlaceQuestThings(scene, LEVEL_ID_BLOOD_MOOR);
    }
}

// Whoever helped tells everybody in the company about the last cage. Those who come later only see open ones.
static void Game__CheckCages(SceneGame *scene) {
    const unsigned cages = ((1U << CAGE_COUNT) - 1) << PASSAGE_CAGE;
    if (scene->rescuer && (scene->passages & cages) == cages) {
        scene->rescuer = false;
        Game__FinishQuest(scene, QUEST_RESCUE);
        Game__TellProgress(scene, PROGRESS_QUEST, QUEST_RESCUE);
    }
}

static void Game__ReadProgress(SceneGame *scene, Message *content) {
    const int progress = Message_ReadU8(content);
    const int stage    = Message_ReadU8(content);
    if (content->broken) {
        return;
    }
    if (progress == PROGRESS_DEN) {
        Game__FinishDen(scene);
    } else if (progress == PROGRESS_RAVEN) {
        Game__FinishQuest(scene, QUEST_RAVEN);
    } else if (progress == PROGRESS_PASSAGE && stage < PASSAGE_COUNT) {
        scene->passages |= 1U << stage;
        Game__PlacePassage(scene, (Passage)stage);
        Game__CheckCages(scene);
    } else if (progress == PROGRESS_STAFF && stage > 0 && stage < STAFF_QUEST_COUNT) {
        Game__AddStaffParts(scene, stage & ~(int)STAFF_QUEST_READ);
    } else if (progress == PROGRESS_KHALIM && stage > 0 && stage < KHALIM_QUEST_COUNT) {
        Game__AddRelics(scene, stage & ~(int)KHALIM_QUEST_TOLD);
    } else if (progress == PROGRESS_BIRD) {
        Game__FindFigurine(scene);
    } else if (progress == PROGRESS_ICE) {
        Game__FreeAnya(scene);
    } else if (progress == PROGRESS_QUEST && stage < QUEST_COUNT && Quests_HasStages((QuestId)stage)) {
        Game__FinishQuest(scene, (QuestId)stage);
    } else if (progress == PROGRESS_CAIN && stage >= CAIN_QUEST_SCROLL && stage <= CAIN_QUEST_RESCUED) {
        Game__AdvanceCain(scene, (CainQuest)stage);
    } else if (progress == PROGRESS_STONE && stage > 0 && stage < CAIRN_STONES &&
               GamePanels_GetQuest(scene->panels, QUEST_CAIN) == CAIN_QUEST_KEY) {
        int order[CAIRN_STONES];
        Conversation_GetCairnOrder(Game__GetSeed(), order);
        for (; scene->stones < stage; scene->stones++) {
            Game__ActivateThing(scene, LEVEL_ID_STONY_FIELD, THING_USE_STONE, order[scene->stones]);
        }
    }
}

static bool Game__IsSomebodyNear(const SceneGame *scene, int area, PathPoint place, double range) {
    bool result = scene->area == area && hypot(place.x - scene->walker.x, place.y - scene->walker.y) <= range;
    for (int i = 0; current_network != NULL && i < SESSION_MAX_PLAYERS; i++) {
        const SessionPlayer *player  = Session_GetPlayer(Network_GetSession(current_network), i);
        result                      |= player->present && player->placed && player->pose.area == area &&
                  hypot(place.x - player->pose.x, place.y - player->pose.y) <= range;
    }
    return result;
}

// Baal sends one wave after the other, and leaves after the last one
static void Game__CallServants(SceneGame *scene) {
    const Area *area = &scene->areas[LEVEL_ID_THRONE];
    if (area->monsters == NULL || (scene->passages & (1U << PASSAGE_WORLDSTONE)) != 0) {
        return;
    }
    for (int i = 0; i < WAVE_COUNT; i++) {
        const Wave *wave = &area->waves[i];
        if (Game__IsWaveOver(area, i)) {
            continue;
        }
        if (wave->count > 0 && Monsters_IsAsleep(area->monsters, wave->first) && !Monsters_IsRemote(area->monsters)) {
            if (i == 0 && !Game__IsSomebodyNear(scene, LEVEL_ID_THRONE, LevelMap_GetGoal(area->map), THRONE_SIGHT)) {
                return;
            }
            for (int k = 0; k < wave->count; k++) {
                Monsters_Show(area->monsters, wave->first + k);
            }
            if (scene->area == LEVEL_ID_THRONE) {
                Dialog_PlayVoice(scene->dialog, "ESOUND_MONSTER_BAAL_TAUNT_1");
                GamePanels_ShowMessage(scene->panels, "Baal calls his servants");
            }
        }
        return;
    }
    scene->passages |= 1U << PASSAGE_WORLDSTONE;
    Game__PlacePassage(scene, PASSAGE_WORLDSTONE);
    Game__TellProgress(scene, PROGRESS_PASSAGE, PASSAGE_WORLDSTONE);
    GamePanels_ShowMessage(scene->panels, "Baal leaves for the Worldstone. His portal is still open");
}

// Those who woke up count as bosses from then on
static void Game__CountSleepers(Area *area) {
    for (int i = area->boss_count; area->monsters != NULL && i < area->sleeper_count; i++) {
        if (Monsters_IsAsleep(area->monsters, area->sleepers[i])) {
            return;
        }
        Game__AddBoss(area, area->sleepers[i]);
    }
}

// Whoever leaves before all three are dead has to begin again. Also for those who were never there, otherwise they
// would tell the others that the altar was touched.
static void Game__RestAncients(SceneGame *scene, uint64_t delta) {
    static const PathPoint anywhere = {0, 0};
    Area                  *area     = &scene->areas[LEVEL_ID_SUMMIT];
    const bool             touched  = (scene->passages & (1U << PASSAGE_ALTAR)) != 0;
    const bool             over     = area->boss_dead || (area->monsters != NULL && Game__AreBossesDead(area));
    const bool waiting = touched && !over && !Game__IsSomebodyNear(scene, LEVEL_ID_SUMMIT, anywhere, INFINITY);
    scene->rest_time   = waiting ? scene->rest_time + delta : 0;
    if (scene->rest_time < REST_TIME) {
        return;
    }
    scene->rest_time  = 0;
    scene->passages  &= ~(1U << PASSAGE_ALTAR);
    if (area->monsters == NULL) {
        return;
    }
    area->awake      = false;
    area->boss_count = 0;
    for (int i = 0; i < area->sleeper_count; i++) {
        Monsters_Hide(area->monsters, area->sleepers[i]);
    }
    Population_ReturnGroup(area->population, PEOPLE_GROUP_STATUES);
}

// The cube asks for the reason
static void Game__UpdateCowPortal(SceneGame *scene) {
    const char *refusal = NULL;
    if (scene->area != LEVEL_ID_BLOOD_MOOR || !LevelMap_IsTownAt(scene->map, scene->walker.x, scene->walker.y)) {
        refusal = "This only works in the camp of the rogues";
    } else if (GamePanels_GetQuest(scene->panels, QUEST_BAAL) < QUEST_STAGE_DONE) {
        refusal = "You have to defeat Baal first";
    } else if ((scene->passages & (1U << PASSAGE_COWS)) != 0) {
        refusal = "The portal is open already";
    }
    GamePanels_SetCowRefusal(scene->panels, refusal);
    if (GamePanels_TakeCowPortal(scene->panels)) {
        scene->passages |= 1U << PASSAGE_COWS;
        Game__PlacePassage(scene, PASSAGE_COWS);
        Game__TellProgress(scene, PROGRESS_PASSAGE, PASSAGE_COWS);
        GameSound_Play(&scene->travel_sound);
        GamePanels_ShowMessage(scene->panels, "Moo?");
    }
}

static void Game__UpdateQuest(SceneGame *scene) {
    if (scene->areas[LEVEL_ID_DEN_OF_EVIL].monsters != NULL) {
        GamePanels_SetMonstersLeft(scene->panels, Monsters_CountAlive(scene->areas[LEVEL_ID_DEN_OF_EVIL].monsters));
    }
    for (int i = 0; i < QUEST_COUNT; i++) {
        static const char *const comments[QUEST_COUNT] = {[QUEST_DEN]      = "FIND_DEN",
                                                          [QUEST_RAVEN]    = "FIND_BURIAL",
                                                          [QUEST_RADAMENT] = "FIND_RADAMENT",
                                                          [QUEST_SUN]      = "FIND_CLAWVIPER",
                                                          [QUEST_ARCANE]   = "FIND_ARCANE",
                                                          [QUEST_TOMBS]    = "FIND_TOMB_TRUE",
                                                          [QUEST_TOME]     = "FIND_LAMESEN",
                                                          [QUEST_COUNCIL]  = "FIND_BLACKENED",
                                                          [QUEST_GUARDIAN] = "FIND_GUARDIAN",
                                                          [QUEST_SIEGE]    = "FIND_WILDERNESS",
                                                          [QUEST_BETRAYAL] = "FIND_NIHLATHAK",
                                                          [QUEST_ANCIENTS] = "FIND_MOUNTAINTOP",
                                                          [QUEST_BAAL]     = "FIND_WORLDSTONE"};
        const int                old                   = GamePanels_GetQuest(scene->panels, (QuestId)i);
        const int                next = (int)Quests_Enter((QuestId)i, scene->area, GamePanels_GetQuests(scene->panels));
        if (next == old) {
            continue;
        }
        GamePanels_SetQuest(scene->panels, (QuestId)i, next);
        if (i == QUEST_SUN && next == QUEST_STAGE_GIVEN) {
            GamePanels_ShowMessage(scene->panels, "The sun goes out. Somebody in the town may know why");
        }
        if (next == QUEST_STAGE_ENTERED && comments[i] != NULL) {
            Game__CommentAct(scene, Quests_GetInfo((QuestId)i)->act, comments[i]);
        }
    }
    Game__CallServants(scene);
    // They may also be killed by heroes who do not have the quest, by allies or poison, and after the hero has left
    for (int i = 0; i < AREA_COUNT; i++) {
        Area *area = &scene->areas[i];
        for (int k = 0; area->monsters != NULL && area->awake && k < area->sleeper_count; k++) {
            Monsters_Show(area->monsters, area->sleepers[k]); // Whoever controlled them may have left before
        }
        Game__CountSleepers(area);
        if (area->monsters == NULL || area->boss_dead || Regions_Find(i)->quest == 0 || !Game__AreBossesDead(area) ||
            area->boss_count < area->sleeper_count) {
            continue;
        }
        const int quest = Regions_Find(i)->quest - 1;
        area->boss_dead = true;
        if (quest == QUEST_BIRD) {
            Game__FindFigurine(scene);
            Game__TellProgress(scene, PROGRESS_BIRD, 0);
            continue;
        }
        Game__FinishQuest(scene, (QuestId)quest);
        Game__TellProgress(scene, PROGRESS_QUEST, quest);
        if (quest == QUEST_COUNCIL) {
            Game__AddRelics(scene, KHALIM_QUEST_FLAIL);
            Game__TellProgress(scene, PROGRESS_KHALIM, KHALIM_QUEST_FLAIL);
        }
    }
}

// The cave may also be cleared by heroes who did not talk to Akara before
static void Game__CountDenKill(SceneGame *scene) {
    const int left = Monsters_CountAlive(scene->monsters);
    if (scene->area != LEVEL_ID_DEN_OF_EVIL || left > FEW_LEFT) {
        return;
    }
    if (left == 0) {
        Game__TellProgress(scene, PROGRESS_DEN, 0); // Also if only the others needed that
    }
    if (GamePanels_GetQuest(scene->panels, QUEST_DEN) >= QUEST_STAGE_DONE) {
        return;
    }
    char text[128];
    if (left > 0) {
        QuestPanel_DescribeMonsters(left, text, sizeof(text));
        GamePanels_ShowMessage(scene->panels, text);
        return;
    }
    Game__FinishDen(scene);
}

static void Game__Visit(SceneGame *scene, int index) {
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    scene->target       = Population_GetSubtile(scene->population, index);
    scene->visited      = index;
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// Some of the things that can be worn are magic
static HeroItem Game__MakeItem(SceneGame *scene, const ItemKind *kind, int quantity, int level, int more_luck) {
    HeroItem result = {.quantity = quantity};
    if (!ItemMagic_IsPossible(kind)) {
        return result;
    }
    const int   luck    = GamePanels_GetItemStat(scene->panels, ITEM_STAT_MAGIC_FIND) + more_luck;
    ItemQuality quality = Treasure_RollQuality(level, luck, &scene->random);
    if (quality == ITEM_QUALITY_NORMAL && ItemMagic_IsJewelry(kind)) {
        quality = ITEM_QUALITY_MAGIC;
    }
    ItemMagic_Enchant(GamePanels_GetMagic(scene->panels), kind, level, quality, &scene->random, &result);
    ItemMagic_AddSockets(kind, &scene->random, &result);
    ItemMagic_SetForm(GamePanels_GetMagic(scene->panels), kind, level, &scene->random, &result);
    return result;
}

// Drops what a treasure class gives. Returns the number of things.
static int Game__DropTreasure(SceneGame *scene, int area, const char *name, int level, int more_luck, double x,
                              double y) {
    TreasureDrop drops[TREASURE_DROPS_MAX];
    const int    count   = Treasure_Roll(scene->treasures, name, &scene->random, drops);
    int          dropped = 0;
    for (int i = 0; i < count; i++) {
        const ItemKind *kind = ItemTable_Pick(GamePanels_GetItemTable(scene->panels), drops[i].code, &scene->random);
        if (kind == NULL) {
            LOG_WARN("Unknown treasure '%s'", drops[i].code);
            continue;
        }
        const int      quantity = strcmp(kind->code, GOLD_CODE) == 0
                                      ? Treasure_RollGold(level, drops[i].multiplier, &scene->random) *
                                       (100 + GamePanels_GetItemStat(scene->panels, ITEM_STAT_GOLD_FIND)) / 100
                                      : kind->stack_size;
        const HeroItem item     = Game__MakeItem(scene, kind, quantity, level, more_luck);
        Game__DropIn(scene, area, kind, &item, x, y);
        dropped++;
    }
    return dropped;
}

// Drops the loot of a chest in front of the hero who has opened it
static void Game__EmptyChest(SceneGame *scene, int id, int index) {
    const Area         *area  = &scene->areas[id];
    const PathPoint     chest = Population_GetSubtile(area->population, index);
    const bool          here  = id == scene->area; // The hero may have gone on in the meantime
    const double        x     = here ? scene->walker.x : chest.x + 0.5;
    const double        y     = here ? scene->walker.y : chest.y + 0.5;
    const int           level = Population_GetLevel(area->population);
    char                name[CHEST_CLASS_MAX_LENGTH + 1];
    const ContainerKind container = Population_GetContainer(area->population, index);
    if (container == CONTAINER_STASH) {
        // Hiding places have the things of somebody who casts spells. Our own choice.
        int dropped = 0;
        snprintf(name, sizeof(name), "Act %d Cast A", LevelMap_GetAct(area->map));
        for (int i = 0; i < HIDDEN_ROLLS; i++) {
            dropped += Game__DropTreasure(scene, id, name, level, 0, x, y);
        }
        if (dropped == 0) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
        }
        return;
    }
    if (container == CONTAINER_RACK) {
        // Groups of weapons have the highest level of theirs in the name, always a multiple of three
        snprintf(name, sizeof(name), "weap%d", (SDL_clamp(level, 1, RACK_LEVEL) + 2) / 3 * 3);
        const ItemKind *kind = ItemTable_Pick(GamePanels_GetItemTable(scene->panels), name, &scene->random);
        if (kind != NULL) {
            const HeroItem item = Game__MakeItem(scene, kind, kind->stack_size, level, 0);
            Game__DropIn(scene, id, kind, &item, x, y);
        }
        return;
    }
    if (container == CONTAINER_BODY) {
        // Bodies still have the good things of a warrior, in addition to what is in chests. Our own choice, too.
        snprintf(name, sizeof(name), "Act %d H2H A", LevelMap_GetAct(area->map));
        for (int i = 0; i < BODY_ROLLS && Game__DropTreasure(scene, id, name, level, BODY_LUCK, x, y) == 0; i++) {
        }
    }
    if (!Chests_FindTreasure(scene->treasures, LevelMap_GetAct(area->map), level, name)) {
        LOG_WARN("There is no treasure for chests of level %d", level);
        return;
    }
    if (Game__DropTreasure(scene, id, name, level, 0, x, y) == 0 && container == CONTAINER_CHEST) {
        GamePanels_ShowMessage(scene->panels, "The chest is empty");
    }
}

static void Game__OpenChest(SceneGame *scene, int index) {
    if (current_network == NULL) {
        Population_OpenChest(scene->population, index);
        Game__EmptyChest(scene, scene->area, index);
        return;
    }
    Message content = Session_StartEvent(); // The host knows who was the first
    Message_WriteU16(&content, (uint32_t)index);
    Session_SendEvent(Network_GetSession(current_network), SESSION_EVENT_OPEN, scene->area, &content);
}

// Opens the stash or a chest or starts to talk as soon as the hero is close to it
static void Game__UseWaypoint(SceneGame *scene) {
    const int waypoint = Game__GetWaypoint(scene, scene->area);
    if (!GamePanels_KnowsWaypoint(scene->panels, waypoint)) {
        Population_LightWaypoint(scene->population, Population_FindWaypoint(scene->population));
        GameSound_Play(&scene->waypoint_sound);
    }
    GamePanels_OpenWaypoints(scene->panels, waypoint);
}

static void Game__TouchStone(SceneGame *scene, int index, int stone) {
    int  order[CAIRN_STONES];
    char sound[32];
    Conversation_GetCairnOrder(Game__GetSeed(), order);
    const int quest = GamePanels_GetQuest(scene->panels, QUEST_CAIN);
    if (quest != CAIN_QUEST_KEY || order[scene->stones] != stone) {
        char text[64];
        snprintf(text, sizeof(text), quest > CAIN_QUEST_KEY ? "Nothing happens" : "Nothing happens at the stone %s",
                 QuestPanel_GetStoneName(stone));
        GamePanels_ShowMessage(scene->panels, text);
        return;
    }
    scene->stones++;
    Population_Activate(scene->population, index);
    snprintf(sound, sizeof(sound), "ESOUND_CAIRN_STONE_%d", scene->stones);
    Dialog_PlayVoice(scene->dialog, sound);
    if (scene->stones < CAIRN_STONES) {
        Game__TellProgress(scene, PROGRESS_STONE, scene->stones);
        return;
    }
    Game__AdvanceCain(scene, CAIN_QUEST_OPENED);
    Game__TellProgress(scene, PROGRESS_CAIN, CAIN_QUEST_OPENED);
}

// Returns true if the hero left the area
static bool Game__UseThing(SceneGame *scene, int index) {
    int            number;
    const ThingUse use   = Population_GetUse(scene->population, index, &number);
    const int      quest = GamePanels_GetQuest(scene->panels, QUEST_CAIN);
    switch (use) {
    case THING_USE_TREE:
        if (quest <= CAIN_QUEST_GIVEN) {
            Game__AdvanceCain(scene, CAIN_QUEST_SCROLL);
            Game__TellProgress(scene, PROGRESS_CAIN, CAIN_QUEST_SCROLL);
            GamePanels_ShowMessage(scene->panels, "You found the Scroll of Inifuss. Akara may be able to read it");
        } else {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
        }
        return false;
    case THING_USE_STONE:
        Game__TouchStone(scene, index, number);
        return false;
    case THING_USE_GIBBET:
        if (quest < CAIN_QUEST_RESCUED) {
            Game__AdvanceCain(scene, CAIN_QUEST_RESCUED);
            Game__TellProgress(scene, PROGRESS_CAIN, CAIN_QUEST_RESCUED);
        }
        return false;
    case THING_USE_PORTAL: {
        const int other = number != 0 ? number : Game__GetHell(scene->area);
        if (other == NO_AREA || !Game__LoadArea(scene, other)) {
            GamePanels_ShowMessage(scene->panels, "The portal leads nowhere");
            return false;
        }
        const LevelMap   *map   = scene->areas[other].map;
        PathPoint         place = LevelMap_GetStart(map);
        const Population *there = scene->areas[other].population;
        for (int i = 0; i < (int)Population_GetCount(there); i++) { // Where the way back begins
            int back;
            if (Population_GetUse(there, i, &back) == THING_USE_PORTAL &&
                (back == scene->area || (back == 0 && Game__GetHell(other) == scene->area))) {
                place = Population_GetSubtile(there, i);
            }
        }
        GameSound_Play(&scene->travel_sound);
        const bool last = scene->area == LEVEL_ID_WORLDSTONE && other == LEVEL_ID_ACT_5_TOWN;
        Game__EnterArea(scene, other, Game__FindFreeSubtile(map, place));
        // Others would have to wait for the end of it
        if (last && current_network == NULL && FileManager_FileExists(VIDEO_LAST)) {
            InputManager_ResetMouseButtons(); // A click skips it, but not the one that led here
            VideoManager_PlayVideo(VIDEO_LAST);
        }
        if (other == LEVEL_ID_TRISTRAM) {
            Game__Comment(scene, "FIND_TRISTRAM");
        }
        return true;
    }
    case THING_USE_BOOK: {
        const SpokenLine line = {"A1Q5InitQuestTome", "ESOUND_NARRATOR_ACT1_Q5_TOME"};
        if (GamePanels_GetQuest(scene->panels, QUEST_TOWER) == QUEST_STAGE_UNKNOWN) {
            GamePanels_SetQuest(scene->panels, QUEST_TOWER, QUEST_STAGE_GIVEN);
        }
        scene->trader = NOBODY;
        Dialog_Open(scene->dialog, Population_GetName(scene->population, index), 1U << DIALOG_CHOICE_LEAVE);
        Dialog_Say(scene->dialog, &line);
        return false;
    }
    case THING_USE_MALUS:
        if (GamePanels_GetQuest(scene->panels, QUEST_TOOLS) >= QUEST_STAGE_DONE) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
            return false;
        }
        Game__FinishQuest(scene, QUEST_TOOLS);
        Game__TellProgress(scene, PROGRESS_QUEST, QUEST_TOOLS);
        return false;
    case THING_USE_PART:
    case THING_USE_ALTAR: {
        const int part = use == THING_USE_ALTAR ? (int)STAFF_QUEST_AMULET : number;
        if ((GamePanels_GetQuest(scene->panels, QUEST_STAFF) & part) != 0 &&
            (use == THING_USE_PART || GamePanels_GetQuest(scene->panels, QUEST_SUN) >= QUEST_STAGE_DONE)) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
            return false;
        }
        if (use == THING_USE_ALTAR) {
            Dialog_PlayVoice(scene->dialog, "ESOUND_OBJECT_TAINTEDSUNALTAR");
            Game__FinishQuest(scene, QUEST_SUN);
            Game__TellProgress(scene, PROGRESS_QUEST, QUEST_SUN);
        }
        Game__AddStaffParts(scene, part);
        Game__TellProgress(scene, PROGRESS_STAFF, part);
        return false;
    }
    case THING_USE_ORIFICE: {
        const int parts = GamePanels_GetQuest(scene->panels, QUEST_STAFF);
        if ((parts & STAFF_QUEST_PLACED) != 0) {
            return false;
        }
        if ((parts & STAFF_QUEST_WHOLE) != STAFF_QUEST_WHOLE) {
            GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE,
                              "Something belongs here. It has the form of a staff");
            return false;
        }
        Dialog_PlayVoice(scene->dialog, "ESOUND_OBJECT_DOOR_DURIEL");
        Game__AddStaffParts(scene, STAFF_QUEST_PLACED);
        Game__TellProgress(scene, PROGRESS_STAFF, STAFF_QUEST_PLACED);
        return false;
    }
    case THING_USE_TOME:
    case THING_USE_GIDBINN: {
        const QuestId other = use == THING_USE_TOME ? QUEST_TOME : QUEST_GIDBINN;
        if (GamePanels_GetQuest(scene->panels, other) >= QUEST_STAGE_DONE) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
            return false;
        }
        Game__FinishQuest(scene, other);
        Game__TellProgress(scene, PROGRESS_QUEST, other);
        return false;
    }
    case THING_USE_RELIC:
        if ((GamePanels_GetQuest(scene->panels, QUEST_KHALIM) & number) != 0) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
            return false;
        }
        Game__AddRelics(scene, number);
        Game__TellProgress(scene, PROGRESS_KHALIM, number);
        return false;
    case THING_USE_FORGE: {
        static const char *const gifts[] = {"gpv", "gpr", "gpb", "gpy", "gpg", "gpw", "skz"};
        if (GamePanels_GetQuest(scene->panels, QUEST_FORGE) >= QUEST_STAGE_DONE) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
            return false;
        }
        if (GamePanels_GetQuest(scene->panels, QUEST_GUARDIAN) < QUEST_STAGE_DONE &&
            GamePanels_GetQuest(scene->panels, QUEST_FORGE) < QUEST_STAGE_GIVEN) { // Cain gives one to those without
            GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "You have nothing to destroy here");
            return false;
        }
        if (!Game__AreBossesDead(&scene->areas[scene->area])) {
            GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "The smith of hell still has the hammer");
            return false;
        }
        for (int i = 0; i < FORGE_GIFTS; i++) { // Perfect gems and some runes, our own choice
            char rune[8];
            snprintf(rune, sizeof(rune), "r%02d", 1 + (int)Combat_Random(&scene->random, FORGE_RUNES));
            const char     *code = i % 2 == 0 ? gifts[Combat_Random(&scene->random, SDL_arraysize(gifts))] : rune;
            const ItemKind *kind = ItemTable_Find(GamePanels_GetItemTable(scene->panels), code);
            if (kind != NULL) {
                const HeroItem item = {.quantity = kind->stack_size};
                Game__Drop(scene, kind, &item, scene->walker.x, scene->walker.y);
            }
        }
        Dialog_PlayVoice(scene->dialog, "ESOUND_QUEST_HELLFORGE_SMASH");
        Game__FinishQuest(scene, QUEST_FORGE); // Only for this hero, everybody has a stone
        return false;
    }
    case THING_USE_PAD: {
        PathPoint other;
        if (LevelMap_FindPad(scene->map, Population_GetSubtile(scene->population, index), &other)) {
            GameSound_Play(&scene->travel_sound);
            Game__ForgetGoals(scene);
            Game__SetHeroPosition(scene, Game__FindFreeSubtile(scene->map, other));
            return true;
        }
        return false;
    }
    case THING_USE_LEG: {
        const ItemKind *kind = ItemTable_Find(GamePanels_GetItemTable(scene->panels), "leg");
        const HeroItem  leg  = {.quantity = 0};
        if (kind == NULL || scene->has_leg) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
            return false;
        }
        scene->has_leg = true;
        Game__Drop(scene, kind, &leg, scene->walker.x, scene->walker.y);
        return false;
    }
    case THING_USE_CAGE: {
        const int passage = PASSAGE_CAGE + number;
        if ((scene->passages & (1U << passage)) == 0) {
            GamePanels_ShowMessage(scene->panels, "The soldiers are free and run back to Harrogath");
            scene->rescuer   = true;
            scene->passages |= 1U << passage;
            Game__PlacePassage(scene, (Passage)passage);
            Game__TellProgress(scene, PROGRESS_PASSAGE, passage);
            Game__CheckCages(scene);
        }
        return false;
    }
    case THING_USE_ICE: {
        const int        stage = GamePanels_GetQuest(scene->panels, QUEST_ICE);
        const SpokenLine line  = {"A5Q3FoundAnyaAnya", "ESOUND_ANYA_ACT5_Q3_FOUND"};
        if (stage >= ICE_QUEST_FREE) {
            GamePanels_ShowMessage(scene->panels, "There is nothing left");
        } else if (stage == ICE_QUEST_POTION) {
            Game__FreeAnya(scene);
            Game__TellProgress(scene, PROGRESS_ICE, 0);
        } else {
            GamePanels_SetQuest(scene->panels, QUEST_ICE, ICE_QUEST_FOUND);
            scene->trader = NOBODY;
            Dialog_Open(scene->dialog, "Anya", 1U << DIALOG_CHOICE_LEAVE);
            Dialog_Say(scene->dialog, &line);
        }
        return false;
    }
    case THING_USE_ALTAR_OF_HEAVENS:
        if (GamePanels_GetQuest(scene->panels, QUEST_ANCIENTS) >= QUEST_STAGE_DONE) {
            GamePanels_ShowMessage(scene->panels, "The Ancients know that you are worthy");
        } else if ((scene->passages & (1U << PASSAGE_ALTAR)) == 0) {
            scene->passages |= 1U << PASSAGE_ALTAR;
            Game__PlacePassage(scene, PASSAGE_ALTAR);
            Game__TellProgress(scene, PROGRESS_PASSAGE, PASSAGE_ALTAR);
            GamePanels_ShowMessage(scene->panels, "The Ancients come to life. Defeat all three of them");
            Dialog_PlayVoice(scene->dialog, "ESOUND_ANCIENT_ACT5_INTRO");
        }
        return false;
    case THING_USE_SEAL: {
        static const int guards[SEAL_COUNT] = {0, 0, 1, 2, 2};
        const Area      *area               = &scene->areas[scene->area];
        const int        lord               = area->lords[guards[number]];
        const int        passage            = PASSAGE_SEAL + number;
        if ((scene->passages & (1U << passage)) != 0) {
            return false;
        }
        if (lord != NOBODY && Monsters_IsAlive(area->monsters, lord)) {
            GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "The seal does not open while its guard is alive");
            return false;
        }
        Dialog_PlayVoice(scene->dialog, "ESOUND_OBJECT_DIABLOSEAL");
        scene->passages |= 1U << passage;
        Game__PlacePassage(scene, (Passage)passage);
        Game__TellProgress(scene, PROGRESS_PASSAGE, passage);
        return false;
    }
    case THING_USE_ORB: {
        const int parts = GamePanels_GetQuest(scene->panels, QUEST_KHALIM);
        if ((parts & KHALIM_QUEST_SMASHED) != 0) {
            return false;
        }
        if ((parts & KHALIM_QUEST_WHOLE) != KHALIM_QUEST_WHOLE) {
            GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "Only Khalim's Will can break the orb");
            return false;
        }
        Game__AddRelics(scene, KHALIM_QUEST_SMASHED);
        Game__TellProgress(scene, PROGRESS_KHALIM, KHALIM_QUEST_SMASHED);
        return false;
    }
    case THING_USE_JOURNAL: {
        const SpokenLine line = {"A2Q4SuccessfulNarrator", "ESOUND_NARRATOR_ACT2_Q4_JOURNAL"};
        scene->trader         = NOBODY;
        Dialog_Open(scene->dialog, Population_GetName(scene->population, index), 1U << DIALOG_CHOICE_LEAVE);
        Dialog_Say(scene->dialog, &line);
        Game__FinishQuest(scene, QUEST_ARCANE);
        Game__TellProgress(scene, PROGRESS_QUEST, QUEST_ARCANE);
        return false;
    }
    default:
        return false;
    }
}

static void Game__UpdateVisit(SceneGame *scene) {
    if (scene->trader != NOBODY) {
        if (GamePanels_IsTrading(scene->panels) || Dialog_IsOpen(scene->dialog)) {
            Population_Hold(scene->population, scene->trader, scene->walker.x, scene->walker.y);
        } else {
            scene->trader = NOBODY;
        }
    }
    if (scene->visited != NOBODY && Population_GetName(scene->population, scene->visited) == NULL) {
        scene->visited = NOBODY; // Somebody left, or another hero was faster
    }
    if (scene->visited == NOBODY) {
        return;
    }
    const Person person = Game__GetPerson(scene, scene->visited);
    if (person != NO_PERSON) {
        Population_Hold(scene->population, scene->visited, scene->walker.x, scene->walker.y); // Wait for the hero
    }
    const PathPoint stash    = Population_GetSubtile(scene->population, scene->visited);
    const double    x        = stash.x + 0.5 - scene->walker.x;
    const double    y        = stash.y + 0.5 - scene->walker.y;
    const double    range    = Game__GetUse(scene, scene->visited) == THING_USE_NONE ? STASH_RANGE : THING_RANGE;
    const bool      in_range = (x * x) + (y * y) <= range * range;
    if (in_range) {
        Walker_Stop(&scene->walker);
        Character_LookAt(scene->hero, x, y);
        if (person != NO_PERSON) {
            const SpokenLine greeting = Conversation_GetGreeting(person);
            GamePanels_Close(scene->panels);
            Game__OpenDialog(scene, scene->visited);
            Dialog_PlayVoice(scene->dialog, greeting.sound);
        } else if (Population_IsChest(scene->population, scene->visited)) {
            Game__OpenChest(scene, scene->visited);
        } else if (scene->visited == Population_FindWaypoint(scene->population)) {
            Game__UseWaypoint(scene);
        } else if (Game__GetUse(scene, scene->visited) != THING_USE_NONE) {
            if (Game__UseThing(scene, scene->visited)) {
                return; // The hero is somewhere else now
            }
        } else {
            GamePanels_OpenStash(scene->panels);
        }
    }
    if (in_range || scene->walker.path == NULL) {
        scene->visited = NOBODY;
        scene->target  = (PathPoint){-1, -1}; // The hero did not get there, so allow the same target again
    }
}

static void Game__GoToLoot(SceneGame *scene, int index) {
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    scene->wanted       = index;
    scene->target       = Loot_GetCell(scene->loot, index);
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// The hero lifts it up, finds out that there is no room and lets it fall again
static void Game__DropAgain(SceneGame *scene, const ItemKind *kind, const HeroItem *item, PathPoint cell) {
    const char *hero = HeroClass_GetName(current_hero.hero_class);
    const bool  last = Combat_Random(&scene->random, 2) != 0; // Which of the two lines
    char        sound[64];
    Game__Drop(scene, kind, item, cell.x + 0.5, cell.y + 0.5);
    if (current_hero.hero_class == HERO_CLASS_ASSASSIN) {
        snprintf(sound, sizeof(sound), "ESOUND_ASSASSIN_CANT_CARRY%s", last ? "2" : "");
    } else {
        snprintf(sound, sizeof(sound), "ESOUND_%s_CANTCARRY_%d", hero, last ? 2 : 1);
    }
    for (char *ch = sound; *ch != '\0'; ch++) {
        *ch = (char)toupper((unsigned char)*ch);
    }
    Dialog_PlayVoice(scene->dialog, sound);
    GamePanels_ShowMessage(scene->panels, last ? "I'm overburdened" : "I can't carry any more");
}

// Puts something that was on the ground to the things of the hero. What does not fit falls down again.
static void Game__Receive(SceneGame *scene, const ItemKind *kind, const HeroItem *found, PathPoint cell) {
    HeroItem item = *found;
    if (strcmp(kind->code, GOLD_CODE) == 0) {
        item.quantity -= GamePanels_AddGold(scene->panels, item.quantity);
        if (item.quantity > 0) {
            Game__Drop(scene, kind, &item, cell.x + 0.5, cell.y + 0.5);
        }
    } else if (!GamePanels_TakeLoot(scene->panels, kind, &item)) {
        Game__DropAgain(scene, kind, &item, cell);
    }
}

static void Game__TakeLoot(SceneGame *scene, int index) {
    const ItemKind *kind     = Loot_GetKind(scene->loot, index);
    const HeroItem  item     = *Loot_GetItem(scene->loot, index);
    const int       quantity = item.quantity;
    if (current_network != NULL) {
        Message content = Session_StartEvent();
        Message_WriteU32(&content, Loot_GetId(scene->loot, index));
        Session_SendEvent(Network_GetSession(current_network), SESSION_EVENT_TAKE, scene->area, &content);
        scene->asked = true;
        return;
    }
    if (strcmp(kind->code, GOLD_CODE) == 0) {
        const int left = quantity - GamePanels_AddGold(scene->panels, quantity);
        if (left > 0) {
            Loot_SetQuantity(scene->loot, index, left);
            return;
        }
    } else if (!GamePanels_TakeLoot(scene->panels, kind, &item)) {
        const PathPoint cell = Loot_GetCell(scene->loot, index);
        Loot_Remove(scene->loot, index);
        Game__DropAgain(scene, kind, &item, cell);
        scene->found = NO_LOOT;
        return;
    }
    Loot_Remove(scene->loot, index);
    scene->found = NO_LOOT;
}

// Picks something up as soon as the hero is close to it
static void Game__UpdateWanted(SceneGame *scene) {
    if (scene->wanted == NO_LOOT || scene->busy) {
        return;
    }
    const PathPoint cell     = Loot_GetCell(scene->loot, scene->wanted);
    const double    x        = cell.x + 0.5 - scene->walker.x;
    const double    y        = cell.y + 0.5 - scene->walker.y;
    const PathGrid  grid     = LevelMap_GetCollision(scene->map);
    const bool      in_range = hypot(x, y) <= LOOT_RANGE && Walker_IsWayFree(&scene->walker, &grid, cell);
    if (in_range) {
        Walker_Stop(&scene->walker);
        Game__TakeLoot(scene, scene->wanted);
    }
    if (in_range || scene->walker.path == NULL) {
        scene->wanted = NO_LOOT;
        scene->target = (PathPoint){-1, -1};
    }
}

static bool Game__LoadPortalImage(SceneGame *scene) {
    if (scene->portal_image == NULL) {
        scene->portal_image = Character_CreateObject(PORTAL_TOKEN, PORTAL_MODE, 0, PORTAL_SPEED, PALETTE_ACT_1);
    }
    return scene->portal_image != NULL;
}

// Connects the place of the hero with the town. An older portal disappears.
static void Game__OpenPortal(SceneGame *scene) {
    if (!Game__LoadPortalImage(scene)) {
        LOG_ERROR("The portal has no images");
        GamePanels_ShowMessage(scene->panels, "The portal could not be opened");
        return;
    }
    GameSound_Play(&scene->portal_sound);
    const int home = Game__GetTownOf(scene, scene->area);
    if (!Game__LoadArea(scene, home)) {
        return;
    }
    Portal         *portal         = &scene->portals[scene->slot];
    const PathPoint hero           = {(int)floor(scene->walker.x), (int)floor(scene->walker.y)};
    const LevelMap *town           = scene->areas[home].map;
    PathPoint       start          = Game__FindFreeSubtile(town, LevelMap_GetStart(town));
    start.x                       += ((scene->slot + 1) / 2) * (scene->slot % 2 == 0 ? PORTAL_SPACE : -PORTAL_SPACE);
    start                          = Game__FindFreeSubtile(town, start); // Not inside of the portal of somebody else
    portal->cells[PORTAL_IN_TOWN]  = Game__FindPortalPlace(town, start);
    portal->areas[PORTAL_IN_TOWN]  = home;
    portal->areas[PORTAL_OUTSIDE]  = scene->area;
    portal->cells[PORTAL_OUTSIDE]  = Game__FindPortalPlace(scene->map, hero);
    portal->open                   = true;
    scene->wanted_portal           = NO_PORTAL;
    scene->portal_time             = PORTAL_INTERVAL; // The others learn about it at once
}

static void Game__GoToPortal(SceneGame *scene, int end) {
    const PathGrid grid  = LevelMap_GetCollision(scene->map);
    scene->wanted_portal = end;
    scene->target        = Game__GetPortalCell(scene, end);
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// Goes through the portal as soon as the hero is close to it. The way back of the one who made it closes it.
static void Game__UpdatePortal(SceneGame *scene, uint64_t delta) {
    if (GamePanels_TakePortal(scene->panels)) {
        Game__OpenPortal(scene);
    }
    if (scene->portal_image != NULL) {
        Character_Update(scene->portal_image, delta);
    }
    if (scene->wanted_portal == NO_PORTAL || scene->busy) {
        return;
    }
    if (!Game__IsPortalHere(scene, scene->wanted_portal)) { // Somebody has closed it
        scene->wanted_portal = NO_PORTAL;
        return;
    }
    const int       player = scene->wanted_portal / PORTAL_END_COUNT;
    const int       end    = scene->wanted_portal % PORTAL_END_COUNT;
    const PathPoint cell   = Game__GetPortalCell(scene, scene->wanted_portal);
    if (hypot(cell.x + 0.5 - scene->walker.x, cell.y + 0.5 - scene->walker.y) <= PORTAL_RANGE) {
        const int other      = end == PORTAL_IN_TOWN ? PORTAL_OUTSIDE : PORTAL_IN_TOWN;
        const int area       = scene->portals[player].areas[other];
        scene->wanted_portal = NO_PORTAL;
        if (!Game__LoadArea(scene, area)) {
            GamePanels_ShowMessage(scene->panels, "The level could not be loaded");
            return;
        }
        GameSound_Play(&scene->travel_sound);
        Game__EnterArea(scene, area,
                        Game__FindFreeSubtile(scene->areas[area].map, scene->portals[player].cells[other]));
        if (player == scene->slot && end == PORTAL_IN_TOWN) {
            scene->portals[player].open = false;
            scene->portal_time          = PORTAL_INTERVAL;
        }
    } else if (scene->walker.path == NULL) {
        scene->wanted_portal = NO_PORTAL;
        scene->target        = (PathPoint){-1, -1};
    }
}

static void Game__GoToWarp(SceneGame *scene, int warp) {
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    scene->wanted_warp  = warp;
    scene->target       = LevelMap_GetWarp(scene->map, warp);
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// Enters or leaves the cave as soon as the hero is close to its entrance
static void Game__UpdateWarp(SceneGame *scene) {
    if (scene->wanted_warp == NO_WARP || scene->busy) {
        return;
    }
    const int       wanted   = scene->wanted_warp;
    const PathPoint warp     = LevelMap_GetWarp(scene->map, wanted);
    const double    distance = hypot(warp.x + 0.5 - scene->walker.x, warp.y + 0.5 - scene->walker.y);
    if (distance > WARP_RANGE && scene->walker.path != NULL) {
        return;
    }
    scene->wanted_warp = NO_WARP;
    scene->target      = (PathPoint){-1, -1};
    if (distance > WARP_LIMIT) {
        return;
    }
    const int other = LevelMap_GetWarpLevel(scene->map, wanted);
    if (other == LEVEL_ID_HAREM && scene->area == LEVEL_ID_ACT_2_TOWN &&
        GamePanels_GetQuest(scene->panels, QUEST_ARCANE) == QUEST_STAGE_UNKNOWN) {
        GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE,
                          "The guards do not let you into the palace. Talk to Drognan first");
        return;
    }
    if (other == LEVEL_ID_DURANCE && scene->area == LEVEL_ID_TRAVINCAL &&
        !Game__IsPassageOpen(scene, PASSAGE_DURANCE)) {
        GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "The power of an orb closes the stairs");
        return;
    }
    if (other == LEVEL_ID_KEEP && scene->area == LEVEL_ID_SUMMIT && !Game__IsPassageOpen(scene, PASSAGE_KEEP)) {
        GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "The Ancients do not let you pass. Touch their altar");
        return;
    }
    if (other == NO_AREA || !Game__LoadArea(scene, other)) {
        GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "The way is blocked");
        return;
    }
    // Come out where the way back begins
    const LevelMap *map  = scene->areas[other].map;
    const int       way  = World_FindWayBack(scene->world, scene->area, LevelMap_GetWarpWay(scene->map, wanted));
    const int       same = LevelMap_FindWarpOfWay(map, way); // Several stairs may lead to the same level
    const int       back = same == NO_WARP ? LevelMap_FindWarp(map, scene->area) : same;
    Game__EnterArea(scene, other,
                    Game__FindArrival(map, back == NO_WARP ? LevelMap_GetStart(map) : LevelMap_GetWarp(map, back)));
}

// Takes the hero to the waypoint that was chosen in the list
static void Game__UpdateWaypoint(SceneGame *scene) {
    if (scene->walker.path != NULL && scene->visited == NOBODY) {
        GamePanels_CloseWaypoints(scene->panels); // The hero walks away
    }
    const int waypoint = GamePanels_TakeWaypoint(scene->panels);
    if (waypoint == NO_WAYPOINT) {
        return;
    }
    const LevelInfo *info = World_FindWaypoint(scene->world, waypoint);
    const int        id   = info == NULL ? NO_AREA : Game__GetAreaOf(info->id);
    const int        place =
        id != NO_AREA && Game__LoadArea(scene, id) ? Population_FindWaypoint(scene->areas[id].population) : NOBODY;
    if (place == NOBODY) {
        GamePanels_ShowMessage(scene->panels, "The level could not be loaded");
        return;
    }
    const PathPoint cell = Population_GetSubtile(scene->areas[id].population, place);
    Population_LightWaypoint(scene->areas[id].population, place);
    GameSound_Play(&scene->travel_sound);
    Game__EnterArea(scene, id, Game__FindFreeSubtile(scene->areas[id].map, cell));
}

// Leads the hero to the next wilderness when the edge of the map is reached
static void Game__UpdatePass(SceneGame *scene) {
    const int  pass    = LevelMap_GetPassAt(scene->map, scene->walker.x, scene->walker.y);
    const bool entered = pass != NO_PASS && !scene->in_pass;
    scene->in_pass     = pass != NO_PASS;
    if (!entered) {
        return;
    }
    const int other = Regions_Find(scene->area)->passes[pass];
    if (other == NO_AREA) {
        return;
    }
    if (!Game__LoadArea(scene, other)) {
        GamePanels_ShowMessage(scene->panels, "The level could not be loaded");
        return;
    }
    PathPoint start;
    if (LevelMap_GetNeighbor(scene->map, pass, &start) != NULL) {
        return; // The way goes on there
    }
    const LevelMap *map     = scene->areas[other].map;
    const int       arrival = SDL_max(Regions_FindPass(other, scene->area), 0);
    Game__EnterArea(scene, other, Game__FindFreeSubtile(map, LevelMap_GetArrival(map, arrival)));
}

// What lies behind the edges has to be there before anybody can see it. One after the other, because each takes a
// moment.
static void Game__LoadNeighbors(SceneGame *scene, uint64_t step) {
    scene->neighbor_time += step;
    if (scene->neighbor_time < NEIGHBOR_INTERVAL || LevelMap_IsCave(scene->map)) {
        return;
    }
    scene->neighbor_time = 0;
    for (int i = 0; i < LevelMap_GetPassCount(scene->map); i++) {
        const int other = Regions_Find(scene->area)->passes[i];
        if (other != NO_AREA && scene->areas[other].map == NULL) {
            Game__LoadArea(scene, other);
            return;
        }
    }
}

// Whether somebody could see what is behind a pass
static const Area *Game__GetSeenNeighbor(const SceneGame *scene, int pass, PathPoint *place) {
    const LevelMap *map =
        pass < LevelMap_GetPassCount(scene->map) ? LevelMap_GetNeighbor(scene->map, pass, place) : NULL;
    const bool near =
        map != NULL && LevelMap_GetPassDistance(scene->map, pass, scene->walker.x, scene->walker.y) < NEIGHBOR_SIGHT;
    return near ? &scene->areas[Regions_Find(scene->area)->passes[pass]] : NULL;
}

// Goes on with the map behind the edge at the same place, while the hero runs
static void Game__UpdateCrossing(SceneGame *scene) {
    const int pass =
        scene->busy || scene->dashing ? NO_PASS : LevelMap_GetCrossing(scene->map, scene->walker.x, scene->walker.y);
    if (pass == NO_PASS) {
        return;
    }
    PathPoint place;
    LevelMap_GetNeighbor(scene->map, pass, &place);
    Monsters       *old       = scene->monsters;
    const double    x         = scene->walker.x - place.x;
    const double    y         = scene->walker.y - place.y;
    const PathPoint target    = {scene->target.x - place.x, scene->target.y - place.y};
    const bool      walks     = scene->walker.path != NULL;
    const bool      following = scene->following;
    Walker_Stop(&scene->walker);
    Game__UseArea(scene, Regions_Find(scene->area)->passes[pass]);
    scene->walker.x  = x;
    scene->walker.y  = y;
    scene->target    = (PathPoint){-1, -1};
    scene->following = following;
    if (walks) {
        const PathGrid grid = LevelMap_GetCollision(scene->map);
        Walker_GoTo(&scene->walker, &grid, target);
        scene->target = target;
    }
    Monsters_ShiftAllies(old, scene->monsters, (PathPoint){(int)floor(x), (int)floor(y)}, place.x, place.y);
    Game__RecallWaypoint(scene);
    Game__UpdateLevel(scene);
}

// Loads other images after the equipment was changed
static void Game__UpdateLook(SceneGame *scene) {
    static const char *const shapes[] = {[HERO_SHAPE_WOLF] = "40", [HERO_SHAPE_BEAR] = "TG"};
    const HeroLook           look     = GamePanels_GetLook(scene->panels);
    const HeroShape          shape    = Skills_GetShape(GamePanels_GetSkills(scene->panels));
    if (memcmp(&look, &scene->look, sizeof(look)) == 0 && shape == scene->shape) {
        return;
    }
    scene->look     = look;
    scene->shape    = shape;
    Character *hero = NULL;
    if (shape == HERO_SHAPE_HUMAN) {
        hero = Character_CreateHero(current_hero.hero_class, &look, PALETTE_ACT_1);
    } else {
        const HeroLook fur = Character_PickLook(shapes[shape], CHARACTER_NO_WEAPON, 0);
        hero               = Character_CreateMonster(shapes[shape], &fur, PALETTE_ACT_1);
    }
    if (hero != NULL) {
        Character_CopyState(hero, scene->hero);
        Character_Destroy(&scene->hero);
        scene->hero = hero;
    }
}

static void Game__OnKill(void *context, int monster) {
    SceneGame *scene = context;
    double     x;
    double     y;
    Monsters_GetPosition(scene->monsters, monster, &x, &y);
    // One computer lets the treasure fall, and everybody who is close gets the experience
    const bool drops = !Monsters_IsRemote(scene->monsters) && !Monsters_WasRaised(scene->monsters, monster);
    if (drops) {
        Game__DropTreasure(scene, scene->area, Monsters_GetTreasure(scene->monsters, monster),
                           Monsters_GetLevel(scene->monsters, monster), 0, x, y);
    }
    if (current_network != NULL && (scene->dead || hypot(x - scene->walker.x, y - scene->walker.y) > SHARE_DISTANCE)) {
        Game__CountDenKill(scene);
        return;
    }
    if (Monsters_WasRaised(scene->monsters, monster)) {
        Game__CountDenKill(scene);
        return;
    }
    GamePanels_AddExperience(scene->panels, Monsters_GetExperience(scene->monsters, monster),
                             Monsters_GetLevel(scene->monsters, monster));
    if (GamePanels_TeachHireling(scene->panels, Monsters_GetExperience(scene->monsters, monster),
                                 Monsters_GetLevel(scene->monsters, monster))) {
        scene->promoted = true; // Not now, the monsters are being updated
    }
    Game__CountDenKill(scene); // Last, its message is more important
}

// While Shift is held the hero attacks towards the mouse instead of walking
static void Game__UpdateStanding(SceneGame *scene, bool mouse_down) {
    const bool shift = InputManager_IsKeyPressed(SDL_SCANCODE_LSHIFT) || InputManager_IsKeyPressed(SDL_SCANCODE_RSHIFT);
    if (!mouse_down) {
        scene->standing = false;
    } else if (shift && !scene->busy && (scene->following || scene->victim != NOBODY)) {
        Walker_Stop(&scene->walker);
        scene->target    = (PathPoint){-1, -1};
        scene->following = false;
        scene->victim    = NOBODY;
        scene->standing  = true;
    } else if (!shift && scene->standing) {
        scene->standing  = false;
        scene->following = true;
    }
}

static void Game__UpdateMouse(SceneGame *scene) {
    const bool shift = InputManager_IsKeyPressed(SDL_SCANCODE_LSHIFT) || InputManager_IsKeyPressed(SDL_SCANCODE_RSHIFT);
    bool       mouse_down;
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);
    if (Dialog_IsOpen(scene->dialog)) {
        scene->mouse_was_down = mouse_down;
        scene->following      = false;
        scene->standing       = false;
        return;
    }
    if (mouse_down && !scene->mouse_was_down && !GamePanels_IsMouseOver(scene->panels)) {
        Game__UpdateHovered(scene);
        HeroItem        item;
        const ItemKind *dropped = GamePanels_TakeHeld(scene->panels, &item);
        if (dropped == NULL && GamePanels_IsHolding(scene->panels)) { // Nobody throws the cube away
            scene->mouse_was_down = mouse_down;
            return;
        }
        Game__ForgetGoals(scene);
        scene->skill  = GamePanels_GetChosenSkill(scene->panels, false);
        scene->victim = dropped == NULL && !shift ? scene->foe : NOBODY;
        if (dropped != NULL) {
            Game__Drop(scene, dropped, &item, scene->walker.x, scene->walker.y);
        } else if (shift) {
            Walker_Stop(&scene->walker);
            scene->target   = (PathPoint){-1, -1};
            scene->standing = true;
            scene->swing    = true;
        } else if (scene->victim != NOBODY) {
            scene->victim_cell = (PathPoint){-1, -1};
            scene->target      = (PathPoint){-1, -1};
        } else if (scene->found != NO_LOOT) {
            Game__GoToLoot(scene, scene->found);
        } else if (scene->found_portal != NO_PORTAL) {
            Game__GoToPortal(scene, scene->found_portal);
        } else if (scene->found_warp != NO_WARP) {
            Game__GoToWarp(scene, scene->found_warp);
        } else if (scene->hovered != NOBODY && (Population_IsStash(scene->population, scene->hovered) ||
                                                scene->hovered == Population_FindWaypoint(scene->population) ||
                                                Game__GetUse(scene, scene->hovered) != THING_USE_NONE ||
                                                Population_IsChest(scene->population, scene->hovered) ||
                                                Game__GetPerson(scene, scene->hovered) != NO_PERSON)) {
            Game__Visit(scene, scene->hovered);
        } else {
            scene->following = true;
        }
    }
    scene->mouse_was_down  = mouse_down;
    scene->following      &= mouse_down;
    Game__UpdateStanding(scene, mouse_down);
    if (scene->following) {
        Game__WalkToMouse(scene);
    }
}

// The skill needs somebody next to the hero
static bool Game__IsBlow(const SceneGame *scene) {
    return scene->skill == NO_SKILL
               ? GamePanels_GetShot(scene->panels) <= SHOT_EMPTY
               : GamePanels_GetSkills(scene->panels)->infos[scene->skill].kind == SKILL_KIND_STRIKE;
}

// The right mouse button uses its skill towards the mouse. For a blow the hero goes to the monster below it.
static void Game__UpdateRightMouse(SceneGame *scene) {
    const int skill = GamePanels_GetChosenSkill(scene->panels, true);
    bool      down;
    InputManager_GetMouseButtons(NULL, NULL, &down);
    const bool hit         = down && !scene->right_was_down;
    scene->right_was_down  = down;
    scene->casting        &= down;
    if (!hit || Dialog_IsOpen(scene->dialog) || GamePanels_IsMouseOver(scene->panels) ||
        (skill != NO_SKILL && GamePanels_GetSkills(scene->panels)->infos[skill].kind == SKILL_KIND_AURA)) {
        return;
    }
    Game__UpdateHovered(scene);
    Game__ForgetGoals(scene);
    scene->following   = false;
    scene->standing    = false;
    scene->target      = (PathPoint){-1, -1};
    scene->victim_cell = (PathPoint){-1, -1};
    scene->skill       = skill;
    scene->casting     = true;
    if (scene->foe != NOBODY && Game__IsBlow(scene)) {
        scene->victim = scene->foe;
    } else {
        scene->swing = true;
    }
}

// Buttons do not point at anything. They fight the closest monster, or go where the finger was pulled to.
static void Game__AimButton(SceneGame *scene) {
    const Skills *skills = GamePanels_GetSkills(scene->panels);
    const Circle  sight  = {scene->walker.x, scene->walker.y, AIM_RANGE};
    int           pull_x;
    int           pull_y;
    scene->aim_foe = NOBODY;
    if (TouchManager_GetPull(scene->button, &pull_x, &pull_y)) {
        double world_x;
        double world_y;
        LevelMap_SubtileToWorld(scene->walker.x, scene->walker.y, &world_x, &world_y);
        LevelMap_WorldToSubtile((int)world_x + (pull_x * AIM_SCALE), (int)world_y + (pull_y * AIM_SCALE), &scene->aim_x,
                                &scene->aim_y);
        return;
    }
    const SkillKind kind = scene->skill == NO_SKILL ? SKILL_KIND_STRIKE : skills->infos[scene->skill].kind;
    const int       corpse =
        kind == SKILL_KIND_CORPSE || kind == SKILL_KIND_SUMMON ? Monsters_FindCorpse(scene->monsters, sight) : NOBODY;
    if (corpse != NOBODY) {
        Monsters_GetPosition(scene->monsters, corpse, &scene->aim_x, &scene->aim_y);
        return;
    }
    scene->aim_foe = Monsters_FindNear(scene->monsters, sight.x, sight.y, sight.radius);
    if (scene->aim_foe != NOBODY) {
        Monsters_GetPosition(scene->monsters, scene->aim_foe, &scene->aim_x, &scene->aim_y);
    } else {
        scene->aim_x = scene->walker.x + (scene->face_x * AIM_AHEAD);
        scene->aim_y = scene->walker.y + (scene->face_y * AIM_AHEAD);
    }
}

static void Game__StartButton(SceneGame *scene, TouchButton button) {
    int skill = GamePanels_GetChosenSkill(scene->panels, false);
    if (button != TOUCH_BUTTON_ATTACK) {
        const int slot = (int)button - TOUCH_BUTTON_SKILL_1;
        skill          = GamePanels_GetSlotSkill(scene->panels, slot);
        if (skill == NO_SKILL) {
            GamePanels_ChooseSlot(scene->panels, slot);
            return;
        }
        if (GamePanels_GetSkills(scene->panels)->infos[skill].kind == SKILL_KIND_AURA) {
            GamePanels_StartAura(scene->panels, skill);
            return;
        }
    }
    scene->resume |= scene->following;
    scene->button  = button;
    scene->skill   = skill;
    Walker_Stop(&scene->walker);
    Game__ForgetGoals(scene);
    Game__AimButton(scene);
    scene->foe         = scene->aim_foe;
    scene->following   = false;
    scene->standing    = false;
    scene->target      = (PathPoint){-1, -1};
    scene->victim_cell = (PathPoint){-1, -1};
    scene->casting     = true;
    scene->victim      = button == TOUCH_BUTTON_ATTACK || Game__IsBlow(scene) ? scene->aim_foe : NOBODY;
    scene->swing       = scene->victim == NOBODY;
}

// Returns whether a button fights now. The mouse has to wait then.
static bool Game__UpdateButtons(SceneGame *scene) {
    if (!TouchManager_IsActive()) {
        return false;
    }
    if (TouchManager_TakePress(TOUCH_BUTTON_POTION)) {
        GamePanels_DrinkHealth(scene->panels);
    }
    bool started = false;
    for (TouchButton i = TOUCH_BUTTON_ATTACK; i <= TOUCH_BUTTON_SKILL_3; i++) {
        if (TouchManager_TakePress(i) && !Dialog_IsOpen(scene->dialog) && !scene->dashing) {
            Game__StartButton(scene, i);
            started = scene->button == i;
        }
    }
    if (scene->button == TOUCH_BUTTON_COUNT) {
        return false;
    }
    bool down;
    bool right;
    InputManager_GetMouseButtons(&down, NULL, &right);
    scene->mouse_was_down  = down;
    scene->right_was_down  = right;
    scene->resume         &= down;
    if (started) {
        return true;
    }
    if (TouchManager_IsHeld(scene->button)) {
        if (!scene->busy) {
            Game__AimButton(scene);
            const bool blow = scene->button == TOUCH_BUTTON_ATTACK || Game__IsBlow(scene);
            if (blow && scene->victim == NOBODY && !scene->swing) {
                scene->victim      = scene->aim_foe;
                scene->victim_cell = (PathPoint){-1, -1};
            }
            // Without anybody to fight one blow is enough, arrows are not free
            int x;
            int y;
            scene->casting = !blow || scene->victim != NOBODY || TouchManager_GetPull(scene->button, &x, &y);
        }
    } else {
        scene->casting = false;
        // A short touch still finishes what it has started. Those who go on walking do not turn around for it.
        if (!scene->busy && !scene->swing && !scene->dashing &&
            (scene->victim == NOBODY || scene->resume || scene->walker.path == NULL)) {
            scene->button     = TOUCH_BUTTON_COUNT;
            scene->victim     = NOBODY;
            scene->following |= scene->resume;
            scene->resume     = false;
        }
    }
    return scene->button != TOUCH_BUTTON_COUNT;
}

static void Game__PlayHero(SceneGame *scene, CharacterMode mode) {
    Walker_Stop(&scene->walker);
    scene->target      = (PathPoint){-1, -1};
    scene->victim_cell = (PathPoint){-1, -1};
    scene->busy        = true;
    Character_Play(scene->hero, mode);
}

// Returns the direction from the hero to the chosen monster, to the one below the mouse or to the mouse itself
static void Game__GetAim(const SceneGame *scene, double *x, double *y) {
    const int monster = scene->victim != NOBODY ? scene->victim : scene->foe;
    if (monster != NOBODY) {
        Monsters_GetPosition(scene->monsters, monster, x, y);
    } else {
        Game__GetMouseSubtile(scene, x, y);
    }
    *x -= scene->walker.x;
    *y -= scene->walker.y;
}

static bool Game__IsKickSkill(int id) {
    return id == SKILL_DRAGON_TALON || id == SKILL_DRAGON_TAIL || id == SKILL_DRAGON_FLIGHT;
}

static CharacterMode Game__GetAttackMode(const SceneGame *scene, const SkillInfo *info) {
    CharacterMode result = CHARACTER_MODE_ATTACK;
    if (info != NULL && Game__IsKickSkill(info->id)) {
        result = CHARACTER_MODE_KICK;
    } else if (info != NULL && info->kind == SKILL_KIND_MOVE && info->id != SKILL_TELEPORT) {
        result = CHARACTER_MODE_ATTACK;
    } else if (info != NULL && info->kind == SKILL_KIND_THROW) {
        result = CHARACTER_MODE_THROW;
    } else if (info != NULL && info->kind != SKILL_KIND_STRIKE && info->kind != SKILL_KIND_SHOT) {
        result = CHARACTER_MODE_CAST;
    }
    return Character_HasMode(scene->hero, result) ? result : CHARACTER_MODE_ATTACK;
}

// Plays one of the variants of a sound
static void Game__PlayNoise(const SceneGame *scene, const char *handle) {
    GameSound variants[MAX_NOISES];
    const int count = GameSound_FindAll(scene->sounds, handle, variants, MAX_NOISES);
    if (count > 0) {
        GameSound_Play(&variants[rand() % count]);
    }
}

// The hero cannot do something and says why
static void Game__Complain(SceneGame *scene, Complaint complaint) {
    static const char *const reasons[] = {[COMPLAINT_MANA]       = "NEEDMANA",
                                          [COMPLAINT_CARRY]      = "CANTCARRY",
                                          [COMPLAINT_USE]        = "CANTUSEYET",
                                          [COMPLAINT_TOWN]       = "NOT_IN_TOWN",
                                          [COMPLAINT_IMPOSSIBLE] = "IMPOSSIBLE"};
    char                     handle[64];
    GameSound                voices[MAX_NOISES];
    if (complaint == COMPLAINT_NONE || scene->complaint_time > 0) {
        return;
    }
    scene->complaint_time = COMPLAINT_PAUSE;
    snprintf(handle, sizeof(handle), "ESOUND_%s_%s", HeroClass_GetName(current_hero.hero_class), reasons[complaint]);
    for (char *ch = handle; *ch != '\0'; ch++) {
        *ch = (char)toupper((unsigned char)*ch);
    }
    if (current_hero.hero_class == HERO_CLASS_ASSASSIN && complaint == COMPLAINT_CARRY) {
        snprintf(handle, sizeof(handle), "ESOUND_ASSASSIN_CANT_CARRY"); // The only one with another name
    }
    int count = GameSound_FindAll(scene->sounds, handle, voices, MAX_NOISES);
    if (count == 0) { // Some have only one without a number
        voices[0] = GameSound_Find(scene->sounds, handle);
        count     = 1;
    }
    GameSound_Play(&voices[rand() % count]); // Nothing if there is none
}

static Complaint Game__GetComplaint(const SceneGame *scene, int skill) {
    if (GamePanels_LacksMana(scene->panels, skill)) {
        return COMPLAINT_MANA;
    }
    return Game__IsInTown(scene) && !GamePanels_GetSkills(scene->panels)->infos[skill].in_town ? COMPLAINT_TOWN
                                                                                               : COMPLAINT_IMPOSSIBLE;
}

static bool Game__IsKick(const SceneGame *scene) {
    return scene->skill != NO_SKILL && Game__IsKickSkill(GamePanels_GetSkills(scene->panels)->infos[scene->skill].id);
}

static void Game__StartAttack(SceneGame *scene, bool shooting) {
    const Skills    *skills = GamePanels_GetSkills(scene->panels);
    const SkillInfo *info   = scene->skill == NO_SKILL ? NULL : &skills->infos[scene->skill];
    const bool       weapon = info == NULL || info->kind == SKILL_KIND_SHOT;
    scene->swing            = false;
    if (info != NULL) {
        const char *obstacle = GamePanels_GetSkillObstacle(scene->panels, scene->skill);
        if (obstacle != NULL) {
            if (obstacle[0] != '\0') {
                GamePanels_ShowMessage(scene->panels, obstacle);
                Game__Complain(scene, Game__GetComplaint(scene, scene->skill));
                scene->victim = NOBODY;
            }
            return;
        }
        GamePanels_SetGuard(scene->panels, Skills_GetGuard(info, Skills_GetLevel(skills, scene->skill)));
    }
    if (weapon && GamePanels_GetShot(scene->panels) == SHOT_EMPTY) {
        GamePanels_ExplainEmpty(scene->panels);
        if (info != NULL) {
            scene->victim = NOBODY;
            return;
        }
    }
    double x;
    double y;
    Game__GetAim(scene, &x, &y);
    Character_LookAt(scene->hero, x, y);
    const bool throws = shooting && info == NULL && GamePanels_GetShot(scene->panels) == SHOT_THROW;
    Game__PlayHero(scene, throws && Character_HasMode(scene->hero, CHARACTER_MODE_THROW)
                              ? CHARACTER_MODE_THROW
                              : Game__GetAttackMode(scene, info));
    scene->attacking = true;
    scene->shooting  = shooting;
    if (!shooting && (info == NULL || info->kind == SKILL_KIND_STRIKE)) {
        Game__PlayNoise(scene,
                        Game__IsKick(scene) ? KICK_SOUND : WeaponSounds_GetSwing(GamePanels_GetWeapon(scene->panels)));
    }
}

static void Game__CastByItem(SceneGame *scene, ItemStat stat);

// Returns who was hit, or NOBODY
static int Game__Strike(SceneGame *scene, const Hit *hit, int count, int targets) {
    double x;
    double y;
    Game__GetAim(scene, &x, &y);
    const double distance = hypot(x, y);
    int          target   = scene->victim != NOBODY ? scene->victim : scene->foe;
    if (target == NOBODY || (scene->victim == NOBODY && distance > HIT_RANGE)) {
        // Whoever stands in the way
        const double reach = distance > 0 ? SWING_REACH / distance : 0;
        target = Monsters_FindNear(scene->monsters, scene->walker.x + (x * reach), scene->walker.y + (y * reach),
                                   SWING_REACH);
    }
    if (target == NOBODY) {
        return NOBODY;
    }
    const PathGrid grid = LevelMap_GetCover(scene->map);
    Monsters_GetPosition(scene->monsters, target, &x, &y);
    if (hypot(x - scene->walker.x, y - scene->walker.y) > HIT_RANGE + 1 ||
        !Walker_IsWayFree(&scene->walker, &grid, (PathPoint){(int)floor(x), (int)floor(y)})) {
        return NOBODY;
    }
    double damage = 0;
    for (int i = 0; i < count && Monsters_IsAlive(scene->monsters, target); i++) {
        damage += Monsters_Hit(scene->monsters, target, hit);
    }
    int others = targets - 1; // The next ones in reach
    for (int i = 0; i < (int)Monsters_GetCount(scene->monsters) && others > 0; i++) {
        Monsters_GetPosition(scene->monsters, i, &x, &y);
        if (i == target || !Monsters_IsAlive(scene->monsters, i) ||
            hypot(x - scene->walker.x, y - scene->walker.y) > HIT_RANGE + 1) {
            continue;
        }
        others--;
        damage += Monsters_Hit(scene->monsters, i, hit);
        if (!Monsters_IsAlive(scene->monsters, i)) {
            Game__OnKill(scene, i);
        }
    }
    GamePanels_Steal(scene->panels, damage, hit);
    if (damage > 0) {
        // Feet are no weapons
        const ItemKind *weapon = Game__IsKick(scene) ? NULL : GamePanels_GetWeapon(scene->panels);
        Game__PlayNoise(scene, WeaponSounds_GetImpact(weapon));
        GamePanels_WearWeapon(scene->panels);
        Game__CastByItem(scene, ITEM_STAT_CAST_ON_HIT);
    }
    if (scene->skill != NO_SKILL) {
        const SkillInfo *info = &GamePanels_GetSkills(scene->panels)->infos[scene->skill];
        if (info->id == SKILL_SACRIFICE) {
            GamePanels_LoseLife(scene->panels, damage * info->parameters[SACRIFICE_PART] / 100.0);
        }
    }
    if (damage > 0 && !Monsters_IsAlive(scene->monsters, target)) {
        Game__OnKill(scene, target);
    }
    return damage > 0 ? target : NOBODY;
}

// Blows of other kinds release what the martial arts have stored
static void Game__FinishArts(SceneGame *scene, const SkillCast *cast, const Fighter *hero, int target) {
    const SkillBonuses bonuses = GamePanels_GetBonuses(scene->panels);
    if (target != NOBODY) {
        SkillEffects_Finish(cast, GamePanels_GetSkills(scene->panels), hero, &bonuses, target);
        GamePanels_ClearStored(scene->panels);
    }
}

static void Game__BlowWithSkill(SceneGame *scene, SkillCast *cast, const Fighter *hero) {
    const bool art = Skills_IsMartialArt(cast->info->id);
    if (!art) {
        Skills_AddStored(GamePanels_GetSkills(scene->panels), &cast->hit);
    }
    const int target = Game__Strike(scene, &cast->hit, Skills_GetStrikeCount(cast->info, cast->level),
                                    Skills_GetTargetCount(cast->info, cast->level));
    if (target == NOBODY) {
        return;
    }
    SkillEffects_FollowBlow(cast, target);
    GamePanels_BuildUp(scene->panels, scene->skill);
    if (!art) {
        Game__FinishArts(scene, cast, hero, target);
    }
}

// Finds the last free place on the way to a target. Those who jump only care about walls.
static void Game__FindLanding(const SceneGame *scene, const SkillCast *cast, double range, bool jumps, double *x,
                              double *y) {
    const PathGrid grid  = LevelMap_GetCollision(scene->map);
    const PathGrid cover = LevelMap_GetCover(scene->map);
    const double   way   = hypot(cast->target_x - cast->x, cast->target_y - cast->y);
    Flight         flight =
        Flight_Start(cast->x, cast->y, cast->target_x - cast->x, cast->target_y - cast->y, SDL_min(way, range));
    *x = cast->x;
    *y = cast->y;
    while (Flight_Move(&flight, jumps ? &cover : &grid, DASH_STEP)) {
        if (!PathFinder_IsBlocked(&grid, (int)floor(flight.x), (int)floor(flight.y)) &&
            !LevelMap_IsTownAt(scene->map, flight.x, flight.y)) {
            *x = flight.x;
            *y = flight.y;
        }
    }
}

// Returns false if the hero cannot go there
static bool Game__MoveWithSkill(SceneGame *scene, const SkillCast *cast) {
    const SkillInfo *info  = cast->info;
    const PathGrid   grid  = LevelMap_GetCollision(scene->map);
    const PathPoint  cell  = {(int)floor(cast->target_x), (int)floor(cast->target_y)};
    double           range = DASH_RANGE;
    if (info->id == SKILL_TELEPORT || info->id == SKILL_DRAGON_FLIGHT) {
        PathPoint place = cell;
        for (int i = 0; i < 9 && PathFinder_IsBlocked(&grid, place.x, place.y); i++) {
            place = (PathPoint){cell.x + (i % 3) - 1, cell.y + (i / 3) - 1};
        }
        if (PathFinder_IsBlocked(&grid, place.x, place.y) || LevelMap_IsTownAt(scene->map, place.x, place.y)) {
            GamePanels_Refuse(scene->panels, COMPLAINT_IMPOSSIBLE, "You cannot go there");
            return false;
        }
        Walker_Stop(&scene->walker);
        scene->walker.x = place.x + 0.5;
        scene->walker.y = place.y + 0.5;
        Game__PlayNoise(scene, TELEPORT_SOUND);
        if (info->id == SKILL_DRAGON_FLIGHT) {
            SkillCast kick = *cast;
            Game__BlowWithSkill(scene, &kick, &cast->hit.fighter);
        }
        return true;
    }
    const bool leaps = info->id == SKILL_LEAP || info->id == SKILL_LEAP_ATTACK;
    if (leaps) {
        range = Skills_GetPart(info, 1, cast->level);
    }
    Game__FindLanding(scene, cast, range, leaps, &scene->dash_x, &scene->dash_y);
    scene->dashing    = true;
    scene->dash_hit   = cast->hit;
    scene->dash_time  = 0;
    scene->dash_speed = info->id == SKILL_WHIRLWIND ? WHIRL_SPEED : (leaps ? LEAP_SPEED : CHARGE_SPEED);
    if (info->id == SKILL_CHARGE) {
        Character_SetMode(scene->hero, CHARACTER_MODE_RUN);
    }
    return true;
}

static void Game__LandHero(SceneGame *scene) {
    const Skills    *skills = GamePanels_GetSkills(scene->panels);
    const SkillInfo *info   = &skills->infos[scene->skill];
    const Circle     circle = {scene->walker.x, scene->walker.y, LANDING_RADIUS};
    scene->dashing          = false;
    if (info->id == SKILL_LEAP) { // Throws everybody back
        const Hit shove = {.min  = {[ELEMENT_PHYSICAL] = 1},
                           .max  = {[ELEMENT_PHYSICAL] = 1},
                           .push = info->parameters[2] / 2.0,
                           .stun = LANDING_STUN};
        Monsters_HitAll(scene->monsters, circle, NOBODY, &shove, Game__OnKill, scene);
    } else if (info->id == SKILL_LEAP_ATTACK) {
        Monsters_HitAll(scene->monsters, circle, NOBODY, &scene->dash_hit, Game__OnKill, scene);
    } else if (info->id == SKILL_CHARGE) {
        Game__Strike(scene, &scene->dash_hit, 1, 1);
    }
    scene->busy      = false;
    scene->attacking = false;
    GamePanels_SetGuard(scene->panels, 0);
    if (!scene->mouse_was_down && !scene->casting) {
        scene->victim = NOBODY;
    }
}

// Leaps, charges and whirlwinds are faster than walking and cannot be stopped
static void Game__UpdateDash(SceneGame *scene, uint64_t delta) {
    const double x       = scene->dash_x - scene->walker.x;
    const double y       = scene->dash_y - scene->walker.y;
    const double left    = hypot(x, y);
    const double step    = scene->dash_speed * (double)delta / 1000.0;
    const bool   whirls  = GamePanels_GetSkills(scene->panels)->infos[scene->skill].id == SKILL_WHIRLWIND;
    scene->busy          = true;
    scene->dash_time    -= (double)delta;
    if (whirls) {
        const double angle = SDL_GetTicks() / WHIRL_TURN;
        Character_LookAt(scene->hero, cos(angle), sin(angle));
        if (Character_IsFinished(scene->hero)) {
            Character_Play(scene->hero, CHARACTER_MODE_ATTACK);
        }
        if (scene->dash_time <= 0) {
            const Circle circle = {scene->walker.x, scene->walker.y, LANDING_RADIUS};
            scene->dash_time    = WHIRL_PAUSE;
            Monsters_HitAll(scene->monsters, circle, NOBODY, &scene->dash_hit, Game__OnKill, scene);
        }
    }
    if (left <= step || left <= 0) {
        Game__LandHero(scene);
        return;
    }
    scene->walker.x += x / left * step;
    scene->walker.y += y / left * step;
}

// Barbarians find something useful in every corpse
static bool Game__SearchCorpse(SceneGame *scene, const SkillCast *cast) {
    const SkillInfo *info   = cast->info;
    const Circle     circle = {cast->target_x, cast->target_y, SEARCH_RADIUS};
    const int        corpse = Monsters_TakeCorpse(scene->monsters, circle);
    double           x;
    double           y;
    if (corpse == NOBODY) {
        return false;
    }
    Game__PlayNoise(scene, SEARCH_SOUND);
    Monsters_GetPosition(scene->monsters, corpse, &x, &y);
    if ((int)Combat_Random(&scene->random, 100) >= Skills_GetPart(info, 1, cast->level)) {
        return true;
    }
    const int level = Monsters_GetLevel(scene->monsters, corpse);
    if (info->id == SKILL_FIND_ITEM) {
        Game__DropTreasure(scene, scene->area, Monsters_GetTreasure(scene->monsters, corpse), level, 0, x, y);
        return true;
    }
    char      code[4] = "rvs";
    const int roll    = (int)Combat_Random(&scene->random, 100);
    if (roll >= info->parameters[3]) {
        const char kind = roll < info->parameters[3] + info->parameters[2] ? 'm' : 'h';
        snprintf(code, sizeof(code), "%cp%c", kind, (char)('1' + SDL_clamp(level / POTION_LEVELS, 0, 4)));
    }
    const ItemKind *kind = ItemTable_Find(GamePanels_GetItemTable(scene->panels), code);
    if (kind != NULL) {
        Game__Drop(scene, kind, &(HeroItem){0}, x, y);
    }
    return true;
}

// The moment in which a skill works
static void Game__UseSkill(SceneGame *scene, const Fighter *hero) {
    const Skills      *skills  = GamePanels_GetSkills(scene->panels);
    const SkillInfo   *info    = &skills->infos[scene->skill];
    const int          level   = Skills_GetLevel(skills, scene->skill);
    const SkillBonuses bonuses = GamePanels_GetBonuses(scene->panels);
    Hit                thrown;
    if (info->kind == SKILL_KIND_THROW && GamePanels_GetThrow(scene->panels, &thrown) != NULL) {
        hero = &thrown.fighter;
    }
    SkillCast cast = {.info     = info,
                      .level    = level,
                      .hit      = Skills_GetHit(info, level, hero, &bonuses),
                      .x        = scene->walker.x,
                      .y        = scene->walker.y,
                      .missiles = scene->missiles,
                      .monsters = scene->monsters,
                      .random   = &scene->random,
                      .on_kill  = Game__OnKill,
                      .context  = scene};
    if (cast.hit.weapon) {
        GamePanels_AddItemDamage(scene->panels, &cast.hit);
    }
    if (info->kind == SKILL_KIND_SHOT || info->kind == SKILL_KIND_THROW) {
        const Shot shot = GamePanels_TakeShot(scene->panels);
        if (shot <= SHOT_EMPTY) {
            return;
        }
        cast.bolt    = shot == SHOT_BOLT;
        cast.hit.far = true;
    }
    Summon summon = {0};
    if (info->kind == SKILL_KIND_SUMMON) {
        summon      = Skills_GetSummon(skills, scene->skill, hero->level);
        cast.summon = &summon;
        cast.hero   = scene->hero;
    }
    double x;
    double y;
    Game__GetAim(scene, &x, &y);
    cast.target_x = scene->walker.x + x;
    cast.target_y = scene->walker.y + y;
    if (info->kind == SKILL_KIND_STRIKE) {
        Game__BlowWithSkill(scene, &cast, hero);
    } else if (info->kind == SKILL_KIND_MOVE) {
        if (!Game__MoveWithSkill(scene, &cast)) {
            return;
        }
    } else if (info->kind == SKILL_KIND_BUFF) {
        GamePanels_StartBuff(scene->panels, scene->skill);
    } else if (info->id == SKILL_FIND_POTION || info->id == SKILL_FIND_ITEM ? !Game__SearchCorpse(scene, &cast)
                                                                            : !SkillEffects_Cast(&cast)) {
        GamePanels_ShowMessage(scene->panels, info->kind == SKILL_KIND_CORPSE || info->kind == SKILL_KIND_SUMMON
                                                  ? "There is no corpse"
                                                  : "There is nobody to hit");
        return; // That was for free
    }
    GamePanels_PayForSkill(scene->panels, scene->skill);
}

// The moment in which an attack hits or an arrow leaves the bow
static void Game__FinishAttack(SceneGame *scene) {
    const Fighter hero = GamePanels_GetFighter(scene->panels); // Before the last arrow is gone
    Game__CastByItem(scene, ITEM_STAT_CAST_ON_ATTACK);
    if (scene->skill != NO_SKILL) {
        Game__UseSkill(scene, &hero);
        return;
    }
    Hit hit = {.fighter = hero, .weapon = true, .critical = GamePanels_GetBonuses(scene->panels).critical};
    GamePanels_AddItemDamage(scene->panels, &hit);
    if (!scene->shooting) {
        const SkillCast cast = {.x        = scene->walker.x,
                                .y        = scene->walker.y,
                                .missiles = scene->missiles,
                                .monsters = scene->monsters,
                                .random   = &scene->random,
                                .on_kill  = Game__OnKill,
                                .context  = scene};
        Skills_AddStored(GamePanels_GetSkills(scene->panels), &hit);
        Game__FinishArts(scene, &cast, &hero, Game__Strike(scene, &hit, 1, 1));
        return;
    }
    Hit             thrown;
    const ItemKind *weapon = GamePanels_GetThrow(scene->panels, &thrown); // Before it is gone
    const Shot      shot   = GamePanels_TakeShot(scene->panels);
    if (shot == SHOT_THROW && weapon != NULL) {
        double x;
        double y;
        Game__GetAim(scene, &x, &y);
        Character_LookAt(scene->hero, x, y);
        Missiles_Throw(scene->missiles, weapon->missile, weapon->grenade, &thrown, scene->walker.x, scene->walker.y, x,
                       y);
    } else if (shot > SHOT_EMPTY) {
        double x;
        double y;
        Game__GetAim(scene, &x, &y);
        Character_LookAt(scene->hero, x, y);
        hit.far = true;
        Missiles_Shoot(scene->missiles, shot == SHOT_BOLT ? MISSILE_BOLT : MISSILE_ARROW, 1, 0, &hit, scene->walker.x,
                       scene->walker.y, x, y);
    }
}

// Attacks towards the mouse without walking. Nobody fights in the town.
static void Game__AttackInPlace(SceneGame *scene) {
    if (Game__IsInTown(scene) && scene->skill == NO_SKILL) {
        double x;
        double y;
        Game__GetAim(scene, &x, &y);
        Character_LookAt(scene->hero, x, y);
        scene->swing = false;
        return;
    }
    Game__StartAttack(scene, !Game__IsBlow(scene) && GamePanels_GetShot(scene->panels) > SHOT_EMPTY);
}

// Goes to the chosen monster and attacks it, once per click or as long as the button is held
static void Game__UpdateFight(SceneGame *scene) {
    double x = 0;
    double y = 0;
    if (scene->victim != NOBODY) {
        Monsters_GetPosition(scene->monsters, scene->victim, &x, &y);
    }
    const double distance = hypot(x - scene->walker.x, y - scene->walker.y);
    if (scene->busy) {
        if (scene->attacking && Character_TakeAction(scene->hero)) {
            Game__FinishAttack(scene);
        }
        if (!Character_IsFinished(scene->hero)) {
            return;
        }
        scene->busy = false;
        GamePanels_SetGuard(scene->panels, 0);
        if (scene->attacking && !scene->mouse_was_down && !scene->casting) {
            scene->victim = NOBODY;
        }
        scene->attacking = false;
    }
    scene->swing |= scene->casting && scene->victim == NOBODY && scene->walker.path == NULL;
    if (scene->standing || scene->swing) {
        Game__AttackInPlace(scene);
        return;
    }
    if (scene->victim == NOBODY) {
        return;
    }
    if (!Monsters_IsAlive(scene->monsters, scene->victim)) {
        scene->victim = NOBODY;
        return;
    }

    const PathGrid  grid  = LevelMap_GetCollision(scene->map);
    const PathPoint cell  = {(int)floor(x), (int)floor(y)};
    const PathGrid  cover = LevelMap_GetCover(scene->map);
    // Weapons that can be thrown are also good for blows, except for grenades
    const Shot shot = GamePanels_GetShot(scene->panels);
    Hit        thrown;
    const bool throws = scene->skill == NO_SKILL && shot == SHOT_THROW;
    const bool close  = throws && distance <= HIT_RANGE && !GamePanels_GetThrow(scene->panels, &thrown)->grenade;
    const bool shoot  = !close && distance <= (throws ? THROW_RANGE : SHOT_RANGE) && !Game__IsInTown(scene) &&
                       Walker_IsWayFree(&scene->walker, &cover, cell) && !Game__IsBlow(scene);
    if (shoot || (distance <= HIT_RANGE && Walker_IsWayFree(&scene->walker, &grid, cell))) {
        Game__StartAttack(scene, shoot);
    } else if (cell.x != scene->victim_cell.x || cell.y != scene->victim_cell.y) {
        scene->victim_cell = cell;
        Walker_GoTo(&scene->walker, &grid, cell);
    } else if (scene->walker.path == NULL) {
        scene->victim = NOBODY; // It cannot be reached
    }
}

// Skills of items work by themselves, at the monster or around the hero
static void Game__CastByItem(SceneGame *scene, ItemStat stat) {
    int       level;
    const int id = GamePanels_RollCast(scene->panels, stat, &level);
    SkillInfo info;
    if (id == 0 || Game__IsInTown(scene) || !Skills_FindInfo(GamePanels_GetSkillTable(scene->panels), id, &info)) {
        return;
    }
    const Fighter      hero    = GamePanels_GetFighter(scene->panels);
    const SkillBonuses bonuses = GamePanels_GetBonuses(scene->panels);
    SkillCast          cast    = {.info     = &info,
                                  .level    = level,
                                  .hit      = Skills_GetHit(&info, level, &hero, &bonuses),
                                  .x        = scene->walker.x,
                                  .y        = scene->walker.y,
                                  .missiles = scene->missiles,
                                  .monsters = scene->monsters,
                                  .random   = &scene->random,
                                  .on_kill  = Game__OnKill,
                                  .context  = scene};
    if (stat == ITEM_STAT_CAST_WHEN_HIT) { // Whoever is close did it
        const int foe = Monsters_FindNear(scene->monsters, cast.x, cast.y, CAST_SIGHT);
        if (foe == NOBODY) {
            return;
        }
        Monsters_GetPosition(scene->monsters, foe, &cast.target_x, &cast.target_y);
    } else {
        Game__GetAim(scene, &cast.target_x, &cast.target_y);
        cast.target_x += cast.x;
        cast.target_y += cast.y;
    }
    SkillEffects_Cast(&cast);
}

static void Game__HurtHero(SceneGame *scene, int damage) {
    if (damage == 0 || scene->dead) {
        return;
    }
    GamePanels_TakeDamage(scene->panels, damage);
    if (GamePanels_IsDead(scene->panels)) {
        scene->dead            = true;
        scene->dead_time       = 0;
        scene->button          = TOUCH_BUTTON_COUNT;
        scene->resume          = false;
        scene->revive_was_down = true;
        scene->dashing         = false;
        GamePanels_EndShape(scene->panels);
        Game__UpdateLook(scene);
        scene->attacking = false;
        scene->following = false;
        scene->standing  = false;
        Game__ForgetGoals(scene);
        Game__PlayHero(scene, CHARACTER_MODE_DEATH);
        Label_SetText(scene->help_label, TouchManager_IsActive() ? "You have died. Touch the screen: return to the town"
                                                                 : "You have died. Esc: return to the town");
    } else {
        Game__CastByItem(scene, ITEM_STAT_CAST_WHEN_HIT);
        if (Combat_IsStaggering(damage, GamePanels_GetMaxLife(scene->panels))) {
            scene->attacking = false;
            Game__PlayHero(scene, CHARACTER_MODE_GET_HIT);
        }
    }
}

static void Game__ReviveHero(SceneGame *scene) {
    scene->dead = false;
    scene->busy = false;
    GamePanels_Revive(scene->panels);
    Character_SetMode(scene->hero, CHARACTER_MODE_NEUTRAL);
    Monsters_DismissAllies(scene->monsters);
    scene->escorted = false; // The hireling comes back
    const int town  = Game__GetTownOf(scene, scene->area);
    Game__UseArea(scene, Game__LoadArea(scene, town) ? town : LEVEL_ID_BLOOD_MOOR);
    Game__SetHeroPosition(scene, Game__FindFreeSubtile(scene->map, LevelMap_GetStart(scene->map)));
    Label_SetText(scene->help_label, "");
}

// How much faster the current animation of the hero is, in percent
static double Game__GetPace(const SceneGame *scene, bool running, double speed) {
    // Wolves and bears have other feet
    return scene->shape == HERO_SHAPE_HUMAN ? HeroPace_GetRate(current_hero.hero_class, running, speed)
                                            : speed / HeroPace_GetSpeed(running, 0);
}

static int Game__GetHaste(const SceneGame *scene, const SkillBonuses *bonuses) {
    if (!scene->busy || scene->dead) {
        return 0;
    }
    if (!scene->attacking) {
        return bonuses->hit_recovery;
    }
    const SkillKind kind =
        scene->skill == NO_SKILL ? SKILL_KIND_STRIKE : GamePanels_GetSkills(scene->panels)->infos[scene->skill].kind;
    return kind == SKILL_KIND_STRIKE || kind == SKILL_KIND_SHOT || kind == SKILL_KIND_THROW ? bonuses->attack_speed
                                                                                            : bonuses->cast_speed;
}

static void Game__UpdateBones(SceneGame *scene, uint64_t delta) {
    const Skills *skills = GamePanels_GetSkills(scene->panels);
    const int     index  = Skills_Find(skills, SKILL_BONE_ARMOR);
    const bool    active = index != NO_SKILL && !scene->dead && Skills_IsActive(skills, index);
    if (scene->bones == NULL && active) {
        scene->bones = Halo_Create("BoneShieldEmerge", "BoneShieldBack", "BoneShieldFront", PALETTE_ACT_1);
    }
    if (scene->bones != NULL) {
        Halo_Update(scene->bones, active, delta);
    }
}

// Auras and some buffs also work on the monsters around the hero
static void Game__UpdatePulses(SceneGame *scene, uint64_t delta) {
    const Skills      *skills  = GamePanels_GetSkills(scene->panels);
    const SkillBonuses bonuses = GamePanels_GetBonuses(scene->panels);
    const Fighter      hero    = GamePanels_GetFighter(scene->panels);
    GamePanels_Heal(scene->panels, Monsters_TakeHealing(scene->monsters), 0);
    for (int i = 0; i < Skills_GetTotal(skills); i++) {
        GamePanels_SetAllies(scene->panels, i, Monsters_CountAllies(scene->monsters, skills->infos[i].id));
    }
    for (int i = 0; i < Skills_GetTotal(skills) && !Game__IsInTown(scene); i++) {
        scene->pulse_times[i] = SDL_max(scene->pulse_times[i] - (int)SDL_min(delta, 100), 0);
        if (scene->pulse_times[i] > 0 || !Skills_IsActive(skills, i)) {
            continue;
        }
        const SkillPulse pulse = Skills_GetPulse(skills, i, &hero, &bonuses);
        if (pulse.radius <= 0) {
            continue;
        }
        scene->pulse_times[i] = pulse.pause;
        const SkillInfo *info = &skills->infos[i];
        const SkillCast  cast = {.info     = info,
                                 .level    = Skills_GetLevel(skills, i),
                                 .x        = scene->walker.x,
                                 .y        = scene->walker.y,
                                 .missiles = scene->missiles,
                                 .monsters = scene->monsters,
                                 .random   = &scene->random,
                                 .on_kill  = Game__OnKill,
                                 .context  = scene};
        if (SkillEffects_Pulse(&cast, &pulse) > 0) {
            GamePanels_Heal(scene->panels, pulse.life, pulse.mana);
            GamePanels_HealPart(scene->panels, pulse.life_part, pulse.mana_part);
        }
    }
}

static bool Game__IsSafe(const SceneGame *scene) { return scene->dead || Game__IsInTown(scene); }

// Tells the others what the monsters do that this computer controls
static void Game__SendMonsters(const SceneGame *scene, Session *session, int area) {
    MonsterRecord records[MONSTER_RECORDS_A_TIME];
    int           count;
    do {
        Message content = Session_StartEvent();
        count           = Monsters_CollectChanges(scene->areas[area].monsters, records, MONSTER_RECORDS_A_TIME);
        for (int i = 0; i < count; i++) {
            MonsterRecord_Write(&content, &records[i]);
        }
        if (count > 0) {
            Session_SendEvent(session, SESSION_EVENT_MONSTERS, area, &content);
        }
    } while (count == MONSTER_RECORDS_A_TIME);
}

static uint16_t Game__GetAngle(double x, double y) {
    const double part = atan2(y, x) / (2 * PI);
    return (uint16_t)((int)((part - floor(part)) * 65536) & 0xFFFF);
}

static void Game__SendShot(const SceneGame *scene, const MonsterShot *shot) {
    Message content = Session_StartEvent();
    if (current_network == NULL) {
        return;
    }
    Message_WritePosition(&content, shot->x);
    Message_WritePosition(&content, shot->y);
    Message_WriteU16(&content, Game__GetAngle(shot->direction_x, shot->direction_y));
    Message_WriteU16(&content, (uint32_t)SDL_clamp(shot->damage, 0, UINT16_MAX));
    Message_WriteU16(&content, (uint32_t)SDL_clamp(shot->missile, 0, UINT16_MAX));
    Session_SendEvent(Network_GetSession(current_network), SESSION_EVENT_SHOTS, scene->area, &content);
}

static void Game__SendOrders(const SceneGame *scene, Session *session, int area) {
    MonsterOrder order;
    while (Monsters_TakeOrder(scene->areas[area].monsters, &order)) {
        Message content = Session_StartEvent();
        MonsterOrder_Write(&content, &order);
        Session_SendEvent(session, SESSION_EVENT_ORDERS, area, &content);
    }
}

// Sends what the hero and the allies did since the last time
static void Game__SendDeeds(const SceneGame *scene, Session *session) {
    MissileLaunch launch;
    Game__SendOrders(scene, session, scene->area);
    Message content = Session_StartEvent();
    while (Missiles_TakeLaunch(scene->missiles, &launch)) {
        Message_WriteU8(&content, launch.kind);
        Message_WritePosition(&content, launch.x);
        Message_WritePosition(&content, launch.y);
        Message_WriteU16(&content, Game__GetAngle(launch.direction_x, launch.direction_y));
        Message_WritePosition(&content, launch.range);
        Message_WriteU32(&content, launch.time);
    }
    if (content.size > 0) {
        Session_SendEvent(session, SESSION_EVENT_MISSILES, scene->area, &content);
    }
}

static void Game__ReadMonsters(SceneGame *scene, SessionEvent *event) {
    const bool old      = event->type == SESSION_EVENT_CATCH_UP;
    Monsters  *monsters = event->target < AREA_COUNT ? scene->areas[event->target].monsters : NULL;
    while (monsters != NULL && !Message_IsComplete(&event->content)) {
        const MonsterRecord record = MonsterRecord_Read(&event->content);
        if (event->content.broken) {
            return;
        }
        if (Monsters_ApplyRecord(monsters, &record, old) && monsters == scene->monsters) {
            Game__OnKill(scene, record.index);
        }
    }
    // Whoever was in the company at that time knows about it already, and for others it does not count
    if (old && monsters != NULL) {
        Area *area = &scene->areas[event->target];
        if (event->target == LEVEL_ID_SUMMIT && !area->awake) { // They went to sleep again after that
            for (int i = 0; i < area->sleeper_count; i++) {
                Monsters_Hide(monsters, area->sleepers[i]);
            }
        }
        Game__CountSleepers(area);
        area->boss_dead |= Game__AreBossesDead(area) && area->boss_count >= area->sleeper_count;
    }
}

static void Game__ReadShots(SceneGame *scene, Message *content) {
    while (!Message_IsComplete(content)) {
        MonsterShot shot   = {.x = Message_ReadPosition(content)};
        shot.y             = Message_ReadPosition(content);
        const double angle = Message_ReadU16(content) * 2 * PI / 65536;
        shot.damage        = Message_ReadU16(content);
        shot.missile       = Message_ReadU16(content);
        shot.direction_x   = cos(angle);
        shot.direction_y   = sin(angle);
        if (content->broken) {
            return;
        }
        Missiles_ShootAtHero(scene->missiles, &shot);
    }
}

// Tells the others who fights for the hero, and where the portal is
static void Game__SendBelongings(SceneGame *scene, Session *session, uint64_t delta) {
    AllyRecord allies[ALLY_RECORDS_MAX];
    Message    content = Session_StartEvent();
    const int  count   = Monsters_CollectAllies(scene->monsters, allies);
    for (int i = 0; i < count; i++) {
        AllyRecord_Write(&content, &allies[i]);
    }
    if (count > 0 || scene->had_allies) {
        Session_SendEvent(session, SESSION_EVENT_ALLIES, scene->area, &content);
    }
    scene->had_allies   = count > 0;
    scene->portal_time += delta;
    if (scene->portal_time >= PORTAL_INTERVAL) {
        const Portal *portal = &scene->portals[scene->slot];
        scene->portal_time   = 0;
        for (int i = 0; i < PASSAGE_COUNT; i++) {
            // Only those who are there know whether the Ancients are still awake
            const bool known = i != PASSAGE_ALTAR || scene->area == LEVEL_ID_SUMMIT;
            if (known && Game__IsPassageOpen(scene, (Passage)i)) {
                Game__TellProgress(scene, PROGRESS_PASSAGE, i);
            }
        }
        content = Session_StartEvent();
        Message_WriteU8(&content, portal->open);
        Message_WriteU8(&content, portal->areas[PORTAL_OUTSIDE]);
        for (int i = 0; i < PORTAL_END_COUNT; i++) {
            Message_WriteU16(&content, (uint32_t)portal->cells[i].x);
            Message_WriteU16(&content, (uint32_t)portal->cells[i].y);
        }
        Session_SendEvent(session, SESSION_EVENT_PORTAL, 0, &content);
    }
}

static void Game__ReadPortal(SceneGame *scene, int player, Message *content) {
    Portal        portal = {.open = Message_ReadU8(content) != 0};
    const uint8_t area   = Message_ReadU8(content);
    for (int i = 0; i < PORTAL_END_COUNT; i++) {
        portal.cells[i].x = Message_ReadU16(content);
        portal.cells[i].y = Message_ReadU16(content);
    }
    if (content->broken || area >= AREA_COUNT || player == scene->slot ||
        (portal.open && !Game__LoadPortalImage(scene))) {
        return;
    }
    portal.areas[PORTAL_IN_TOWN] = Game__GetTownOf(scene, area);
    if (portal.open && !Game__LoadArea(scene, portal.areas[PORTAL_IN_TOWN])) {
        return;
    }
    portal.areas[PORTAL_OUTSIDE] = (int)area;
    if (portal.open && !scene->portals[player].open) {
        GameSound_Play(&scene->portal_sound);
    }
    const Portal *old   = &scene->portals[player];
    const bool    moved = !portal.open || portal.areas[PORTAL_OUTSIDE] != old->areas[PORTAL_OUTSIDE] ||
                       memcmp(portal.cells, old->cells, sizeof(portal.cells)) != 0;
    if (moved && scene->wanted_portal != NO_PORTAL && scene->wanted_portal / PORTAL_END_COUNT == player) {
        scene->wanted_portal = NO_PORTAL; // It does not lead there any more
    }
    scene->portals[player] = portal;
}

static void Game__ReadAllies(SceneGame *scene, int player, Message *content) {
    AllyRecord allies[ALLY_RECORDS_MAX];
    int        count = 0;
    while (count < ALLY_RECORDS_MAX && !Message_IsComplete(content)) {
        allies[count++] = AllyRecord_Read(content);
        if (content->broken) {
            return;
        }
    }
    Monsters_SetGuests(scene->monsters, player, allies, count, Companions_GetCharacter(scene->companions, player));
}

static void Game__SendWounds(const SceneGame *scene, Session *session, int area) {
    GuestWound wound;
    while (Monsters_TakeWound(scene->areas[area].monsters, &wound)) {
        Message content = Session_StartEvent();
        Message_WriteU8(&content, area);
        Message_WriteU16(&content, (uint32_t)wound.number);
        Message_WriteU16(&content, (uint32_t)SDL_clamp(wound.damage, 0, UINT16_MAX));
        Session_SendEvent(session, SESSION_EVENT_WOUND, wound.player, &content);
    }
}

// The things of those who went away or are not there any more
static void Game__ForgetPlayers(SceneGame *scene, const Session *session) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        const SessionPlayer *player = Session_GetPlayer(session, i);
        const bool           other  = player->visit != scene->visits[i]; // The number belongs to somebody else now
        if (!player->present || other || player->pose.area != scene->area) {
            Monsters_DismissGuests(scene->monsters, i);
        }
        if ((!player->present || other) && i != scene->slot) {
            scene->portals[i].open = false;
        }
        if (other) {
            scene->portal_time = PORTAL_INTERVAL; // The new one does not know the own portal
        }
        scene->visits[i] = player->visit;
    }
}

static void Game__ReadMissiles(SceneGame *scene, Message *content) {
    while (!Message_IsComplete(content)) {
        MissileLaunch launch = {.kind = Message_ReadU8(content)};
        launch.x             = Message_ReadPosition(content);
        launch.y             = Message_ReadPosition(content);
        const double angle   = Message_ReadU16(content) * 2 * PI / 65536;
        launch.range         = Message_ReadPosition(content);
        launch.time          = Message_ReadU32(content);
        launch.direction_x   = cos(angle);
        launch.direction_y   = sin(angle);
        if (content->broken) {
            return;
        }
        Missiles_AddCopy(scene->missiles, &launch);
    }
}

static void Game__ReadItems(SceneGame *scene, Loot *loot, Message *content) {
    const bool old = Message_ReadU8(content) != 0;
    while (!Message_IsComplete(content)) {
        const ItemRecord record = ItemRecord_Read(content);
        if (content->broken) {
            return;
        }
        const ItemKind *kind = ItemTable_Find(GamePanels_GetItemTable(scene->panels), record.item.code);
        if (kind != NULL && Loot_FindId(loot, record.id) == NO_LOOT) {
            Loot_Add(loot, kind, &record.item, (PathPoint){record.x, record.y}, record.id, old);
        }
    }
}

static void Game__RemoveItem(SceneGame *scene, Loot *loot, uint32_t id) {
    const int index = Loot_FindId(loot, id);
    if (index == NO_LOOT) {
        return;
    }
    Loot_Remove(loot, index);
    if (loot == scene->loot) {
        scene->found       = NO_LOOT; // The numbers of the others change
        scene->plate_count = 0;
        if (scene->wanted == index) {
            scene->wanted = NO_LOOT;
        } else if (scene->wanted > index) {
            scene->wanted--;
        }
    }
}

static void Game__ReadThings(SceneGame *scene, const Session *session, SessionEvent *event) {
    Message *content = &event->content;
    if (event->target >= AREA_COUNT || scene->areas[event->target].map == NULL) {
        return;
    }
    const Area *area = &scene->areas[event->target];
    if (event->type == SESSION_EVENT_ITEMS) {
        Game__ReadItems(scene, area->loot, content);
    } else if (event->type == SESSION_EVENT_GONE) {
        Game__RemoveItem(scene, area->loot, Message_ReadU32(content));
    } else if (event->type == SESSION_EVENT_GIVEN) {
        scene->asked            = false;
        const ItemRecord record = ItemRecord_Read(content);
        const ItemKind  *kind   = ItemTable_Find(GamePanels_GetItemTable(scene->panels), record.item.code);
        if (!content->broken && kind != NULL) {
            // Wherever the hero is by now, what does not fit falls down there
            const PathPoint here = {(int)floor(scene->walker.x), (int)floor(scene->walker.y)};
            Game__Receive(scene, kind, &record.item,
                          area->loot == scene->loot ? (PathPoint){record.x, record.y} : here);
        }
    } else {
        const bool old    = Message_ReadU8(content) != 0;
        const int  number = Message_ReadU8(content);
        const int  index  = Message_ReadU16(content);
        if (content->broken || index >= (int)Population_GetCount(area->population) ||
            !Population_IsChest(area->population, index) || Population_GetName(area->population, index) == NULL) {
            return; // Also if it is open already
        }
        Population_OpenChest(area->population, index);
        if (!old && number == Session_GetOwnNumber(session)) {
            Game__EmptyChest(scene, (int)event->target, index);
        }
    }
}

// Kills in an area that the hero has just left, which this computer still controls
typedef struct DistantArea {
    SceneGame *scene;
    int        area;
} DistantArea;

static void Game__OnDistantKill(void *context, int monster) {
    const DistantArea *distant  = context;
    const Monsters    *monsters = distant->scene->areas[distant->area].monsters;
    double             x;
    double             y;
    if (!Monsters_WasRaised(monsters, monster)) {
        Monsters_GetPosition(monsters, monster, &x, &y);
        Game__DropTreasure(distant->scene, distant->area, Monsters_GetTreasure(monsters, monster),
                           Monsters_GetLevel(monsters, monster), 0, x, y);
    }
    if (distant->area == LEVEL_ID_DEN_OF_EVIL && Monsters_CountAlive(monsters) == 0) {
        Game__FinishDen(distant->scene);
        Game__TellProgress(distant->scene, PROGRESS_DEN, 0);
    }
}

static void Game__Obey(SceneGame *scene, int area, const MonsterOrder *order) {
    if (area == scene->area) {
        Monsters_Obey(scene->areas[area].monsters, order, Game__OnKill, scene);
    } else {
        Monsters_Obey(scene->areas[area].monsters, order, Game__OnDistantKill, &(DistantArea){scene, area});
    }
}

// Blows that were not sent yet are for the own monsters now
static void Game__TakeControl(SceneGame *scene, int area) {
    MonsterOrder orders[MAX_PENDING];
    int          count    = 0;
    Monsters    *monsters = scene->areas[area].monsters;
    if (monsters == NULL || !Monsters_IsRemote(monsters)) {
        return;
    }
    while (count < MAX_PENDING && Monsters_TakeOrder(monsters, &orders[count])) {
        count++;
    }
    Monsters_SetRemote(monsters, false);
    for (int i = 0; i < count; i++) {
        Game__Obey(scene, area, &orders[i]);
    }
}

static void Game__ReadOrders(SceneGame *scene, Session *session, SessionEvent *event) {
    if (event->target >= AREA_COUNT || scene->areas[event->target].monsters == NULL) {
        return;
    }
    if (Session_GetOwner(session, event->target) != Session_GetOwnNumber(session)) {
        Session_SendEvent(session, SESSION_EVENT_ORDERS, event->target, &event->content); // For the next one
        return;
    }
    const int area = (int)event->target;
    Game__TakeControl(scene, area); // Everything before the orders was read
    while (!Message_IsComplete(&event->content)) {
        const MonsterOrder order = MonsterOrder_Read(&event->content);
        if (event->content.broken) {
            return;
        }
        Game__Obey(scene, area, &order);
    }
}

static bool Game__IsPrintable(const char *text) {
    while (*text >= ' ' && *text <= '~') {
        text++;
    }
    return *text == '\0';
}

// Sends what the player says as long as the key is held
static void Game__UpdateVoice(SceneGame *scene, Session *session) {
    const bool wanted    = InputManager_IsKeyPressed(SDL_SCANCODE_V);
    char       names[96] = "";
    size_t     count;
    if (wanted != scene->talking) {
        scene->talking     = wanted;
        scene->voice_count = 0;
        if (!AudioManager_SetTalking(wanted) && wanted) {
            GamePanels_ShowMessage(scene->panels, "The microphone cannot be used");
        }
    }
    while ((count = AudioManager_TakeVoice(&scene->voice[scene->voice_count], VOICE_PACKET - scene->voice_count)) > 0) {
        scene->voice_count += count;
        if (scene->voice_count == VOICE_PACKET) {
            Message content = Session_StartEvent();
            for (int i = 0; i < VOICE_PACKET; i++) {
                Message_WriteU8(&content, Voice_Encode(scene->voice[i]));
            }
            Session_SendEvent(session, SESSION_EVENT_VOICE, 0, &content);
            scene->voice_count = 0;
        }
    }
    if (scene->talking) {
        snprintf(names, sizeof(names), "You are talking");
    }
    for (int i = 0; i < SESSION_MAX_PLAYERS && !scene->talking; i++) {
        const SessionPlayer *player = Session_GetPlayer(session, i);
        const size_t         length = strlen(names);
        if (player->present && AudioManager_IsSpeaking(i)) {
            snprintf(&names[length], sizeof(names) - length, "%s%s", length == 0 ? "Talking: " : ", ",
                     player->hero.name);
        }
    }
    ChatPanel_SetSpeakers(scene->chat, names);
}

static void Game__UpdateChat(SceneGame *scene, Session *session, uint64_t delta) {
    char text[CHAT_TEXT_LENGTH + 1];
    if (ChatPanel_Update(scene->chat, delta, text)) {
        Message content = Session_StartEvent();
        Message_WriteText(&content, text);
        Session_SendEvent(session, SESSION_EVENT_CHAT, 0, &content);
        ChatPanel_Add(scene->chat, current_hero.name, text);
    }
    Game__UpdateVoice(scene, session);
}

static void Game__UpdateEvents(SceneGame *scene, Session *session) {
    static SessionEvent event; // Large
    while (Session_TakeEvent(session, &event)) {
        const bool here = event.target == (int)scene->area;
        switch (event.type) {
        case SESSION_EVENT_MONSTERS:
        case SESSION_EVENT_CATCH_UP:
            Game__ReadMonsters(scene, &event);
            break;
        case SESSION_EVENT_ORDERS:
            Game__ReadOrders(scene, session, &event);
            break;
        case SESSION_EVENT_HURT:
            if (Message_ReadU8(&event.content) == (uint32_t)scene->area) { // Not from the place before
                scene->hurt += Message_ReadU16(&event.content);
            }
            break;
        case SESSION_EVENT_WOUND:
            if (Message_ReadU8(&event.content) == (uint32_t)scene->area) {
                const int number = Message_ReadU16(&event.content);
                Monsters_HurtAlly(scene->monsters, number, Message_ReadU16(&event.content));
            }
            break;
        case SESSION_EVENT_ALLIES:
            if (here) {
                Game__ReadAllies(scene, event.from, &event.content);
            }
            break;
        case SESSION_EVENT_CHAT: {
            char text[CHAT_TEXT_LENGTH + 1];
            Message_ReadText(&event.content, text, sizeof(text));
            if (!event.content.broken && Game__IsPrintable(text)) {
                ChatPanel_Add(scene->chat, Session_GetPlayer(session, event.from)->hero.name, text);
            }
            break;
        }
        case SESSION_EVENT_VOICE: {
            int16_t      samples[VOICE_PACKET];
            const size_t count = SDL_min(event.content.size, VOICE_PACKET);
            for (size_t i = 0; i < count; i++) {
                samples[i] = Voice_Decode(event.content.data[i]);
            }
            AudioManager_PlayVoice(event.from, samples, count);
            break;
        }
        case SESSION_EVENT_PROGRESS:
            Game__ReadProgress(scene, &event.content);
            break;
        case SESSION_EVENT_ITEMS:
        case SESSION_EVENT_GIVEN:
        case SESSION_EVENT_GONE:
        case SESSION_EVENT_OPENED:
            Game__ReadThings(scene, session, &event);
            break;
        case SESSION_EVENT_PORTAL:
            Game__ReadPortal(scene, event.from, &event.content);
            break;
        case SESSION_EVENT_SHOTS:
            if (here) {
                Game__ReadShots(scene, &event.content);
            }
            break;
        case SESSION_EVENT_MISSILES:
            if (here) {
                Game__ReadMissiles(scene, &event.content);
            }
            break;
        default:
            break;
        }
    }
}

// The hero is somewhere else now. Whoever stays behind has to know the last things that happened there.
static void Game__LeaveArea(SceneGame *scene, Session *session, int area) {
    if (Session_GetOwner(session, area) == Session_GetOwnNumber(session)) {
        Game__TakeControl(scene, area);
        Game__SendMonsters(scene, session, area);
    } else {
        Game__SendOrders(scene, session, area); // They are lost if nobody controls the area
    }
    Game__SendWounds(scene, session, area);
    if (area != scene->area) {
        Monsters_DismissGuests(scene->areas[area].monsters, NOBODY);
    }
}

// Finds out who controls the monsters around the hero
static void Game__UpdateControl(SceneGame *scene, Session *session, uint64_t delta) {
    Game__UpdateEvents(scene, session); // Before anything is sent that would be older
    if (Session_GetState(session) != SESSION_STATE_OPEN) {
        return; // The blows that wait are for the own monsters soon
    }
    if (scene->entered != scene->area) {
        if (scene->entered != NO_AREA) {
            Game__LeaveArea(scene, session, scene->entered);
        }
        Monsters_SetRemote(scene->monsters, true); // Others may have been there in the meantime
        Loot_Clear(scene->loot);                   // The host knows what is still there
        scene->plate_count = 0;
        scene->found       = NO_LOOT;
        Game__ForgetGoals(scene);
        Session_Enter(session, scene->area);
        scene->entered = scene->area;
        Game__UpdateEvents(scene, session); // The host has its answer at once
    }
    const int  owner    = Session_GetOwner(session, scene->area);
    const bool controls = owner == Session_GetOwnNumber(session);
    if (controls) {
        Game__TakeControl(scene, scene->area);
    } else {
        Monsters_SetRemote(scene->monsters, true);
    }
    scene->changes_time += delta;
    if (scene->changes_time >= CHANGES_INTERVAL) {
        if (controls) {
            Game__SendMonsters(scene, session, scene->area);
        }
        Game__SendBelongings(scene, session, scene->changes_time);
        scene->changes_time = 0;
    }
    Game__SendWounds(scene, session, scene->area);
    Game__ForgetPlayers(scene, session);
    if (owner != SESSION_NOBODY) { // Otherwise they wait until somebody can take them
        Game__SendDeeds(scene, session);
    }
}

// The hero comes first, then the other players in the same area. Returns how many there are.
static int Game__GetTargets(const SceneGame *scene, const Fighter *hero, MonsterTarget *result, int *numbers) {
    int count  = 1;
    result[0]  = (MonsterTarget){Game__IsSafe(scene) ? NULL : hero, scene->walker.x, scene->walker.y, 0};
    numbers[0] = SESSION_NOBODY;
    for (int i = 0; current_network != NULL && i < SESSION_MAX_PLAYERS; i++) {
        const Session       *session = Network_GetSession(current_network);
        const SessionPlayer *player  = Session_GetPlayer(session, i);
        if (i != Session_GetOwnNumber(session) && player->present && player->placed &&
            player->pose.area == scene->area) {
            numbers[count] = i;
            result[count++] =
                (MonsterTarget){player->pose.safe ? NULL : &player->hero.fighter, player->pose.x, player->pose.y, 0};
        }
    }
    return count;
}

static int Game__UpdateMonsters(SceneGame *scene, uint64_t step, const Fighter *hero) {
    MonsterTarget targets[SESSION_MAX_PLAYERS];
    int           numbers[SESSION_MAX_PLAYERS];
    const int     count = Game__GetTargets(scene, hero, targets, numbers);
    Monsters_Update(scene->monsters, step, targets, count);
    for (int i = 1; i < count; i++) {
        if (targets[i].damage > 0) {
            Message content = Session_StartEvent();
            Message_WriteU8(&content, (uint32_t)scene->area);
            Message_WriteU16(&content, (uint32_t)SDL_min(targets[i].damage, UINT16_MAX));
            Session_SendEvent(Network_GetSession(current_network), SESSION_EVENT_HURT, numbers[i], &content);
        }
    }
    const int result = targets[0].damage + (Game__IsSafe(scene) ? 0 : scene->hurt);
    scene->hurt      = 0;
    return result;
}

// Equal messages do not mean equal rules
static bool Game__HasOtherBuild(const Session *session) {
    bool result = false;
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        const SessionPlayer *player  = Session_GetPlayer(session, i);
        result                      |= player->present && player->hero.build != (uint32_t)Updater_GetOwnBuild();
    }
    return result;
}

// Tells the others about the hero and learns about them
static void Game__UpdateNetwork(SceneGame *scene, uint64_t delta) {
    if (current_network == NULL || scene->panels == NULL) {
        return;
    }
    Session              *session = Network_GetSession(current_network);
    const CharacterMotion motion  = Character_GetMotion(scene->hero);
    const SessionPose     pose    = {.area   = (uint8_t)scene->area,
                                     .x      = scene->walker.x,
                                     .y      = scene->walker.y,
                                     .mode   = (uint8_t)motion.mode,
                                     .once   = motion.once,
                                     .plays  = motion.plays,
                                     .facing = motion.facing,
                                     .life   = (uint8_t)GamePanels_GetLifePercent(scene->panels),
                                     .safe   = Game__IsSafe(scene)};
    SessionHero           hero    = Game_GetSessionHero();
    char                  name[HERO_NAME_MAX_LENGTH + 1];
    SessionNewsType       news;
    hero.level   = (uint8_t)GamePanels_GetHeroLevel(scene->panels);
    hero.shape   = (uint8_t)scene->shape;
    hero.look    = scene->look;
    hero.fighter = GamePanels_GetFighter(scene->panels);
    Session_SetHero(session, &hero);
    Session_SetPose(session, &pose);
    Network_Update(current_network, delta);
    Companions_Update(scene->companions, session, delta);
    Game__UpdateControl(scene, session, delta);
    Game__UpdateChat(scene, session, delta);
    if (Session_TakeReturn(session)) {
        scene->entered = NO_AREA; // Somebody else may have changed something there
    }
    while (Session_TakeNews(session, name, &news)) {
        static const char *const texts[] = {[SESSION_NEWS_JOINED] = "%s joined the game",
                                            [SESSION_NEWS_LEFT]   = "%s left the game",
                                            [SESSION_NEWS_AWAY]   = "%s is away for a moment",
                                            [SESSION_NEWS_BACK]   = "%s is back"};
        char                     text[64];
        snprintf(text, sizeof(text), texts[news], name);
        GamePanels_ShowMessage(scene->panels, text);
    }
    const int players = Session_CountPlayers(session);
    if (players > scene->player_count && Game__HasOtherBuild(session)) {
        GamePanels_ShowMessage(scene->panels, "Not everybody has the same build. Better update all computers");
    }
    scene->player_count = players;
    if (Session_GetState(session) == SESSION_STATE_LOST) {
        Network_Destroy(&current_network); // The world stays the same
        Companions_Destroy(&scene->companions);
        ChatPanel_Destroy(&scene->chat);
        AudioManager_SetTalking(false);
        scene->talking = false;
        TouchManager_SetOnline(false);
        for (int i = 0; i < AREA_COUNT; i++) {
            Game__TakeControl(scene, (int)i);
            if (scene->areas[i].monsters != NULL) {
                Monsters_DismissGuests(scene->areas[i].monsters, NOBODY);
            }
            if (scene->areas[i].loot != NULL && i != (int)scene->area) {
                Loot_Clear(scene->areas[i].loot); // Somebody else may have taken it since
            }
        }
        for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
            scene->portals[i].open = scene->portals[i].open && i == scene->slot;
        }
        GamePanels_ShowMessage(scene->panels, "The connection is gone. You go on alone");
    }
}

// Without the host nothing can be decided. Returns whether the game stands still until the host is back.
// They get louder close to a body
static void Game__UpdateFlies(const SceneGame *scene) {
    const double distance = Population_GetBodyDistance(scene->population, scene->walker.x, scene->walker.y);
    const double near     = distance < FLIES_RANGE ? 1 - (distance / FLIES_RANGE) : 0;
    AudioManager_LoopSound(scene->flies_sound.path, scene->flies_sound.volume * (float)near);
}

static bool Game__IsWaiting(const SceneGame *scene) {
    return current_network != NULL && scene->panels != NULL && Session_IsWaiting(Network_GetSession(current_network));
}

static void Game__UpdateWaiting(SceneGame *scene) {
    Session *session = Network_GetSession(current_network);
    char     text[96];
    snprintf(text, sizeof(text), "Waiting for %s... %d", Session_GetPlayer(session, SESSION_HOST)->hero.name,
             (int)(Session_GetPatience(session) / 1000));
    Label_SetText(scene->waiting_label, text);
    if (Button_Update(scene->alone_button)) {
        Session_GiveUp(session);
    }
}

void Game_Update(void *scene_ref, uint64_t delta) {
    SceneGame *scene   = (SceneGame *)scene_ref;
    const bool writing = ChatPanel_IsWriting(scene->chat); // Escape is for that then
    Game__UpdateNetwork(scene, delta);

    const bool escape_down = InputManager_IsKeyPressed(SDL_SCANCODE_ESCAPE);
    const bool escape_hit  = escape_down && !scene->escape_was_down && !writing;
    scene->escape_was_down = escape_down;

    const bool tab_down = InputManager_IsKeyPressed(SDL_SCANCODE_TAB);
    if ((tab_down && !scene->tab_was_down) || (scene->panels != NULL && GamePanels_TakeMap(scene->panels))) {
        MapPanel_Toggle(scene->map_panel);
    }
    scene->tab_was_down = tab_down;

    // Closes everything that hides the game
    if (InputManager_IsKeyPressed(SDL_SCANCODE_SPACE) && scene->panels != NULL) {
        HelpPanel_Close(scene->help);
        while (GamePanels_Close(scene->panels)) {
        }
        while (Dialog_IsOpen(scene->dialog) && Dialog_GoBack(scene->dialog)) {
        }
    }
    const bool helped = escape_hit && !GameMenu_IsOpen(scene->menu) && HelpPanel_Close(scene->help);
    const bool talked =
        escape_hit && !helped && scene->dialog != NULL && !GameMenu_IsOpen(scene->menu) && Dialog_GoBack(scene->dialog);
    if (escape_hit && !helped && !talked &&
        (GameMenu_IsOpen(scene->menu) || scene->panels == NULL || !GamePanels_Close(scene->panels))) {
        if (scene->dead) {
            Game__ReviveHero(scene);
        } else {
            GameMenu_SetOpen(scene->menu, !GameMenu_IsOpen(scene->menu));
        }
    }
    if (scene->dead && TouchManager_IsActive()) {
        bool left;
        bool right;
        InputManager_GetMouseButtons(&left, NULL, &right);
        scene->dead_time       += delta;
        const bool touched      = (left || right) && !scene->revive_was_down;
        scene->revive_was_down  = left || right;
        if (touched && scene->dead_time >= REVIVE_DELAY && !GameMenu_IsOpen(scene->menu)) {
            Game__ReviveHero(scene);
            scene->mouse_was_down = true; // Not meant for the town
            scene->right_was_down = true;
            return;
        }
    }
    if (scene->panels != NULL && GamePanels_TakeGameMenu(scene->panels) && !scene->dead) {
        GameMenu_SetOpen(scene->menu, true);
    }
    if (scene->map == NULL || scene->panels == NULL) {
        bool down;
        InputManager_GetMouseButtons(&down, NULL, NULL);
        const bool touched    = TouchManager_IsActive() && down && !scene->mouse_was_down;
        scene->mouse_was_down = down;
        if (escape_hit || touched) {
            Scene_Set(SCENE_REF(HeroList));
        }
        return;
    }
    // The game waits while the menu is open, except when others play, too
    if (GameMenu_IsOpen(scene->menu)) {
        switch (GameMenu_Update(scene->menu, delta)) {
        case GAME_MENU_EXIT:
            Scene_Set(SCENE_REF(HeroList)); // The hero is saved there
            return;
        case GAME_MENU_RETURN:
            GameMenu_SetOpen(scene->menu, false);
            break;
        default:
            break;
        }
        bool right;
        InputManager_GetMouseButtons(&scene->mouse_was_down, NULL, &right);
        scene->right_was_down = right;
        if (current_network == NULL || !GameMenu_IsOpen(scene->menu) || Game__IsWaiting(scene)) {
            return;
        }
    }
    if (Game__IsWaiting(scene)) {
        bool right;
        Game__UpdateWaiting(scene);
        InputManager_GetMouseButtons(&scene->mouse_was_down, NULL, &right);
        scene->right_was_down = right;
        return;
    }
    const bool controlled = !GameMenu_IsOpen(scene->menu);
    HelpPanel_Update(scene->help);
    MapPanel_Update(scene->map_panel, scene->map, scene->walker.x, scene->walker.y);
    LevelMap_OpenHouse(scene->map, scene->walker.x, scene->walker.y);

    const bool run_down = InputManager_IsKeyPressed(SDL_SCANCODE_R);
    if (run_down && !scene->run_was_down) {
        GamePanels_ToggleRunning(scene->panels);
    }
    scene->run_was_down = run_down;

    // A click that closes a panel is not meant for the map behind it, so look at the map first
    if (!scene->dead && controlled) {
        if (!Game__UpdateButtons(scene)) {
            Game__UpdateMouse(scene);
            Game__UpdateRightMouse(scene);
        }
    }
    if (controlled) {
        GamePanels_Update(scene->panels, delta);
        HeroItem        item;
        const ItemKind *dropped = GamePanels_TakeDropped(scene->panels, &item);
        if (dropped != NULL) {
            Game__Drop(scene, dropped, &item, scene->walker.x, scene->walker.y);
        }
        Game__UpdateDialog(scene, delta);
    } else {
        GamePanels_UpdateTime(scene->panels, delta);
    }
    Game__UpdateLook(scene);
    const bool         running = GamePanels_IsRunning(scene->panels);
    const SkillBonuses bonuses = GamePanels_GetBonuses(scene->panels);

    // Limit the step, the first frame after loading may take long
    const uint64_t step   = SDL_min(delta, 100);
    double         move_x = 0;
    double         move_y = 0;
    const double   speed  = HeroPace_GetSpeed(running, bonuses.walk_speed);
    if (!scene->busy) {
        Walker_Move(&scene->walker, speed * (double)step / 1000.0, &move_x, &move_y);
        Character_LookAt(scene->hero, move_x, move_y);
        const double way = hypot(move_x, move_y);
        if (way > 0) {
            scene->face_x = move_x / way;
            scene->face_y = move_y / way;
        }
    }
    // Nobody gets tired in the town
    const bool moving = hypot(move_x, move_y) > 0;
    GamePanels_UseStamina(scene->panels,
                          !moving                             ? STAMINA_USE_REST
                          : running && !Game__IsInTown(scene) ? STAMINA_USE_RUN
                                                              : STAMINA_USE_WALK,
                          step);
    if (!scene->dead) {
        Game__UpdateLevel(scene);
    }
    Population_Update(scene->population, step);
    for (int i = 0; i < WILDERNESS_MAX_PASSES; i++) {
        PathPoint   place;
        const Area *neighbor = Game__GetSeenNeighbor(scene, i, &place);
        if (neighbor != NULL) {
            Population_Update(neighbor->population, step);
            Monsters_Animate(neighbor->monsters, step);
        }
    }
    Game__UpdateFlies(scene);
    Game__UpdateDawn(scene, step);
    Game__UpdateBones(scene, step);
    scene->complaint_time -= SDL_min(scene->complaint_time, step);
    scene->title_time     -= SDL_min(scene->title_time, step);
    Game__Complain(scene, GamePanels_TakeComplaint(scene->panels));
    Loot_Update(scene->loot, step);

    // Nobody is attacked in the town
    const bool    safe   = Game__IsSafe(scene);
    const Fighter hero   = GamePanels_GetFighter(scene->panels);
    int           damage = Game__UpdateMonsters(scene, step, &hero);
    if (damage > 0) {
        GamePanels_WearArmor(scene->panels);
    }
    for (int pierced = Monsters_TakePierced(scene->monsters); pierced != NOBODY;
         pierced     = Monsters_TakePierced(scene->monsters)) {
        Game__OnKill(scene, pierced);
    }
    MonsterShot shot;
    while (Monsters_TakeShot(scene->monsters, &shot)) {
        Missiles_ShootAtHero(scene->missiles, &shot);
        Game__SendShot(scene, &shot);
    }
    AllyShot ally_shot;
    while (Monsters_TakeAllyShot(scene->monsters, &ally_shot)) {
        SkillEffects_ShootForAlly(scene->missiles, &ally_shot);
    }
    Missiles_Update(scene->missiles, step, scene->map, scene->monsters, Game__OnKill, scene);
    if (!safe) {
        int fire;
        damage += Missiles_HitHero(scene->missiles, scene->walker.x, scene->walker.y, &fire);
        damage =
            GamePanels_ReduceBlow(scene->panels, damage) + (fire > 0 ? GamePanels_ReduceFire(scene->panels, fire) : 0);
    }
    // Milliseconds are too long for exact steps, the rest is kept for the next update
    const bool walking   = !scene->busy && !scene->dead && hypot(move_x, move_y) > 0;
    scene->hero_time    += (double)step * (walking ? Game__GetPace(scene, running, speed)
                                                   : (100 + Game__GetHaste(scene, &bonuses)) / 100.0);
    const uint64_t time  = (uint64_t)scene->hero_time;
    scene->hero_time    -= (double)time;
    Character_Update(scene->hero, time);
    if (scene->dead) {
        if (Character_IsFinished(scene->hero)) {
            Character_SetMode(scene->hero, CHARACTER_MODE_DEAD);
        }
    } else {
        if (scene->dashing) {
            Game__UpdateDash(scene, step);
        } else {
            Game__UpdateFight(scene);
        }
        Game__UpdateVisit(scene);
        Game__UpdateWanted(scene);
        Game__UpdatePortal(scene, step);
        Game__HurtHero(scene, damage);
        Game__UpdateQuest(scene);
        Game__RestAncients(scene, delta);
        Game__UpdateCowPortal(scene);
        Game__UpdateHireling(scene);
        Game__UpdatePulses(scene, step);
        Game__UpdateWarp(scene); // These are last, because everything before belongs to the old area
        Game__UpdatePass(scene);
        Game__UpdateCrossing(scene);
        Game__LoadNeighbors(scene, step);
        Game__UpdateWaypoint(scene);
    }
    Game__UpdateHovered(scene);
    Game__UpdateFoeLabel(scene);

    if (!scene->busy && !scene->dead) {
        CharacterMode mode = CHARACTER_MODE_NEUTRAL;
        if (scene->walker.path != NULL) {
            mode = running ? CHARACTER_MODE_RUN : CHARACTER_MODE_WALK;
        }
        Character_SetMode(scene->hero, mode);
    }
}

void Game_Free(void **scene_ref) {
    SceneGame *scene = *((SceneGame **)scene_ref);

    SDL_RemoveEventWatch(Game__OnSystemEvent, scene);
    TouchManager_SetQuery(NULL, NULL, NULL);
    if (current_network != NULL && scene->entered != NO_AREA) {
        Session *session = Network_GetSession(current_network);
        Game__UpdateEvents(scene, session);
        Game__LeaveArea(scene, session, scene->entered);
        for (int i = 0; i < GOODBYE_STEPS && scene->asked && Session_GetState(session) == SESSION_STATE_OPEN; i++) {
            Network_Update(current_network, GOODBYE_STEP);
            Game__UpdateEvents(scene, session); // It would be lost otherwise
            SDL_Delay(GOODBYE_STEP);
        }
    }
    AudioManager_LoopSound(scene->flies_sound.path, 0);
    GamePanels_Destroy(&scene->panels);
    Dialog_Destroy(&scene->dialog);
    Walker_Stop(&scene->walker);
    Missiles_Destroy(&scene->missiles);
    DataTable_Destroy(&scene->treasures);
    DataTable_Destroy(&scene->sounds);
    free(scene->objects);
    Label_Destroy(&scene->loot_label);
    Label_Destroy(&scene->foe_label);
    Label_Destroy(&scene->name_label);
    Character_Destroy(&scene->hero);
    Character_Destroy(&scene->portal_image);
    Halo_Destroy(&scene->bones);
    for (int i = 0; i < AREA_COUNT; i++) {
        Population_Destroy(&scene->areas[i].population);
        Monsters_Destroy(&scene->areas[i].monsters);
        Loot_Destroy(&scene->areas[i].loot);
        LevelMap_Destroy(&scene->areas[i].map);
    }
    World_Destroy(&scene->world);
    Label_Destroy(&scene->level_label);
    Label_Destroy(&scene->title_label);
    Label_Destroy(&scene->help_label);
    Label_Destroy(&scene->waiting_label);
    Button_Destroy(&scene->alone_button);
    MapPanel_Destroy(&scene->map_panel);
    GameMenu_Destroy(&scene->menu);
    HelpPanel_Destroy(&scene->help);
    Lights_Destroy(&scene->lights);
    Companions_Destroy(&scene->companions);
    ChatPanel_Destroy(&scene->chat);
    AudioManager_SetTalking(false);
    Game_SetNetwork(NULL);

    free(*scene_ref);
    *scene_ref = NULL;
}
