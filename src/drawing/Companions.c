#include "Companions.h"
#include "../common/Globals.h"
#include "../common/HeroPace.h"
#include "../common/Logging.h"
#include "../common/Skills.h"
#include "Character.h"
#include "Draw.h"
#include "Label.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define CATCH_UP_TIME 100.0 // Milliseconds until they are where they were last seen, so that they move smoothly
#define JUMP_DISTANCE 12    // Those who are further away did not walk there
#define NAME_HEIGHT   86    // Above the feet
#define BAR_WIDTH     50
#define BAR_HEIGHT    4

typedef struct Companion {
    bool        visible;
    SessionHero hero; // The images are for
    Character  *character;
    Label      *name;
    int         area;
    double      x;
    double      y;
    int         life;
} Companion;

struct Companions {
    Companion   companions[SESSION_MAX_PLAYERS]; // By number
    const char *palette_name;
};

Companions *Companions_Create(const char *palette_name) {
    Companions *result = calloc(1, sizeof(Companions));
    FAIL_IF_NULL(result);
    result->palette_name = palette_name;
    return result;
}

static void Companions__Forget(Companion *companion) {
    Character_Destroy(&companion->character);
    if (companion->name != NULL) {
        Label_Destroy(&companion->name);
    }
    memset(companion, 0, sizeof(*companion));
}

void Companions_Destroy(Companions **companions) {
    if (*companions == NULL) {
        return;
    }
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        Companions__Forget(&(*companions)->companions[i]);
    }
    free(*companions);
    *companions = NULL;
}

static Character *Companions__CreateCharacter(const SessionHero *hero, const char *palette_name) {
    static const char *const shapes[] = {[HERO_SHAPE_WOLF] = "40", [HERO_SHAPE_BEAR] = "TG"};
    if (hero->shape == HERO_SHAPE_WOLF || hero->shape == HERO_SHAPE_BEAR) {
        const HeroLook fur = Character_PickLook(shapes[hero->shape], CHARACTER_NO_WEAPON, 0);
        return Character_CreateMonster(shapes[hero->shape], &fur, palette_name);
    }
    return Character_CreateHero((HeroClass)hero->hero_class, &hero->look, palette_name);
}

static bool Companions__LooksSame(const SessionHero *a, const SessionHero *b) {
    return a->hero_class == b->hero_class && a->shape == b->shape && memcmp(&a->look, &b->look, sizeof(a->look)) == 0;
}

static void Companions__Dress(Companion *companion, const SessionHero *hero, const char *palette_name) {
    if (companion->name == NULL) {
        companion->name = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        Label_SetAlignment(companion->name, LABEL_ALIGN_CENTER, LABEL_ALIGN_END);
        Label_SetColor(companion->name, 0x80, 0xC0, 0xFF, 0xFF);
    }
    if (strcmp(companion->hero.name, hero->name) != 0) {
        Label_SetText(companion->name, hero->name);
    }
    if (companion->character == NULL || !Companions__LooksSame(&companion->hero, hero)) {
        Character *character = Companions__CreateCharacter(hero, palette_name);
        if (character != NULL && companion->character != NULL) {
            Character_CopyState(character, companion->character);
        }
        if (character != NULL) {
            Character_Destroy(&companion->character);
            companion->character = character;
        }
    }
    companion->hero = *hero;
}

static void Companions__Move(Companion *companion, const SessionPose *pose, uint64_t delta) {
    const double way_x = pose->x - companion->x;
    const double way_y = pose->y - companion->y;
    if (!companion->visible || companion->area != pose->area || hypot(way_x, way_y) > JUMP_DISTANCE) {
        companion->x = pose->x;
        companion->y = pose->y;
    } else {
        const double part  = fmin((double)delta / CATCH_UP_TIME, 1);
        companion->x      += way_x * part;
        companion->y      += way_y * part;
    }
    companion->area    = pose->area;
    companion->life    = SDL_min(pose->life, 100);
    companion->visible = true;
}

