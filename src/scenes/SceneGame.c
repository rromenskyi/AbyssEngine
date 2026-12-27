#include "SceneGame.h"
#include "../common/Combat.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/Shop.h"
#include "../common/Treasure.h"
#include "../common/Walker.h"
#include "../drawing/Character.h"
#include "../drawing/Dialog.h"
#include "../drawing/GamePanels.h"
#include "../drawing/Label.h"
#include "../drawing/LevelMap.h"
#include "../drawing/Loot.h"
#include "../drawing/Missiles.h"
#include "../drawing/Monsters.h"
#include "../drawing/Population.h"
#include "../drawing/QuestPanel.h"
#include "../managers/AudioManager.h"
#include "../managers/InputManager.h"
#include "SceneHeroList.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define VIEW_WIDTH  800
#define VIEW_HEIGHT 600
#define WALK_SPEED  7 // Subtiles per second
#define RUN_SPEED   11
#define STASH_RANGE 3 // Subtiles
#define WARP_RANGE  3
#define WARP_LIMIT  10  // The way may end a bit earlier
#define MIN_REGION  500 // Smaller places without a way out are not entered
#define SHOT_RANGE  25
#define SWING_REACH 1.5
#define LOOT_RANGE  2
#define GOLD_CODE   "gld"
#define HIT_RANGE   2.6
#define FEW_LEFT    5 // From this number on every kill in the Den of Evil is announced
#define DEN_UNIQUE  "Corpsefire"

#define PORTAL_RANGE    2 // Subtiles
#define PORTAL_DISTANCE 4 // Between a new portal and the hero
#define PORTAL_TOKEN    "tp"
#define PORTAL_MODE     "on"
#define PORTAL_SPEED    200
#define HELP_TEXT       "I: inventory. Q: quests. R: run. 1-4: potions. Shift: stand. Alt: items"

enum PortalEnd { PORTAL_IN_TOWN, PORTAL_OUTSIDE, PORTAL_END_COUNT, NO_PORTAL };

enum AreaId { AREA_ACT_1, AREA_DEN, AREA_COUNT };

// A map with everything on it. Areas stay as they are while the hero is in another one.
typedef struct Area {
    LevelMap   *map; // NULL until the hero gets there
    Population *population;
    Monsters   *monsters;
    Loot       *loot;
} Area;

typedef struct SceneGame {
    Area           areas[AREA_COUNT];
    enum AreaId    area; // The hero is in, the next four belong to it
    LevelMap      *map;
    Population    *population;
    Monsters      *monsters;
    Loot          *loot;
    Missiles      *missiles;
    DataTable     *treasures;
    uint32_t       random;
    MapObject     *objects; // The population, the monsters, the loot and the hero, sorted by depth
    size_t         object_capacity;
    Character     *hero;
    HeroLook       look;   // What the images of the hero show
    Character     *portal; // Shared by both ends, NULL until one is opened
    PathPoint      portal_cells[PORTAL_END_COUNT];
    MapPanel      *map_panel;
    enum AreaId    portal_areas[PORTAL_END_COUNT];
    bool           portal_open;
    enum PortalEnd found_portal;  // Below the mouse
    enum PortalEnd wanted_portal; // The hero is walking to
    bool           found_warp;    // The way to the other area is below the mouse
    bool           wanted_warp;
    GamePanels    *panels;
    Dialog        *dialog;
    unsigned       gossip[PERSON_COUNT]; // How often they were asked
    Label         *level_label;
    Label         *help_label;
    Label         *name_label;
    Label         *foe_label;
    Label         *loot_label;
    int            found;     // The loot below the mouse, or NO_LOOT
    int            wanted;    // The loot the hero is walking to, or NO_LOOT
    int            foe;       // The monster below the mouse, or NOBODY
    int            named_foe; // The monster the label is for, or NOBODY
    int            victim;    // The monster the hero attacks, or NOBODY
    PathPoint      victim_cell;
    bool           attacking;
    bool           shooting; // The attack is a shot
    bool           standing; // The hero attacks without walking as long as the button and Shift are held
    bool           swing;    // At least one such attack is still to come
    bool           busy;     // The hero attacks or was hit and cannot walk
    bool           dead;
    int            hovered;     // Whoever is below the mouse, or NOBODY
    int            named;       // Whoever the name label is for, or NOBODY
    int            visited;     // The stash or trader the hero is walking to, or NOBODY
    int            found_chest; // The openable object below the mouse, or NOBODY
    int            trader;      // Whoever the hero talks to or trades with, or NOBODY
    int            name_x;      // In the world
    int            name_y;
    int            level;     // Id of the level the hero is in
    Walker         walker;    // The hero, in subtiles
    PathPoint      target;    // The subtile the current path was made for
    bool           following; // The hero walks to the mouse until the button is released
    bool           mouse_was_down;
    bool           escape_was_down;
    bool           run_was_down;
    bool           tab_was_down;
} SceneGame;

static HeroSave current_hero;

DEFINE_SCENE_CALLBACKS(Game);

void Game_SetHero(const HeroSave *hero) { current_hero = *hero; }

// The same hero always gets the same map
static uint32_t Game__GetSeed(void) {
    uint32_t seed = 5381;
    for (const char *ch = current_hero.name; *ch != '\0'; ch++) {
        seed = (seed * 33) ^ (uint8_t)*ch;
    }
    return seed;
}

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

