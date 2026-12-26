#include "SceneGame.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/Walker.h"
#include "../drawing/Character.h"
#include "../drawing/GamePanels.h"
#include "../drawing/Label.h"
#include "../drawing/LevelMap.h"
#include "../drawing/Monsters.h"
#include "../drawing/Population.h"
#include "../managers/AudioManager.h"
#include "../managers/InputManager.h"
#include "SceneHeroList.h"
#include <math.h>
#include <stdlib.h>

#define VIEW_WIDTH  800
#define VIEW_HEIGHT 600
#define WALK_SPEED  7 // Subtiles per second
#define RUN_SPEED   11
#define STASH_RANGE 3 // Subtiles
#define DEN_RANGE   8
#define HIT_RANGE   2.6
#define HELP_TEXT   "I: inventory. R: run. 1-4: potions. Esc: exit"

typedef struct SceneGame {
    LevelMap   *map;
    Population *population;
    Monsters   *monsters;
    MapObject  *objects; // The population, the monsters and the hero, sorted by depth
    Character  *hero;
    GamePanels *panels;
    Label      *level_label;
    Label      *help_label;
    Label      *name_label;
    Label      *foe_label;
    int         foe;       // The monster below the mouse, or NOBODY
    int         named_foe; // The monster the label is for, or NOBODY
    int         victim;    // The monster the hero attacks, or NOBODY
    PathPoint   victim_cell;
    bool        attacking;
    bool        busy; // The hero attacks or was hit and cannot walk
    bool        dead;
    int         hovered; // Whoever is below the mouse, or NOBODY
    int         named;   // Whoever the name label is for, or NOBODY
    int         visited; // The stash the hero is walking to, or NOBODY
    int         name_x;  // In the world
    int         name_y;
    int         level; // Id of the level the hero is in
    bool        near_den;
    Walker      walker;    // The hero, in subtiles
    PathPoint   target;    // The subtile the current path was made for
    bool        following; // The hero walks to the mouse until the button is released
    bool        mouse_was_down;
    bool        escape_was_down;
    bool        run_was_down;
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
    const int level = LevelMap_GetLevelAt(scene->map, scene->walker.x, scene->walker.y);
    if (level != scene->level) {
        scene->level = level;
        Label_SetText(scene->level_label, LevelMap_GetName(scene->map, level));
        AudioManager_PlayMusic(level == LEVEL_ID_ACT_1_TOWN ? MUSIC_ACT1_TOWN1 : MUSIC_ACT1_WILD, true);
    }

    const PathPoint den      = LevelMap_GetDen(scene->map);
    const bool      near_den = fabs(den.x - scene->walker.x) < DEN_RANGE && fabs(den.y - scene->walker.y) < DEN_RANGE;
    if (near_den != scene->near_den) {
        scene->near_den = near_den;
        Label_SetText(scene->help_label, near_den ? "The Den of Evil is not implemented yet" : HELP_TEXT);
    }
}

void *Game_Create(void) {
    SceneGame *result = calloc(1, sizeof(SceneGame));
    FAIL_IF_NULL(result);
    result->escape_was_down = true;
    result->run_was_down    = true;
    result->mouse_was_down  = true;
    result->hovered         = NOBODY;
    result->named           = NOBODY;
    result->visited         = NOBODY;
    result->foe             = NOBODY;
    result->named_foe       = NOBODY;
    result->victim          = NOBODY;

    result->level_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->level_label, LABEL_ALIGN_END, LABEL_ALIGN_BEGIN);
    result->help_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->help_label, LABEL_ALIGN_BEGIN, LABEL_ALIGN_BEGIN);

    result->name_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->name_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_END);

    result->foe_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->foe_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);

    result->map  = LevelMap_CreateAct1(PALETTE_ACT_1, Game__GetSeed());
    result->hero = result->map == NULL ? NULL : Character_CreateHero(current_hero.hero_class, PALETTE_ACT_1);
    if (result->hero == NULL) {
        LevelMap_Destroy(&result->map);
        Label_SetText(result->help_label, "The game could not be loaded. Esc: exit");
        return result;
    }

    result->population    = Population_Create(result->map, PALETTE_ACT_1, Game__GetSeed());
    const PathPoint start = Game__FindFreeSubtile(result->map, LevelMap_GetStart(result->map));
    result->monsters      = Monsters_Create(result->map, start, PALETTE_ACT_1, Game__GetSeed());
    result->objects =
        calloc(Population_GetCount(result->population) + Monsters_GetCount(result->monsters) + 1, sizeof(MapObject));
    FAIL_IF_NULL(result->objects);
    Game__SetHeroPosition(result, start);
    Label_SetText(result->help_label, HELP_TEXT);

    result->panels = GamePanels_Create(&current_hero, PALETTE_ACT_1);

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

