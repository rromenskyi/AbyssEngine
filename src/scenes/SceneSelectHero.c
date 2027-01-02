#include "SceneSelectHero.h"
#include "../common/Globals.h"
#include "../common/HeroSave.h"
#include "../common/Logging.h"
#include "../drawing/Button.h"
#include "../drawing/Label.h"
#include "../drawing/Sprite.h"
#include "../drawing/TextBox.h"
#include "../managers/InputManager.h"
#include "SceneHeroList.h"
#include "SceneMainMenu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HERO_COUNT        HERO_CLASS_COUNT
#define HERO_NONE         (-1)
#define HERO_MS_PER_FRAME 40

enum HeroState {
    HERO_STATE_IDLE,
    HERO_STATE_HOVERED,
    HERO_STATE_WALKING_FORWARD,
    HERO_STATE_SELECTED,
    HERO_STATE_WALKING_BACK,
    HERO_STATE_MAX
};

// File name suffix of the animation used for each state
static const char *const hero_state_suffixes[HERO_STATE_MAX] = {"nu1", "nu2", "fw", "nu3", "bw"};

typedef struct HeroInfo {
    const char *directory;
    const char *prefix;
    const char *description[2];
    int         x;
    int         y;
    SDL_Rect    hit_box;
} HeroInfo;

static const HeroInfo hero_infos[HERO_COUNT] = {
    [HERO_CLASS_AMAZON]      = {"amazon",
                                "am", {"Skilled with the spear and the bow,", "she is a very versatile fighter."},
                                100, 339,
                                {70, 220, 55, 200} },
    [HERO_CLASS_ASSASSIN]    = {"assassin",
                                "as", {"Schooled in the Martial Arts,", "her mind and body are deadly weapons."},
                                231, 365,
                                {175, 235, 50, 180}},
    [HERO_CLASS_NECROMANCER] = {"necromancer",
                                "ne", {"Summoning undead minions and cursing his enemies", "are his specialties."},
                                300, 335,
                                {265, 220, 55, 175}},
    [HERO_CLASS_BARBARIAN]   = {"barbarian",
                                "ba", {"He is unequaled in close-quarters combat", "and mastery of weapons."},
                                400, 330,
                                {364, 201, 90, 170}},
    [HERO_CLASS_PALADIN]     = {"paladin",
                                "pa", {"He is a natural party leader, holy man,", "and blessed warrior."},
                                521, 338,
                                {490, 210, 65, 180}},
    [HERO_CLASS_SORCERESS]   = {"sorceress",
                                "so", {"She has mastered the elemental magicks:", "fire, lightning, and ice."},
                                626, 352,
                                {580, 240, 65, 160}},
    [HERO_CLASS_DRUID]       = {"druid",
                                "dz", {"Commanding the forces of nature, he summons", "wild beasts and raging storms to his side."},
                                720, 370,
                                {680, 220, 70, 195}},
};

typedef struct Hero {
    Sprite        *sprites[HERO_STATE_MAX];
    enum HeroState state;
    uint64_t       state_time;
} Hero;

typedef struct SceneSelectHero {
    Sprite  *background_sprite;
    Sprite  *campfire_sprite;
    Label   *heading_label;
    Label   *name_label;
    Label   *description_labels[2];
    Label   *name_prompt_label;
    Label   *status_label;
    TextBox *name_text_box;
    Button  *exit_button;
    Button  *ok_button;
    Hero     heroes[HERO_COUNT];
    int      described_hero;
    int      selected_hero;
    bool     mouse_was_down;
    bool     enter_was_down;
    bool     escape_was_down;
    char     failed_name[HERO_NAME_MAX_LENGTH + 1]; // Name the status label refers to
} SceneSelectHero;

DEFINE_SCENE_CALLBACKS(SelectHero);