// Shows the name and plays the music of the level the hero is in
static void Game__UpdateLevel(SceneGame *scene) {
    static const struct {
        int         level;
        const char *path;
    } music[] = {
        {LEVEL_ID_ACT_1_TOWN,  MUSIC_ACT1_TOWN1},
        {LEVEL_ID_BLOOD_MOOR,  MUSIC_ACT1_WILD },
        {LEVEL_ID_DEN_OF_EVIL, MUSIC_ACT1_CAVES}
    };
    const int level = LevelMap_GetLevelAt(scene->map, scene->walker.x, scene->walker.y);
    if (level != scene->level) {
        scene->level = level;
        Label_SetText(scene->level_label, LevelMap_GetName(scene->map, level));
        GamePanels_SetInTown(scene->panels, level == LEVEL_ID_ACT_1_TOWN);
        for (size_t i = 0; i < sizeof(music) / sizeof(music[0]); i++) {
            if (music[i].level == level) {
                AudioManager_PlayMusic(music[i].path, true);
            }
        }
    }
}

// Finds the free subtile closest to the way to another area from where the hero can go on
static PathPoint Game__FindArrival(const LevelMap *map) {
    const PathPoint warp   = LevelMap_GetWarp(map);
    const PathGrid  grid   = LevelMap_GetCollision(map);
    const size_t    cells  = (size_t)grid.width * (size_t)grid.height;
    uint8_t        *closed = malloc(cells); // Everything that is blocked or too small
    PathPoint       result = warp;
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

static bool Game__LoadArea(SceneGame *scene, enum AreaId id) {
    Area          *area = &scene->areas[id];
    const uint32_t seed = Game__GetSeed();
    if (area->map != NULL) {
        return true;
    }
    area->map = id == AREA_DEN ? LevelMap_CreateDen(PALETTE_ACT_1, seed) : LevelMap_CreateAct1(PALETTE_ACT_1, seed);
    if (area->map == NULL) {
        return false;
    }
    area->population = Population_Create(area->map, PALETTE_ACT_1, seed);
    const PathPoint start =
        id == AREA_DEN ? Game__FindArrival(area->map) : Game__FindFreeSubtile(area->map, LevelMap_GetStart(area->map));
    const int level = id == AREA_DEN ? LEVEL_ID_DEN_OF_EVIL : LEVEL_ID_BLOOD_MOOR;
    area->monsters  = Monsters_Create(area->map, level, start, PALETTE_ACT_1, seed);
    if (id == AREA_DEN) {
        Monsters_AddUnique(area->monsters, DEN_UNIQUE, start);
    }
    area->loot = Loot_Create(area->map, PALETTE_ACT_1);
    return true;
}

// Forgets everything the hero was going to do, all of it belongs to the current area
static void Game__ForgetGoals(SceneGame *scene) {
    scene->visited       = NOBODY;
    scene->wanted        = NO_LOOT;
    scene->wanted_portal = NO_PORTAL;
    scene->wanted_warp   = false;
    scene->victim        = NOBODY;
    scene->swing         = false;
}

static void Game__UseArea(SceneGame *scene, enum AreaId id) {
    const Area *area  = &scene->areas[id];
    scene->area       = id;
    scene->map        = area->map;
    scene->population = area->population;
    scene->monsters   = area->monsters;
    scene->loot       = area->loot;
    Game__ForgetGoals(scene);
    scene->hovered      = NOBODY;
    scene->named        = NOBODY;
    scene->trader       = NOBODY;
    scene->foe          = NOBODY;
    scene->named_foe    = NOBODY;
    scene->found        = NO_LOOT;
    scene->found_portal = NO_PORTAL;
    scene->found_warp   = false;
    scene->following    = false; // The mouse points to something else now
    scene->standing     = false;
    Missiles_Clear(scene->missiles);
}

void *Game_Create(void) {
    SceneGame *result = calloc(1, sizeof(SceneGame));
    FAIL_IF_NULL(result);
    result->escape_was_down = true;
    result->run_was_down    = true;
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
    result->wanted_portal   = NO_PORTAL;
    result->found_chest     = NOBODY;

    result->level_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->level_label, LABEL_ALIGN_END, LABEL_ALIGN_BEGIN);
    result->help_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->help_label, LABEL_ALIGN_BEGIN, LABEL_ALIGN_BEGIN);

    result->name_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->name_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_END);

    result->foe_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->foe_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);

    result->loot_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->loot_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_END);

    if (Game__LoadArea(result, AREA_ACT_1)) {
        result->panels = GamePanels_Create(&current_hero, PALETTE_ACT_1);
        result->look   = GamePanels_GetLook(result->panels);
        result->hero   = Character_CreateHero(current_hero.hero_class, &result->look, PALETTE_ACT_1);
    }
    if (result->hero == NULL) {
        GamePanels_Destroy(&result->panels);
        Label_SetText(result->help_label, "The game could not be loaded. Esc: exit");
        return result;
    }

    result->dialog   = Dialog_Create();
    result->missiles = Missiles_Create(PALETTE_ACT_1);
    Game__UseArea(result, AREA_ACT_1);
    result->random = Game__GetSeed() ^ (uint32_t)time(NULL); // Other loot in every game
    size_t   size;
    uint8_t *data     = FileManager_ReadFile(TABLE_TREASURE, &size);
    result->treasures = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(result->treasures);
    free(data);
    Game__SetHeroPosition(result, Game__FindFreeSubtile(result->map, LevelMap_GetStart(result->map)));
    Label_SetText(result->help_label, HELP_TEXT);

    result->map_panel = MapPanel_Create(PALETTE_ACT_1);

    Game__UpdateLevel(result);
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

static void Game__DrawHero(void *context, int screen_x, int screen_y) { Character_Draw(context, screen_x, screen_y); }

static SDL_Texture *portal_fallback_texture = NULL;
static int          portal_fallback_size    = 48;