void Game_Render(void *scene_ref) {
    const SceneGame *scene = (SceneGame *)scene_ref;

    if (scene->map != NULL) {
        const size_t people = Population_GetCount(scene->population);
        const size_t count  = people + Monsters_GetCount(scene->monsters);
        int          x;
        int          y;
        Population_GetMapObjects(scene->population, scene->objects);
        Monsters_GetMapObjects(scene->monsters, scene->objects + people);
        scene->objects[count] = (MapObject){scene->walker.x, scene->walker.y, Game__DrawHero, scene->hero, false};
        qsort(scene->objects, count + 1, sizeof(MapObject), Game__CompareDepth);
        Game__GetCamera(scene, &x, &y);
        LevelMap_Draw(scene->map, x, y, VIEW_WIDTH, VIEW_HEIGHT, scene->objects, count + 1);
        if (scene->hovered != NOBODY) {
            Label_Draw(scene->name_label, scene->name_x - x, scene->name_y - y - 5);
        }
        Game__DrawFoe(scene);
    }
    Label_Draw(scene->level_label, VIEW_WIDTH - 10, 10);
    Label_Draw(scene->help_label, 10, 10);
    if (scene->panels != NULL) {
        GamePanels_Draw(scene->panels);
    }
}

static void Game__WalkToMouse(SceneGame *scene) {
    int    mouse_x;
    int    mouse_y;
    int    camera_x;
    int    camera_y;
    double x;
    double y;
    InputManager_GetMousePosition(&mouse_x, &mouse_y);
    Game__GetCamera(scene, &camera_x, &camera_y);
    LevelMap_WorldToSubtile(camera_x + mouse_x, camera_y + mouse_y, &x, &y);

    const PathPoint target = {(int)floor(x), (int)floor(y)};
    if (target.x == scene->target.x && target.y == scene->target.y) {
        return;
    }
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    Walker_GoTo(&scene->walker, &grid, target);
    scene->target = target;
}

static void Game__UpdateHovered(SceneGame *scene) {
    int mouse_x;
    int mouse_y;
    int camera_x;
    int camera_y;
    scene->foe = NOBODY;
    if (GamePanels_IsMouseOver(scene->panels)) {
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
        Label_SetText(scene->foe_label, Monsters_GetName(scene->monsters, shown));
    }
    scene->named_foe = shown;
}

static void Game__VisitStash(SceneGame *scene, int index) {
    const PathGrid grid = LevelMap_GetCollision(scene->map);
    scene->target       = Population_GetSubtile(scene->population, index);
    scene->visited      = index;
    Walker_GoTo(&scene->walker, &grid, scene->target);
}

// Opens the stash as soon as the hero is close to it
static void Game__UpdateVisit(SceneGame *scene) {
    if (scene->visited == NOBODY) {
        return;
    }
    const PathPoint stash    = Population_GetSubtile(scene->population, scene->visited);
    const double    x        = stash.x + 0.5 - scene->walker.x;
    const double    y        = stash.y + 0.5 - scene->walker.y;
    const bool      in_range = (x * x) + (y * y) <= STASH_RANGE * STASH_RANGE;
    if (in_range) {
        Walker_Stop(&scene->walker);
        Character_LookAt(scene->hero, x, y);
        GamePanels_OpenStash(scene->panels);
    }
    if (in_range || scene->walker.path == NULL) {
        scene->visited = NOBODY;
        scene->target  = (PathPoint){-1, -1}; // The hero did not get there, so allow the same target again
    }
}