void Companions_Update(Companions *companions, const Session *session, uint64_t delta) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        Companion           *companion = &companions->companions[i];
        const SessionPlayer *player    = Session_GetPlayer(session, i);
        if (!player->present) {
            if (companion->name != NULL) {
                Companions__Forget(companion);
            }
            continue;
        }
        if (i == Session_GetOwnNumber(session) || !player->placed) {
            continue;
        }
        Companions__Dress(companion, &player->hero, companions->palette_name);
        if (companion->character == NULL) {
            continue;
        }
        Companions__Move(companion, &player->pose, delta);
        if (player->pose.mode < CHARACTER_MODE_COUNT) {
            const CharacterMotion motion = {(CharacterMode)player->pose.mode, player->pose.once, player->pose.plays,
                                            player->pose.facing};
            Character_SetMotion(companion->character, &motion);
        }
        // Nobody tells how fast the others are, so their feet follow the usual speed
        const bool   runs  = player->pose.mode == CHARACTER_MODE_RUN;
        const bool   moves = runs || player->pose.mode == CHARACTER_MODE_WALK;
        const double rate  = moves && player->hero.hero_class < HERO_CLASS_COUNT
                                 ? HeroPace_GetRate((HeroClass)player->hero.hero_class, runs, HeroPace_GetSpeed(runs, 0))
                                 : 1;
        Character_Update(companion->character, (uint64_t)round((double)SDL_min(delta, 100) * rate));
    }
}

static bool Companions__IsIn(const Companion *companion, int area) {
    return companion->visible && companion->area == area && companion->character != NULL;
}

int Companions_GetCount(const Companions *companions, int area) {
    int result = 0;
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        result += Companions__IsIn(&companions->companions[i], area);
    }
    return result;
}

static void Companions__Draw(void *context, int screen_x, int screen_y) { Character_Draw(context, screen_x, screen_y); }

static void Companions__DrawShadow(void *context, int screen_x, int screen_y) {
    Character_DrawShadow(context, screen_x, screen_y);
}

void Companions_GetMapObjects(Companions *companions, int area, MapObject *result) {
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        const Companion *companion = &companions->companions[i];
        if (Companions__IsIn(companion, area)) {
            *result++ = (MapObject){companion->x,         companion->y, Companions__Draw,
                                    companion->character, false,        Companions__DrawShadow};
        }
    }
}

int Companions_GetMarks(const Companions *companions, int area, MapMark *result) {
    int count = 0;
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        const Companion *companion = &companions->companions[i];
        if (Companions__IsIn(companion, area)) {
            result[count++] = (MapMark){companion->x, companion->y, companion->hero.name};
        }
    }
    return count;
}

void Companions_DrawNames(Companions *companions, int area, int camera_x, int camera_y) {
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < SESSION_MAX_PLAYERS; i++) {
        const Companion *companion = &companions->companions[i];
        if (!Companions__IsIn(companion, area)) {
            continue;
        }
        double world_x;
        double world_y;
        LevelMap_SubtileToWorld(companion->x, companion->y, &world_x, &world_y);
        const int      x    = (int)floor(world_x) - camera_x;
        const int      y    = (int)floor(world_y) - camera_y - NAME_HEIGHT;
        const SDL_Rect back = {x - (BAR_WIDTH / 2), y, BAR_WIDTH, BAR_HEIGHT};
        const SDL_Rect life = {back.x, back.y, BAR_WIDTH * companion->life / 100, BAR_HEIGHT};
        SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xA0);
        Draw_Fill(&back);
        SDL_SetRenderDrawColor(sdl_renderer, 0x20, 0x90, 0x20, 0xE0);
        Draw_Fill(&life);
        Label_Draw(companion->name, x, y - 2);
    }
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

const Character *Companions_GetCharacter(const Companions *companions, int player) {
    return companions->companions[player].character;
}