// A simple glowing blue ring when the portal animation file is missing from the MPQ
static void Game__CreatePortalFallback(void) {
    if (portal_fallback_texture != NULL) {
        return;
    }
    uint32_t *pixels = calloc((size_t)portal_fallback_size * (size_t)portal_fallback_size, sizeof(uint32_t));
    FAIL_IF_NULL(pixels);
    const int cx = portal_fallback_size / 2;
    const int cy = portal_fallback_size / 2;
    const int r  = portal_fallback_size / 3;
    for (int y = 0; y < portal_fallback_size; y++) {
        for (int x = 0; x < portal_fallback_size; x++) {
            const double d = hypot(x - cx, y - cy);
            if (d < r) {
                const uint8_t alpha = (uint8_t)(255.0 * (1.0 - d / (double)r) * 0.8);
                pixels[(size_t)y * (size_t)portal_fallback_size + (size_t)x] =
                    (0xFFu << 24) | (0x00u << 16) | (0x80u << 8) | alpha;
            }
        }
    }
    portal_fallback_texture = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC,
                                                portal_fallback_size, portal_fallback_size);
    if (portal_fallback_texture != NULL) {
        SDL_UpdateTexture(portal_fallback_texture, NULL, pixels, portal_fallback_size * (int)sizeof(uint32_t));
        SDL_SetTextureBlendMode(portal_fallback_texture, SDL_BLENDMODE_BLEND);
    }
    free(pixels);
}

static void Game__DrawPortal(void *context, int screen_x, int screen_y) {
    Character *character = (Character *)context;
    if (character != NULL) {
        Character_Draw(character, screen_x, screen_y);
        return;
    }
    Game__CreatePortalFallback();
    if (portal_fallback_texture != NULL) {
        const SDL_Rect dest = {screen_x - portal_fallback_size / 2, screen_y - portal_fallback_size / 2,
                               portal_fallback_size, portal_fallback_size};
        SDL_SetTextureColorMod(portal_fallback_texture, 0, 0x80, 0xFF);
        SDL_RenderCopy(sdl_renderer, portal_fallback_texture, NULL, &dest);
    }
}

static int Game__CompareDepth(const void *left, const void *right) {
    const MapObject *a          = left;
    const MapObject *b          = right;
    const double     difference = (a->x + a->y) - (b->x + b->y);
    return (difference > 0) - (difference < 0);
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
    SDL_RenderFillRect(sdl_renderer, &back);
    SDL_SetRenderDrawColor(sdl_renderer, 0x90, 0x10, 0x10, 0xC0);
    SDL_RenderFillRect(sdl_renderer, &life);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
    Label_Draw(scene->foe_label, VIEW_WIDTH / 2, back.y + 2);
}

static void Game__DrawLootName(const SceneGame *scene, int index, int camera_x, int camera_y) {
    const PathPoint cell = Loot_GetCell(scene->loot, index);
    const ItemKind *kind = Loot_GetKind(scene->loot, index);
    double          x;
    double          y;
    char            text[80];
    LevelMap_SubtileToWorld(cell.x + 0.5, cell.y + 0.5, &x, &y);
    x -= camera_x;
    y -= camera_y;
    if (x < 0 || x >= VIEW_WIDTH || y < 0 || y >= VIEW_HEIGHT) {
        return;
    }
    if (strcmp(kind->code, GOLD_CODE) == 0) {
        snprintf(text, sizeof(text), "%d Gold", Loot_GetQuantity(scene->loot, index));
    } else {
        snprintf(text, sizeof(text), "%s", kind->name);
    }
    Label_SetText(scene->loot_label, text);
    Label_Draw(scene->loot_label, (int)x, (int)y - 30);
}

// All names are shown while Alt is held
static void Game__DrawLootNames(const SceneGame *scene, int camera_x, int camera_y) {
    const bool all = InputManager_IsKeyPressed(SDL_SCANCODE_LALT) || InputManager_IsKeyPressed(SDL_SCANCODE_RALT);
    for (int i = 0; all && i < (int)Loot_GetCount(scene->loot); i++) {
        Game__DrawLootName(scene, i, camera_x, camera_y);
    }
    if (!all && scene->found != NO_LOOT) {
        Game__DrawLootName(scene, scene->found, camera_x, camera_y);
    }
}

static void Game__DrawPortalName(const SceneGame *scene, int camera_x, int camera_y) {
    if (scene->found_portal == NO_PORTAL) {
        return;
    }
    const PathPoint cell = scene->portal_cells[scene->found_portal];
    double          x;
    double          y;
    LevelMap_SubtileToWorld(cell.x + 0.5, cell.y + 0.5, &x, &y);
    const char *outside = scene->portal_areas[PORTAL_OUTSIDE] == AREA_DEN ? "Den of Evil" : "Blood Moor";
    Label_SetText(scene->loot_label, scene->found_portal == PORTAL_IN_TOWN ? outside : "Rogue Encampment");
    Label_Draw(scene->loot_label, (int)x - camera_x, (int)y - camera_y + Character_GetBounds(scene->portal).y - 5);
}

static void Game__DrawWarpName(const SceneGame *scene, int camera_x, int camera_y) {
    if (scene->found_warp) {
        const SDL_Rect bounds = LevelMap_GetWarpBounds(scene->map);
        Label_SetText(scene->loot_label, scene->area == AREA_DEN ? "Blood Moor" : "Den of Evil");
        Label_Draw(scene->loot_label, bounds.x + (bounds.w / 2) - camera_x, SDL_max(bounds.y - camera_y, 30));
    }
}

static bool Game__IsPortalHere(const SceneGame *scene, int end) {
    return scene->portal_open && scene->portal_areas[end] == scene->area;
}