static void Game__UpdateMouse(SceneGame *scene) {
    bool mouse_down;
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);
    if (mouse_down && !scene->mouse_was_down && !GamePanels_IsMouseOver(scene->panels)) {
        Game__UpdateHovered(scene);
        scene->visited = NOBODY;
        scene->victim  = scene->foe;
        if (scene->victim != NOBODY) {
            scene->victim_cell = (PathPoint){-1, -1};
            scene->target      = (PathPoint){-1, -1};
        } else if (scene->hovered != NOBODY && Population_IsStash(scene->population, scene->hovered)) {
            Game__VisitStash(scene, scene->hovered);
        } else {
            scene->following = true;
        }
    }
    scene->mouse_was_down  = mouse_down;
    scene->following      &= mouse_down;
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

// Goes to the chosen monster and attacks it, once per click or as long as the button is held
static void Game__UpdateFight(SceneGame *scene) {
    double x = 0;
    double y = 0;
    if (scene->victim != NOBODY) {
        Monsters_GetPosition(scene->monsters, scene->victim, &x, &y);
    }
    const double distance = hypot(x - scene->walker.x, y - scene->walker.y);
    if (scene->busy) {
        if (scene->attacking && Character_TakeAction(scene->hero) && scene->victim != NOBODY &&
            distance <= HIT_RANGE + 1) {
            const Fighter hero = GamePanels_GetFighter(scene->panels);
            if (Monsters_Strike(scene->monsters, scene->victim, &hero)) {
                GamePanels_AddExperience(scene->panels, Monsters_GetExperience(scene->monsters, scene->victim),
                                         Monsters_GetLevel(scene->monsters, scene->victim));
            }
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
    if (scene->victim == NOBODY) {
        return;
    }
    if (!Monsters_IsAlive(scene->monsters, scene->victim)) {
        scene->victim = NOBODY;
        return;
    }

    const PathGrid  grid = LevelMap_GetCollision(scene->map);
    const PathPoint cell = {(int)floor(x), (int)floor(y)};
    if (distance <= HIT_RANGE && Walker_IsWayFree(&scene->walker, &grid, cell)) {
        Character_LookAt(scene->hero, x - scene->walker.x, y - scene->walker.y);
        Game__PlayHero(scene, CHARACTER_MODE_ATTACK);
        scene->attacking = true;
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
        scene->victim    = NOBODY;
        scene->visited   = NOBODY;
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
    Game__SetHeroPosition(scene, Game__FindFreeSubtile(scene->map, LevelMap_GetStart(scene->map)));
    Label_SetText(scene->help_label, HELP_TEXT);
    scene->near_den = false;
}

void Game_Update(void *scene_ref, uint64_t delta) {
    SceneGame *scene = (SceneGame *)scene_ref;

    const bool escape_down = InputManager_IsKeyPressed(SDL_SCANCODE_ESCAPE);
    const bool escape_hit  = escape_down && !scene->escape_was_down;
    scene->escape_was_down = escape_down;
    if (escape_hit && (scene->panels == NULL || !GamePanels_Close(scene->panels))) {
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

    // Nobody is attacked in the town
    const bool    safe = scene->dead || scene->level == LEVEL_ID_ACT_1_TOWN;
    const Fighter hero = GamePanels_GetFighter(scene->panels);
    const int damage   = Monsters_Update(scene->monsters, step, safe ? NULL : &hero, scene->walker.x, scene->walker.y);
    Character_Update(scene->hero, step);
    if (scene->dead) {
        if (Character_IsFinished(scene->hero)) {
            Character_SetMode(scene->hero, CHARACTER_MODE_DEAD);
        }
    } else {
        Game__UpdateFight(scene);
        Game__UpdateVisit(scene);
        Game__HurtHero(scene, damage);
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
    Walker_Stop(&scene->walker);
    Population_Destroy(&scene->population);
    Monsters_Destroy(&scene->monsters);
    free(scene->objects);
    Label_Destroy(&scene->foe_label);
    Label_Destroy(&scene->name_label);
    Character_Destroy(&scene->hero);
    LevelMap_Destroy(&scene->map);
    Label_Destroy(&scene->level_label);
    Label_Destroy(&scene->help_label);

    free(*scene_ref);
    *scene_ref = NULL;
}