static Label *SelectHero__CreateLabel(const char *font_path) {
    Label *label = Label_Create(font_path, PALETTE_UNITS);
    Label_SetColor(label, 0xFF, 0xFF, 0xFF, 0xFF);
    Label_SetAlignment(label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    return label;
}

// Returns true once per key press
static bool SelectHero__KeyHit(SDL_Scancode scancode, bool *was_down) {
    const bool down = InputManager_IsKeyPressed(scancode);
    const bool hit  = down && !*was_down;
    *was_down       = down;
    return hit;
}

static void SelectHero__SetState(Hero *hero, enum HeroState state) {
    hero->state      = state;
    hero->state_time = 0;
}

static void SelectHero__Describe(SceneSelectHero *scene, int hero_index) {
    if (scene->described_hero == hero_index) {
        return;
    }

    const HeroInfo *info  = hero_index == HERO_NONE ? NULL : &hero_infos[hero_index];
    scene->described_hero = hero_index;

    Label_SetText(scene->name_label, info == NULL ? "" : HeroClass_GetName((HeroClass)hero_index));
    for (int i = 0; i < 2; i++) {
        Label_SetText(scene->description_labels[i], info == NULL ? "" : info->description[i]);
    }
}

static void SelectHero__DrawHero(const Hero *hero, const HeroInfo *info) {
    const Sprite  *sprite      = hero->sprites[hero->state];
    const uint32_t frame_count = Sprite_GetFrameCount(sprite);
    const uint64_t frame       = (hero->state_time / HERO_MS_PER_FRAME) % frame_count;

    Sprite_Draw(sprite, (uint8_t)frame, info->x, info->y);
}

void *SelectHero_Create(void) {
    SceneSelectHero *result = malloc(sizeof(SceneSelectHero));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(SceneSelectHero));

    result->described_hero  = HERO_NONE;
    result->selected_hero   = HERO_NONE;
    result->enter_was_down  = true;
    result->escape_was_down = true;

    result->background_sprite = Sprite_Create(CHARACTER_CREATE_SCREEN, PALETTE_FECHAR);
    result->campfire_sprite   = Sprite_Create(CHARACTER_CREATE_FIRE, PALETTE_FECHAR);
    Sprite_SetBlendMode(result->campfire_sprite, SDL_BLENDMODE_ADD);

    for (int i = 0; i < HERO_COUNT; i++) {
        for (int state = 0; state < HERO_STATE_MAX; state++) {
            char path[256];
            snprintf(path, sizeof(path), CHARACTER_CREATE_HERO, hero_infos[i].directory, hero_infos[i].prefix,
                     hero_state_suffixes[state]);
            result->heroes[i].sprites[state] = Sprite_Create(path, PALETTE_FECHAR);
            Sprite_SetBlendMode(result->heroes[i].sprites[state], SDL_BLENDMODE_BLEND);
        }
    }

    result->heading_label = SelectHero__CreateLabel(FONTS_FONT30);
    Label_SetText(result->heading_label, "Select Hero Class");
    result->name_label = SelectHero__CreateLabel(FONTS_FONT30);
    for (int i = 0; i < 2; i++) {
        result->description_labels[i] = SelectHero__CreateLabel(FONTS_FONT16);
    }

    result->name_prompt_label = SelectHero__CreateLabel(FONTS_FONT16);
    Label_SetText(result->name_prompt_label, "Character Name");
    Label_SetColor(result->name_prompt_label, 0xD8, 0xC4, 0x80, 0xFF);
    Label_SetAlignment(result->name_prompt_label, LABEL_ALIGN_BEGIN, LABEL_ALIGN_BEGIN);
    result->name_text_box = TextBox_Create(318, 493, HERO_NAME_MAX_LENGTH, HeroSave_IsNameCharAllowed);
    result->status_label  = SelectHero__CreateLabel(FONTS_FONT16);

    result->exit_button = Button_Create(BUTTON_STYLE_MEDIUM, "EXIT", 33, 537);
    result->ok_button   = Button_Create(BUTTON_STYLE_MEDIUM, "OK", 639, 537);
    Button_SetEnabled(result->ok_button, false);
    return result;
}

void SelectHero_Render(void *scene_ref) {
    const SceneSelectHero *scene = (SceneSelectHero *)scene_ref;

    Sprite_DrawMulti(scene->background_sprite, 0, 0, 0, 4, 3);

    // Heroes that stepped forward are drawn on top of the ones still standing in line
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < HERO_COUNT; i++) {
            const bool in_front = scene->heroes[i].state >= HERO_STATE_WALKING_FORWARD;
            if (in_front == (pass == 1)) {
                SelectHero__DrawHero(&scene->heroes[i], &hero_infos[i]);
            }
        }
    }

    Sprite_DrawAnimated(scene->campfire_sprite, 380, 335);

    Label_Draw(scene->heading_label, 400, 17);
    Label_Draw(scene->name_label, 400, 65);
    Label_Draw(scene->description_labels[0], 400, 100);
    Label_Draw(scene->description_labels[1], 400, 117);

    if (scene->selected_hero != HERO_NONE) {
        Label_Draw(scene->name_prompt_label, 321, 475);
        TextBox_Draw(scene->name_text_box);
        Label_Draw(scene->status_label, 400, 545);
        Button_Draw(scene->ok_button);
    }

    Button_Draw(scene->exit_button);
}