void Game_Render(void *scene_ref) {
    SceneGame *scene = (SceneGame *)scene_ref;

    if (scene->map != NULL) {
        const size_t people = Population_GetCount(scene->population);
        const size_t alive  = people + Monsters_GetCount(scene->monsters);
        const size_t items  = alive + Loot_GetCount(scene->loot);
        size_t       count  = items + Missiles_GetCount(scene->missiles);
        if (count + PORTAL_END_COUNT + 1 > scene->object_capacity) {
            scene->object_capacity = (count + PORTAL_END_COUNT + 1) * 2;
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
        for (int i = 0; i < PORTAL_END_COUNT; i++) {
            if (!Game__IsPortalHere(scene, i)) {
                continue;
            }
            const PathPoint cell    = scene->portal_cells[i];
            scene->objects[count++] = (MapObject){cell.x + 0.5, cell.y + 0.5, Game__DrawPortal, scene->portal, false};
        }
        scene->objects[count++] = (MapObject){scene->walker.x, scene->walker.y, Game__DrawHero, scene->hero, false};
        qsort(scene->objects, count, sizeof(MapObject), Game__CompareDepth);
        Game__GetCamera(scene, &x, &y);
        LevelMap_Draw(scene->map, x, y, VIEW_WIDTH, VIEW_HEIGHT, scene->objects, count);
        if (scene->hovered != NOBODY) {
            Label_Draw(scene->name_label, scene->name_x - x, scene->name_y - y - 5);
        }
        Game__DrawLootNames(scene, x, y);
        Game__DrawPortalName(scene, x, y);
        Game__DrawWarpName(scene, x, y);
        Game__DrawFoe(scene);
        if (MapPanel_Draw(scene->map_panel, scene->map)) {
            return;
        }
    }
    Label_Draw(scene->level_label, VIEW_WIDTH - 10, 10);
    Label_Draw(scene->help_label, 10, 10);
    if (scene->panels != NULL) {
        GamePanels_Draw(scene->panels);
    }
    if (scene->dialog != NULL) {
        Dialog_Draw(scene->dialog);
    }
}

// Returns the position on the ground below the mouse, in subtiles
static void Game__GetMouseSubtile(const SceneGame *scene, double *x, double *y) {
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

static enum PortalEnd Game__FindPortalAt(const SceneGame *scene, int world_x, int world_y) {
    for (int i = 0; i < PORTAL_END_COUNT; i++) {
        if (!Game__IsPortalHere(scene, i)) {
            continue;
        }
        double x;
        double y;
        LevelMap_SubtileToWorld(scene->portal_cells[i].x + 0.5, scene->portal_cells[i].y + 0.5, &x, &y);
        SDL_Rect        bounds  = Character_GetBounds(scene->portal);
        const SDL_Point point   = {world_x, world_y};
        bounds.x               += (int)floor(x);
        bounds.y               += (int)floor(y);
        if (SDL_PointInRect(&point, &bounds)) {
            return (enum PortalEnd)i;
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
    scene->found_warp   = false;
    scene->found_chest  = NOBODY;
    if (Dialog_IsOpen(scene->dialog) || GamePanels_IsMouseOver(scene->panels)) {
        scene->hovered = NOBODY;
        return;
    }
    InputManager_GetMousePosition(&mouse_x, &mouse_y);
    Game__GetCamera(scene, &camera_x, &camera_y);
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
    const SDL_Point point  = {camera_x + mouse_x, camera_y + mouse_y};
    const SDL_Rect  bounds = LevelMap_GetWarpBounds(scene->map);
    scene->found_warp      = SDL_PointInRect(&point, &bounds);
    if (scene->found_warp) {
        scene->hovered = NOBODY;
        return;
    }
    const int found =
        Population_FindAt(scene->population, camera_x + mouse_x, camera_y + mouse_y, &scene->name_x, &scene->name_y);
    if (found != NOBODY && Population_IsOpenable(scene->population, found)) {
        // Chests are opened by clicking, not by walking onto them
        scene->found_chest = found;
        Label_SetText(scene->name_label, "Chest");
        scene->named = found;
    } else if (found != NOBODY) {
        scene->hovered = found;
        if (found != scene->named) {
            Label_SetText(scene->name_label, Population_GetName(scene->population, found));
            scene->named = found;
        }
    }
    if (scene->hovered == NOBODY && scene->found_chest == NOBODY) {
        // Objects are only checked when nothing else is below the mouse
        for (size_t i = 0; i < Population_GetCount(scene->population); i++) {
            double x;
            double y;
            LevelMap_SubtileToWorld(Population_GetSubtile(scene->population, (int)i).x,
                                    Population_GetSubtile(scene->population, (int)i).y, &x, &y);
            // Skip stash - it should be in hovered, not found_chest
            if (Population_IsStash(scene->population, (int)i)) {
                continue;
            }
            if (!Population_IsOpenable(scene->population, (int)i) || Population_IsOpened(scene->population, (int)i) ||
                fabs(x - (camera_x + mouse_x)) > 40 || fabs(y - (camera_y + mouse_y)) > 40) {
                continue;
            }
            scene->found_chest = (int)i;
            Label_SetText(scene->name_label, "Chest");
            scene->named = scene->found_chest;
            break;
        }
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
    return Conversation_FindPerson(Population_GetName(scene->population, index));
}

static void Game__OpenDialog(SceneGame *scene, int index) {
    const Person person = Game__GetPerson(scene, index);
    unsigned choices = (1U << DIALOG_CHOICE_INTRODUCTION) | (1U << DIALOG_CHOICE_GOSSIP) | (1U << DIALOG_CHOICE_LEAVE);
    SpokenLine line;
    if (Conversation_GetDenLine(person, GamePanels_GetDenQuest(scene->panels), &line)) {
        choices |= 1U << DIALOG_CHOICE_QUEST;
    }
    if (Game__GetTrader(scene, index) != NO_TRADER) {
        choices |= 1U << DIALOG_CHOICE_TRADE;
    }
    scene->trader = index;
    Dialog_Open(scene->dialog, Conversation_GetName(person), choices);
}

static void Game__UpdateDialog(SceneGame *scene, uint64_t delta) {
    if (scene->dead || GamePanels_IsOpen(scene->panels)) {
        Dialog_Close(scene->dialog);
    }
    const DialogChoice choice = Dialog_Update(scene->dialog, delta);
    if (choice == NO_DIALOG_CHOICE || scene->trader == NOBODY) {
        return;
    }
    const int      index  = scene->trader;
    const Person   person = Game__GetPerson(scene, index);
    const DenQuest quest  = GamePanels_GetDenQuest(scene->panels);
    SpokenLine     line;
    switch (choice) {
    case DIALOG_CHOICE_QUEST:
        if (!Conversation_GetDenLine(person, quest, &line)) {
            return;
        }
        GamePanels_SetDenQuest(scene->panels, Conversation_AdvanceDen(person, quest));
        break;
    case DIALOG_CHOICE_INTRODUCTION:
        line = Conversation_GetIntroduction(person, current_hero.hero_class);
        break;
    case DIALOG_CHOICE_GOSSIP:
        line = Conversation_GetGossip(person, current_hero.hero_class, scene->gossip[person]++);
        break;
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

// Lets the hero say something about the Den of Evil
static void Game__CommentDen(const SceneGame *scene, const char *event) {
    char sound[64];
    snprintf(sound, sizeof(sound), "ESOUND_%s_ACT1_%s_DEN", HeroClass_GetName(current_hero.hero_class), event);
    for (char *ch = sound; *ch != '\0'; ch++) {
        *ch = (char)toupper((unsigned char)*ch);
    }
    Dialog_PlayVoice(scene->dialog, sound);
}

static void Game__UpdateQuest(SceneGame *scene) {
    if (scene->areas[AREA_DEN].monsters != NULL) {
        GamePanels_SetMonstersLeft(scene->panels, Monsters_CountAlive(scene->areas[AREA_DEN].monsters));
    }
    if (scene->area == AREA_DEN && GamePanels_GetDenQuest(scene->panels) == DEN_QUEST_GIVEN) {
        GamePanels_SetDenQuest(scene->panels, DEN_QUEST_ENTERED);
        Game__CommentDen(scene, "FIND");
    }
}

// The cave may also be cleared by heroes who did not talk to Akara before
static void Game__CountDenKill(SceneGame *scene) {
    const int left = Monsters_CountAlive(scene->monsters);
    if (scene->area != AREA_DEN || GamePanels_GetDenQuest(scene->panels) >= DEN_QUEST_CLEARED || left > FEW_LEFT) {
        return;
    }
    char text[128];
    if (left > 0) {
        QuestPanel_DescribeMonsters(left, text, sizeof(text));
        GamePanels_ShowMessage(scene->panels, text);
        return;
    }
    GamePanels_SetDenQuest(scene->panels, DEN_QUEST_CLEARED);
    GamePanels_ShowMessage(scene->panels, "The Den of Evil is cleared. Return to Akara for a reward");
    Game__CommentDen(scene, "COMPLETE");
}

static void Game__Visit(SceneGame *scene, int index) {
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    scene->target       = Population_GetSubtile(scene->population, index);
    scene->visited      = index;
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// Opens a chest and drops its loot on the ground
static void Game__OpenChest(SceneGame *scene, int index) {
    // Stash in town is not a chest - it should open the stash panel, not drop loot
    if (Population_IsStash(scene->population, index)) {
        Game__Visit(scene, index);
        return;
    }

    if (Population_IsOpened(scene->population, index)) {
        GamePanels_ShowMessage(scene->panels, "The chest is empty");
        return;
    }
    Population_Open(scene->population, index);

    const PathPoint cell = Population_GetSubtile(scene->population, index);
    double          x;
    double          y;
    LevelMap_SubtileToWorld(cell.x + 0.5, cell.y + 0.5, &x, &y);

    // Chests use the same treasure classes as monsters; gold scales with the zone level
    const int    zone_level = scene->area == AREA_DEN ? LEVEL_ID_DEN_OF_EVIL : LEVEL_ID_BLOOD_MOOR;
    TreasureDrop drops[TREASURE_DROPS_MAX];
    const int    count = Treasure_RollEx(scene->treasures, "chest", zone_level, &scene->random, drops);
    for (int i = 0; i < count; i++) {
        const ItemKind *kind = ItemTable_Pick(GamePanels_GetItemTable(scene->panels), drops[i].code, &scene->random);
        if (kind == NULL) {
            LOG_WARN("Unknown chest loot '%s'", drops[i].code);
            continue;
        }
        const int quantity = strcmp(kind->code, GOLD_CODE) == 0
                                 ? Treasure_RollGold(1, drops[i].multiplier, &scene->random)
                                 : kind->stack_size;
        Loot_Drop(scene->loot, kind, quantity, x, y);
    }
    char text[64];
    snprintf(text, sizeof(text), "The chest gave %s", count == 0 ? "nothing" : "loot");
    GamePanels_ShowMessage(scene->panels, text);
}

// Opens the stash or starts to talk as soon as the hero is close to it
static void Game__UpdateVisit(SceneGame *scene) {
    if (scene->trader != NOBODY) {
        if (GamePanels_IsTrading(scene->panels) || Dialog_IsOpen(scene->dialog)) {
            Population_Hold(scene->population, scene->trader, scene->walker.x, scene->walker.y);
        } else {
            scene->trader = NOBODY;
        }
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
    const bool      in_range = (x * x) + (y * y) <= STASH_RANGE * STASH_RANGE;
    if (in_range) {
        Walker_Stop(&scene->walker);
        Character_LookAt(scene->hero, x, y);
        if (person != NO_PERSON) {
            const SpokenLine greeting = Conversation_GetGreeting(person);
            GamePanels_Close(scene->panels);
            Game__OpenDialog(scene, scene->visited);
            Dialog_PlayVoice(scene->dialog, greeting.sound);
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

static void Game__TakeLoot(SceneGame *scene, int index) {
    const ItemKind *kind     = Loot_GetKind(scene->loot, index);
    const int       quantity = Loot_GetQuantity(scene->loot, index);
    if (strcmp(kind->code, GOLD_CODE) == 0) {
        const int left = quantity - GamePanels_AddGold(scene->panels, quantity);
        if (left > 0) {
            Loot_SetQuantity(scene->loot, index, left);
            return;
        }
    } else if (!GamePanels_PickUp(scene->panels, kind, quantity)) {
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

// Connects the place of the hero with the town. An older portal disappears.
static void Game__OpenPortal(SceneGame *scene) {
    if (scene->portal == NULL) {
        scene->portal = Character_CreateObject(PORTAL_TOKEN, PORTAL_MODE, 0, PORTAL_SPEED, PALETTE_ACT_1);
        if (scene->portal == NULL) {
            // No portal animation in the MPQ? Draw a glowing ring instead.
            scene->portal = Character_CreateObject(PORTAL_TOKEN, PORTAL_MODE, 0, PORTAL_SPEED, PALETTE_ACT_1);
        }
    }
    AudioManager_PlaySound("/data/global/sfx/townportal.wav", 0.6f);
    const PathPoint hero                = {(int)floor(scene->walker.x), (int)floor(scene->walker.y)};
    const LevelMap *town                = scene->areas[AREA_ACT_1].map;
    const PathPoint start               = Game__FindFreeSubtile(town, LevelMap_GetStart(town));
    scene->portal_cells[PORTAL_IN_TOWN] = Game__FindPortalPlace(town, start);
    scene->portal_areas[PORTAL_IN_TOWN] = AREA_ACT_1;
    scene->portal_areas[PORTAL_OUTSIDE] = scene->area;
    scene->portal_cells[PORTAL_OUTSIDE] = Game__FindPortalPlace(scene->map, hero);
    scene->portal_open                  = true;
    scene->wanted_portal                = NO_PORTAL;
}

static void Game__GoToPortal(SceneGame *scene, enum PortalEnd end) {
    const PathGrid grid  = LevelMap_GetCollision(scene->map);
    scene->wanted_portal = end;
    scene->target        = scene->portal_cells[end];
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// Goes through the portal as soon as the hero is close to it. The way back closes it.
static void Game__UpdatePortal(SceneGame *scene, uint64_t delta) {
    if (GamePanels_TakePortal(scene->panels)) {
        Game__OpenPortal(scene);
    }
    if (scene->portal_open) {
        Character_Update(scene->portal, delta);
    }
    if (scene->wanted_portal == NO_PORTAL || scene->busy) {
        return;
    }
    const enum PortalEnd end  = scene->wanted_portal;
    const PathPoint      cell = scene->portal_cells[end];
    if (hypot(cell.x + 0.5 - scene->walker.x, cell.y + 0.5 - scene->walker.y) <= PORTAL_RANGE) {
        const enum PortalEnd other = end == PORTAL_IN_TOWN ? PORTAL_OUTSIDE : PORTAL_IN_TOWN;
        AudioManager_PlaySound("/data/global/sfx/townportal.wav", 0.6f);
        Game__UseArea(scene, scene->portal_areas[other]);
        Game__SetHeroPosition(scene, scene->portal_cells[other]);
        scene->portal_open   = end != PORTAL_IN_TOWN;
        scene->wanted_portal = NO_PORTAL;
        Game__UpdateLevel(scene);
    } else if (scene->walker.path == NULL) {
        scene->wanted_portal = NO_PORTAL;
        scene->target        = (PathPoint){-1, -1};
    }
}

static void Game__GoToWarp(SceneGame *scene) {
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    scene->wanted_warp  = true;
    scene->target       = LevelMap_GetWarp(scene->map);
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// Enters or leaves the cave as soon as the hero is close to its entrance
static void Game__UpdateWarp(SceneGame *scene) {
    if (!scene->wanted_warp || scene->busy) {
        return;
    }
    const PathPoint warp     = LevelMap_GetWarp(scene->map);
    const double    distance = hypot(warp.x + 0.5 - scene->walker.x, warp.y + 0.5 - scene->walker.y);
    if (distance > WARP_RANGE && scene->walker.path != NULL) {
        return;
    }
    scene->wanted_warp = false;
    scene->target      = (PathPoint){-1, -1};
    if (distance > WARP_LIMIT) {
        return;
    }
    const enum AreaId other = scene->area == AREA_DEN ? AREA_ACT_1 : AREA_DEN;
    if (!Game__LoadArea(scene, other)) {
        GamePanels_ShowMessage(scene->panels, "The cave could not be loaded");
        return;
    }
    Game__UseArea(scene, other);
    Game__SetHeroPosition(scene, Game__FindArrival(scene->map));
    Game__UpdateLevel(scene);
}

// Loads other images after the equipment was changed
static void Game__UpdateLook(SceneGame *scene) {
    const HeroLook look = GamePanels_GetLook(scene->panels);
    if (memcmp(&look, &scene->look, sizeof(look)) == 0) {
        return;
    }
    scene->look     = look;
    Character *hero = Character_CreateHero(current_hero.hero_class, &look, PALETTE_ACT_1);
    if (hero != NULL) {
        Character_CopyState(hero, scene->hero);
        Character_Destroy(&scene->hero);
        scene->hero = hero;
    }
}

// What a monster leaves behind
static void Game__DropTreasure(SceneGame *scene, int monster) {
    TreasureDrop drops[TREASURE_DROPS_MAX];
    const int    count = Treasure_RollEx(scene->treasures, Monsters_GetTreasure(scene->monsters, monster),
                                         Monsters_GetLevel(scene->monsters, monster), &scene->random, drops);
    double       x;
    double       y;
    Monsters_GetPosition(scene->monsters, monster, &x, &y);
    for (int i = 0; i < count; i++) {
        const ItemKind *kind = ItemTable_Pick(GamePanels_GetItemTable(scene->panels), drops[i].code, &scene->random);
        if (kind == NULL) {
            LOG_WARN("Unknown treasure '%s'", drops[i].code);
            continue;
        }
        const int quantity =
            strcmp(kind->code, GOLD_CODE) == 0
                ? Treasure_RollGold(Monsters_GetLevel(scene->monsters, monster), drops[i].multiplier, &scene->random)
                : kind->stack_size;
        Loot_Drop(scene->loot, kind, quantity, x, y);
    }
}

static void Game__OnKill(void *context, int monster) {
    SceneGame *scene = context;
    Game__DropTreasure(scene, monster);
    GamePanels_AddExperience(scene->panels, Monsters_GetExperience(scene->monsters, monster),
                             Monsters_GetLevel(scene->monsters, monster));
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
        int             quantity = 0;
        const ItemKind *dropped  = GamePanels_TakeHeld(scene->panels, &quantity);
        Game__ForgetGoals(scene);
        scene->victim = dropped == NULL && !shift ? scene->foe : NOBODY;
        if (dropped != NULL) {
            Loot_Drop(scene->loot, dropped, quantity, scene->walker.x, scene->walker.y);
        } else if (scene->found_chest != NOBODY && !Population_IsStash(scene->population, scene->found_chest)) {
            Game__OpenChest(scene, scene->found_chest);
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
        } else if (scene->found_warp) {
            Game__GoToWarp(scene);
        } else if (scene->hovered != NOBODY && (Population_IsStash(scene->population, scene->hovered) ||
                                                Game__GetPerson(scene, scene->hovered) != NO_PERSON)) {
            Game__Visit(scene, scene->hovered);
        } else if (scene->hovered != NOBODY) {
            char text[80];
            snprintf(text, sizeof(text), "%s: talking is not implemented yet",
                     Population_GetName(scene->population, scene->hovered));
            GamePanels_ShowMessage(scene->panels, text);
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

static void Game__StartAttack(SceneGame *scene, bool shooting) {
    if (!shooting && GamePanels_GetShot(scene->panels) == SHOT_EMPTY) {
        GamePanels_ExplainEmpty(scene->panels);
    }
    double x;
    double y;
    Game__GetAim(scene, &x, &y);
    Character_LookAt(scene->hero, x, y);
    Game__PlayHero(scene, CHARACTER_MODE_ATTACK);
    scene->attacking = true;
    scene->shooting  = shooting;
    scene->swing     = false;
}

// The moment in which an attack hits or an arrow leaves the bow
static void Game__FinishAttack(SceneGame *scene) {
    const Fighter hero = GamePanels_GetFighter(scene->panels); // Before the last arrow is gone
    double        x;
    double        y;
    Game__GetAim(scene, &x, &y);
    if (scene->shooting) {
        const Shot shot = GamePanels_TakeShot(scene->panels);
        if (shot > SHOT_EMPTY) {
            Character_LookAt(scene->hero, x, y);
            Hit shot_hit = {.fighter = hero, .weapon = true};
            Missiles_Shoot(scene->missiles, shot == SHOT_BOLT ? MISSILE_BOLT : MISSILE_ARROW, 1, 0, &shot_hit,
                           scene->walker.x, scene->walker.y, x, y);
        }
        return;
    }
    const double distance = hypot(x, y);
    int          target   = scene->victim != NOBODY ? scene->victim : scene->foe;
    if (target == NOBODY || (scene->victim == NOBODY && distance > HIT_RANGE)) {
        // Whoever stands in the way
        const double reach = distance > 0 ? SWING_REACH / distance : 0;
        target = Monsters_FindNear(scene->monsters, scene->walker.x + (x * reach), scene->walker.y + (y * reach),
                                   SWING_REACH);
    }
    if (target == NOBODY) {
        return;
    }
    const PathGrid grid = LevelMap_GetCover(scene->map);
    Monsters_GetPosition(scene->monsters, target, &x, &y);
    if (hypot(x - scene->walker.x, y - scene->walker.y) <= HIT_RANGE + 1 &&
        Walker_IsWayFree(&scene->walker, &grid, (PathPoint){(int)floor(x), (int)floor(y)})) {
        double damage = Monsters_Hit(scene->monsters, target, &(Hit){.fighter = hero, .weapon = true, .critical = 0});
        if (damage > 0 && !Monsters_IsAlive(scene->monsters, target)) {
            Game__OnKill(scene, target);
        }
    }
}

// Attacks towards the mouse without walking. Nobody fights in the town.
static void Game__AttackInPlace(SceneGame *scene) {
    if (scene->level == LEVEL_ID_ACT_1_TOWN) {
        double x;
        double y;
        Game__GetAim(scene, &x, &y);
        Character_LookAt(scene->hero, x, y);
        scene->swing = false;
        return;
    }
    Game__StartAttack(scene, GamePanels_GetShot(scene->panels) > SHOT_EMPTY);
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
        if (scene->attacking && !scene->mouse_was_down) {
            scene->victim = NOBODY;
        }
        scene->attacking = false;
    }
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
    const bool      shoot = distance <= SHOT_RANGE && scene->level != LEVEL_ID_ACT_1_TOWN &&
                       Walker_IsWayFree(&scene->walker, &cover, cell) && GamePanels_GetShot(scene->panels) > SHOT_EMPTY;
    if (shoot || (distance <= HIT_RANGE && Walker_IsWayFree(&scene->walker, &grid, cell))) {
        Game__StartAttack(scene, shoot);
    } else if (cell.x != scene->victim_cell.x || cell.y != scene->victim_cell.y) {
        scene->victim_cell = cell;
        Walker_GoTo(&scene->walker, &grid, cell);
    } else if (scene->walker.path == NULL) {
        scene->victim = NOBODY; // It cannot be reached
    }
}

static void Game__HurtHero(SceneGame *scene, int damage) {
    if (damage == 0 || scene->dead) {
        return;
    }
    GamePanels_TakeDamage(scene->panels, damage);
    if (GamePanels_IsDead(scene->panels)) {
        scene->dead      = true;
        scene->attacking = false;
        scene->following = false;
        scene->standing  = false;
        Game__ForgetGoals(scene);
        Game__PlayHero(scene, CHARACTER_MODE_DEATH);
        Label_SetText(scene->help_label, "You have died. Esc: return to the town");
    } else if (Combat_IsStaggering(damage, GamePanels_GetMaxLife(scene->panels))) {
        scene->attacking = false;
        Game__PlayHero(scene, CHARACTER_MODE_GET_HIT);
    }
}

static void Game__ReviveHero(SceneGame *scene) {
    scene->dead = false;
    scene->busy = false;
    GamePanels_Revive(scene->panels);
    Character_SetMode(scene->hero, CHARACTER_MODE_NEUTRAL);
    Game__UseArea(scene, AREA_ACT_1);
    Game__SetHeroPosition(scene, Game__FindFreeSubtile(scene->map, LevelMap_GetStart(scene->map)));
    Label_SetText(scene->help_label, HELP_TEXT);
}

void Game_Update(void *scene_ref, uint64_t delta) {
    SceneGame *scene = (SceneGame *)scene_ref;

    const bool escape_down = InputManager_IsKeyPressed(SDL_SCANCODE_ESCAPE);
    const bool escape_hit  = escape_down && !scene->escape_was_down;
    scene->escape_was_down = escape_down;

    MapPanel_Update(scene->map_panel, scene->map, scene->walker.x, scene->walker.y);

    const bool tab_down = InputManager_IsKeyPressed(SDL_SCANCODE_TAB);
    if (tab_down && !scene->tab_was_down) {
        MapPanel_Toggle(scene->map_panel);
    }
    scene->tab_was_down = tab_down;
    const bool talked   = escape_hit && scene->dialog != NULL && Dialog_GoBack(scene->dialog);
    if (escape_hit && !talked && (scene->panels == NULL || !GamePanels_Close(scene->panels))) {
        if (scene->dead) {
            Game__ReviveHero(scene);
        } else {
            Scene_Set(SCENE_REF(HeroList));
            return;
        }
    }
    if (scene->map == NULL) {
        return;
    }

    const bool run_down = InputManager_IsKeyPressed(SDL_SCANCODE_R);
    if (run_down && !scene->run_was_down) {
        GamePanels_ToggleRunning(scene->panels);
    }
    scene->run_was_down = run_down;

    // A click that closes a panel is not meant for the map behind it, so look at the map first
    if (!scene->dead) {
        Game__UpdateMouse(scene);
    }
    GamePanels_Update(scene->panels, delta);
    Game__UpdateDialog(scene, delta);
    Game__UpdateLook(scene);
    const bool running = GamePanels_IsRunning(scene->panels);

    // Limit the step, the first frame after loading may take long
    const uint64_t step   = SDL_min(delta, 100);
    double         move_x = 0;
    double         move_y = 0;
    if (!scene->busy) {
        Walker_Move(&scene->walker, (running ? RUN_SPEED : WALK_SPEED) * (double)step / 1000.0, &move_x, &move_y);
        Character_LookAt(scene->hero, move_x, move_y);
    }
    if (!scene->dead) {
        Game__UpdateLevel(scene);
    }
    Population_Update(scene->population, step);
    Loot_Update(scene->loot, step);

    // Nobody is attacked in the town
    const bool    safe = scene->dead || scene->level == LEVEL_ID_ACT_1_TOWN;
    const Fighter hero = GamePanels_GetFighter(scene->panels);
    const int damage   = Monsters_Update(scene->monsters, step, safe ? NULL : &hero, scene->walker.x, scene->walker.y);
    Missiles_Update(scene->missiles, step, scene->map, scene->monsters, Game__OnKill, scene);
    Character_Update(scene->hero, step);
    if (scene->dead) {
        if (Character_IsFinished(scene->hero)) {
            Character_SetMode(scene->hero, CHARACTER_MODE_DEAD);
        }
    } else {
        Game__UpdateFight(scene);
        Game__UpdateVisit(scene);
        Game__UpdateWanted(scene);
        Game__UpdatePortal(scene, step);
        Game__HurtHero(scene, damage);
        Game__UpdateQuest(scene);
        Game__UpdateWarp(scene); // Last, because everything before belongs to the old area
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

    GamePanels_Destroy(&scene->panels);
    Dialog_Destroy(&scene->dialog);
    Walker_Stop(&scene->walker);
    Missiles_Destroy(&scene->missiles);
    DataTable_Destroy(&scene->treasures);
    free(scene->objects);
    Label_Destroy(&scene->loot_label);
    Label_Destroy(&scene->foe_label);
    Label_Destroy(&scene->name_label);
    Character_Destroy(&scene->hero);
    Character_Destroy(&scene->portal);
    for (int i = 0; i < AREA_COUNT; i++) {
        Population_Destroy(&scene->areas[i].population);
        Monsters_Destroy(&scene->areas[i].monsters);
        Loot_Destroy(&scene->areas[i].loot);
        LevelMap_Destroy(&scene->areas[i].map);
    }
    Label_Destroy(&scene->level_label);
    Label_Destroy(&scene->help_label);
    MapPanel_Destroy(&scene->map_panel);

    free(*scene_ref);
    *scene_ref = NULL;
}