void SelectHero_Update(void *scene_ref, uint64_t delta) {
    SceneSelectHero *scene = (SceneSelectHero *)scene_ref;

    SDL_Point mouse;
    bool      mouse_down;
    InputManager_GetMousePosition(&mouse.x, &mouse.y);
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);
    const bool pressed    = mouse_down && !scene->mouse_was_down;
    scene->mouse_was_down = mouse_down;

    int  hovered  = HERO_NONE;
    int  selected = HERO_NONE;
    bool walking  = false;

    for (int i = 0; i < HERO_COUNT; i++) {
        Hero *hero        = &scene->heroes[i];
        hero->state_time += delta;

        const uint64_t length = (uint64_t)Sprite_GetFrameCount(hero->sprites[hero->state]) * HERO_MS_PER_FRAME;
        if (hero->state_time >= length) {
            if (hero->state == HERO_STATE_WALKING_FORWARD) {
                SelectHero__SetState(hero, HERO_STATE_SELECTED);
            } else if (hero->state == HERO_STATE_WALKING_BACK) {
                SelectHero__SetState(hero, HERO_STATE_IDLE);
            }
        }

        if (SDL_PointInRect(&mouse, &hero_infos[i].hit_box)) {
            hovered = i;
        }
        if (hero->state == HERO_STATE_WALKING_FORWARD || hero->state == HERO_STATE_SELECTED) {
            selected = i;
        }
        walking |= hero->state == HERO_STATE_WALKING_FORWARD || hero->state == HERO_STATE_WALKING_BACK;
    }

    if (pressed && hovered != HERO_NONE && !walking) {
        if (selected != HERO_NONE) {
            SelectHero__SetState(&scene->heroes[selected], HERO_STATE_WALKING_BACK);
        }
        if (selected == hovered) {
            selected = HERO_NONE;
        } else {
            SelectHero__SetState(&scene->heroes[hovered], HERO_STATE_WALKING_FORWARD);
            selected = hovered;
        }
    }

    // Idle and hovered animations are in sync, so the time is kept when switching between them
    for (int i = 0; i < HERO_COUNT; i++) {
        Hero *hero = &scene->heroes[i];
        if (hero->state == HERO_STATE_IDLE || hero->state == HERO_STATE_HOVERED) {
            hero->state = i == hovered ? HERO_STATE_HOVERED : HERO_STATE_IDLE;
        }
    }

    SelectHero__Describe(scene, selected != HERO_NONE ? selected : hovered);

    if (selected != scene->selected_hero) {
        scene->selected_hero = selected;
        Label_SetText(scene->status_label, "");
    }

    TextBox_Update(scene->name_text_box, delta, selected != HERO_NONE);
    const char *name      = TextBox_GetText(scene->name_text_box);
    const bool  can_start = selected != HERO_NONE && HeroSave_IsNameValid(name);
    Button_SetEnabled(scene->ok_button, can_start);

    // Alt+Enter toggles fullscreen
    const bool enter_hit = SelectHero__KeyHit(SDL_SCANCODE_RETURN, &scene->enter_was_down) &&
                           !InputManager_IsKeyPressed(SDL_SCANCODE_LALT) &&
                           !InputManager_IsKeyPressed(SDL_SCANCODE_RALT);
    const bool escape_hit = SelectHero__KeyHit(SDL_SCANCODE_ESCAPE, &scene->escape_was_down);

    if (Button_Update(scene->ok_button) || (enter_hit && can_start)) {
        const HeroSaveResult save_result = HeroSave_Create(name, (HeroClass)selected);
        if (save_result == HERO_SAVE_OK) {
            LOG_INFO("Hero created: %s (%s)", name, HeroClass_GetName((HeroClass)selected));
            Scene_Set(SCENE_REF(HeroList));
            return;
        }
        if (save_result != HERO_SAVE_EXISTS) {
            LOG_ERROR("Could not save hero '%s'", name);
        }
        snprintf(scene->failed_name, sizeof(scene->failed_name), "%s", name);
        Label_SetText(scene->status_label,
                      save_result == HERO_SAVE_EXISTS ? "This name is already taken" : "Could not save the character");
    } else if (strcmp(name, scene->failed_name) != 0) {
        Label_SetText(scene->status_label, "");
    }

    if (Button_Update(scene->exit_button) || escape_hit) {
        size_t hero_count;
        free(HeroSave_List(&hero_count));
        Scene_Set(hero_count > 0 ? SCENE_REF(HeroList) : SCENE_REF(MainMenu));
    }
}

void SelectHero_Free(void **scene_ref) {
    SceneSelectHero *scene = *((SceneSelectHero **)scene_ref);

    Button_Destroy(&scene->exit_button);
    Button_Destroy(&scene->ok_button);
    TextBox_Destroy(&scene->name_text_box);
    Label_Destroy(&scene->name_prompt_label);
    Label_Destroy(&scene->status_label);
    Label_Destroy(&scene->heading_label);
    Label_Destroy(&scene->name_label);
    for (int i = 0; i < 2; i++) {
        Label_Destroy(&scene->description_labels[i]);
    }
    for (int i = 0; i < HERO_COUNT; i++) {
        for (int state = 0; state < HERO_STATE_MAX; state++) {
            Sprite_Destroy(&scene->heroes[i].sprites[state]);
        }
    }
    Sprite_Destroy(&scene->campfire_sprite);
    Sprite_Destroy(&scene->background_sprite);

    free(*scene_ref);
    *scene_ref = NULL;
}
