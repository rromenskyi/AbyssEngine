#include "SceneHeroList.h"
#include "../common/Globals.h"
#include "../common/HeroSave.h"
#include "../common/Logging.h"
#include "../drawing/Button.h"
#include "../drawing/Label.h"
#include "../drawing/Sprite.h"
#include "../managers/AudioManager.h"
#include "../managers/InputManager.h"
#include "SceneGame.h"
#include "SceneMainMenu.h"
#include "SceneSelectHero.h"
#include <stdlib.h>
#include <string.h>

#define LIST_X          37
#define LIST_Y          86
#define LIST_COLUMNS    2
#define LIST_ROWS       4
#define LIST_SLOTS      (LIST_COLUMNS * LIST_ROWS)
#define SLOT_WIDTH      272
#define SLOT_HEIGHT     93
#define DOUBLE_CLICK_MS 500
#define NO_HERO         (-1)

enum ListKey { KEY_ENTER, KEY_ESCAPE, KEY_DELETE, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_MAX };

static const SDL_Scancode key_scancodes[KEY_MAX] = {
    SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_DELETE, SDL_SCANCODE_LEFT,
    SDL_SCANCODE_RIGHT,  SDL_SCANCODE_UP,     SDL_SCANCODE_DOWN,
};

typedef struct SceneHeroList {
    Sprite   *background_sprite;
    Sprite   *selection_sprite;
    Sprite   *popup_sprite;
    Label    *heading_label;
    Label    *position_label;
    Label    *status_label;
    Label    *popup_labels[3];
    Label    *name_labels[LIST_SLOTS];
    Label    *class_labels[LIST_SLOTS];
    Button   *create_button;
    Button   *delete_button;
    Button   *exit_button;
    Button   *ok_button;
    Button   *popup_no_button;
    Button   *popup_yes_button;
    HeroSave *heroes;
    int       hero_count;
    int       selected;
    int       first_row;
    bool      popup_open;
    bool      mouse_was_down;
    bool      keys_were_down[KEY_MAX];
    uint64_t  time;
    uint64_t  last_click_time;
    int       last_clicked;
} SceneHeroList;

static Scene *following_scene = SCENE_REF(Game);

DEFINE_SCENE_CALLBACKS(HeroList);

void HeroList_SetNext(Scene *scene) { following_scene = scene; }

static Label *HeroList__CreateLabel(const char *font_path, label_align_t horizontal) {
    Label *label = Label_Create(font_path, PALETTE_UNITS);
    Label_SetAlignment(label, horizontal, LABEL_ALIGN_BEGIN);
    return label;
}

static void HeroList__UpdateLabels(SceneHeroList *scene) {
    char      text[64];
    const int first = scene->first_row * LIST_COLUMNS;

    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        const int index = first + slot;
        if (index >= scene->hero_count) {
            Label_SetText(scene->name_labels[slot], "");
            Label_SetText(scene->class_labels[slot], "");
            continue;
        }

        const HeroSave *hero = &scene->heroes[index];
        snprintf(text, sizeof(text), "Level %d %s", hero->level, HeroClass_GetName(hero->hero_class));
        Label_SetText(scene->name_labels[slot], hero->name);
        Label_SetText(scene->class_labels[slot], text);
    }

    text[0] = '\0';
    if (scene->hero_count > LIST_SLOTS) {
        const int last = first + LIST_SLOTS < scene->hero_count ? first + LIST_SLOTS : scene->hero_count;
        snprintf(text, sizeof(text), "%d-%d of %d", first + 1, last, scene->hero_count);
    }
    Label_SetText(scene->position_label, text);
    Label_SetText(scene->heading_label, scene->selected == NO_HERO ? "" : scene->heroes[scene->selected].name);
}

static void HeroList__ScrollTo(SceneHeroList *scene, int row) {
    const int rows     = (scene->hero_count + LIST_COLUMNS - 1) / LIST_COLUMNS;
    const int last_row = rows > LIST_ROWS ? rows - LIST_ROWS : 0;
    scene->first_row   = row < 0 ? 0 : (row > last_row ? last_row : row);
    HeroList__UpdateLabels(scene);
}

static void HeroList__Select(SceneHeroList *scene, int index) {
    if (index < 0 || index >= scene->hero_count) {
        return;
    }

    const int row   = index / LIST_COLUMNS;
    scene->selected = index;
    Label_SetText(scene->status_label, "");
    if (row < scene->first_row) {
        HeroList__ScrollTo(scene, row);
    } else if (row >= scene->first_row + LIST_ROWS) {
        HeroList__ScrollTo(scene, row - LIST_ROWS + 1);
    } else {
        HeroList__UpdateLabels(scene);
    }
}

static void HeroList__Reload(SceneHeroList *scene) {
    size_t count;
    free(scene->heroes);
    scene->heroes     = HeroSave_List(&count);
    scene->hero_count = (int)count;
    if (scene->selected >= scene->hero_count) {
        scene->selected = scene->hero_count - 1; // NO_HERO if the list is empty
    }

    Button_SetEnabled(scene->ok_button, scene->hero_count > 0);
    Button_SetEnabled(scene->delete_button, scene->hero_count > 0);
    HeroList__ScrollTo(scene, scene->first_row);
}

static void HeroList__DeleteSelected(SceneHeroList *scene) {
    const HeroSave *hero = &scene->heroes[scene->selected];
    if (HeroSave_Delete(hero->name) == HERO_SAVE_OK) {
        LOG_INFO("Hero deleted: %s", hero->name);
        Label_SetText(scene->status_label, "");
    } else {
        LOG_ERROR("Could not delete hero '%s'", hero->name);
        Label_SetText(scene->status_label, "Could not delete the character");
    }
    HeroList__Reload(scene);
}

void *HeroList_Create(void) {
    SceneHeroList *result = malloc(sizeof(SceneHeroList));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(SceneHeroList));
    memset(result->keys_were_down, true, sizeof(result->keys_were_down));
    result->last_clicked = NO_HERO;

    AudioManager_PlayMusic(MUSIC_TITLE, true); // Keeps playing unless we return from the game

    result->background_sprite = Sprite_Create(CHARACTER_SELECT_SCREEN, PALETTE_SKY);
    result->selection_sprite  = Sprite_Create(CHARACTER_SELECT_BOX, PALETTE_SKY);
    result->popup_sprite      = Sprite_Create(POPUP_OK_CANCEL, PALETTE_FECHAR);
    Sprite_SetBlendMode(result->selection_sprite, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(result->popup_sprite, SDL_BLENDMODE_BLEND);

    result->heading_label  = HeroList__CreateLabel(FONTS_FONT42, LABEL_ALIGN_CENTER);
    result->position_label = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_CENTER);
    result->status_label   = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_CENTER);
    for (int i = 0; i < 3; i++) {
        result->popup_labels[i] = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_CENTER);
    }
    Label_SetText(result->popup_labels[0], "Are you sure that you want");
    Label_SetText(result->popup_labels[1], "to delete this character?");
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        result->name_labels[slot]  = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_BEGIN);
        result->class_labels[slot] = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_BEGIN);
        Label_SetColor(result->name_labels[slot], 0xD8, 0xC4, 0x80, 0xFF);
    }

    result->create_button    = Button_Create(BUTTON_STYLE_TALL, "CREATE NEW\nCHARACTER", 33, 468);
    result->delete_button    = Button_Create(BUTTON_STYLE_TALL, "DELETE\nCHARACTER", 433, 468);
    result->exit_button      = Button_Create(BUTTON_STYLE_MEDIUM, "EXIT", 33, 537);
    result->ok_button        = Button_Create(BUTTON_STYLE_MEDIUM, "OK", 630, 537);
    result->popup_no_button  = Button_Create(BUTTON_STYLE_SMALL, "NO", 282, 308);
    result->popup_yes_button = Button_Create(BUTTON_STYLE_SMALL, "YES", 422, 308);

    HeroList__Reload(result);
    return result;
}

void HeroList_Render(void *scene_ref) {
    const SceneHeroList *scene = (SceneHeroList *)scene_ref;

    Sprite_DrawMulti(scene->background_sprite, 0, 0, 0, 4, 3);
    Label_Draw(scene->heading_label, 320, 23);

    const int selected_slot = scene->selected - (scene->first_row * LIST_COLUMNS);
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        const int x = LIST_X + ((slot % LIST_COLUMNS) * SLOT_WIDTH);
        const int y = LIST_Y + ((slot / LIST_COLUMNS) * SLOT_HEIGHT);
        if (scene->selected != NO_HERO && slot == selected_slot) {
            Sprite_DrawMulti(scene->selection_sprite, 0, x, y, 2, 1);
        }
        Label_Draw(scene->name_labels[slot], x + 20, y + 26);
        Label_Draw(scene->class_labels[slot], x + 20, y + 46);
    }

    Label_Draw(scene->position_label, 317, 488);
    Label_Draw(scene->status_label, 400, 545);
    Button_Draw(scene->create_button);
    Button_Draw(scene->delete_button);
    Button_Draw(scene->exit_button);
    Button_Draw(scene->ok_button);

    if (scene->popup_open) {
        Sprite_DrawMulti(scene->popup_sprite, 0, 270, 175, 2, 1);
        for (int i = 0; i < 3; i++) {
            Label_Draw(scene->popup_labels[i], 402, 205 + (i * 20) + (i == 2 ? 10 : 0));
        }
        Button_Draw(scene->popup_no_button);
        Button_Draw(scene->popup_yes_button);
    }
}

// Returns the index of the hero at the given position
static int HeroList__HitTest(const SceneHeroList *scene, int x, int y) {
    if (x < LIST_X || y < LIST_Y || x >= LIST_X + (LIST_COLUMNS * SLOT_WIDTH) ||
        y >= LIST_Y + (LIST_ROWS * SLOT_HEIGHT)) {
        return NO_HERO;
    }

    const int row   = scene->first_row + ((y - LIST_Y) / SLOT_HEIGHT);
    const int index = (row * LIST_COLUMNS) + ((x - LIST_X) / SLOT_WIDTH);
    return index < scene->hero_count ? index : NO_HERO;
}

void HeroList_Update(void *scene_ref, uint64_t delta) {
    SceneHeroList *scene = (SceneHeroList *)scene_ref;

    scene->time += delta;

    int  mouse_x;
    int  mouse_y;
    bool mouse_down;
    InputManager_GetMousePosition(&mouse_x, &mouse_y);
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);
    const int  wheel      = InputManager_TakeMouseWheel();
    const bool pressed    = mouse_down && !scene->mouse_was_down;
    scene->mouse_was_down = mouse_down;

    bool hit[KEY_MAX];
    for (int i = 0; i < KEY_MAX; i++) {
        const bool down          = InputManager_IsKeyPressed(key_scancodes[i]);
        hit[i]                   = down && !scene->keys_were_down[i];
        scene->keys_were_down[i] = down;
    }

    if (scene->popup_open) {
        const bool confirmed = Button_Update(scene->popup_yes_button);
        const bool cancelled = Button_Update(scene->popup_no_button) || hit[KEY_ESCAPE];
        if (confirmed) {
            HeroList__DeleteSelected(scene);
        }
        scene->popup_open = !confirmed && !cancelled;
        return;
    }

    bool play = false;
    if (scene->selected != NO_HERO) {
        const int step = (hit[KEY_RIGHT] - hit[KEY_LEFT]) + (LIST_COLUMNS * (hit[KEY_DOWN] - hit[KEY_UP]));
        if (step != 0) {
            HeroList__Select(scene, scene->selected + step);
        }
        if (wheel != 0) {
            HeroList__ScrollTo(scene, scene->first_row - wheel);
        }

        const int clicked = pressed ? HeroList__HitTest(scene, mouse_x, mouse_y) : NO_HERO;
        if (clicked != NO_HERO) {
            play = clicked == scene->last_clicked && scene->time - scene->last_click_time <= DOUBLE_CLICK_MS;
            HeroList__Select(scene, clicked);
        }
        if (pressed) {
            scene->last_clicked    = play ? NO_HERO : clicked;
            scene->last_click_time = scene->time;
        }

        // Alt+Enter toggles fullscreen
        play |= hit[KEY_ENTER] && !InputManager_IsKeyPressed(SDL_SCANCODE_LALT) &&
                !InputManager_IsKeyPressed(SDL_SCANCODE_RALT);
    }

    play |= Button_Update(scene->ok_button);
    if (play) {
        LOG_INFO("Hero chosen: %s", scene->heroes[scene->selected].name);
        Game_SetHero(&scene->heroes[scene->selected]);
        Scene_Set(following_scene);
        return;
    }

    const bool delete_clicked = Button_Update(scene->delete_button);
    if (scene->selected != NO_HERO && (delete_clicked || hit[KEY_DELETE])) {
        Label_SetText(scene->popup_labels[2], scene->heroes[scene->selected].name);
        scene->popup_open   = true;
        scene->last_clicked = NO_HERO;
        return;
    }

    const bool create_clicked = Button_Update(scene->create_button);
    const bool exit_clicked   = Button_Update(scene->exit_button);
    if (create_clicked) {
        Scene_Set(SCENE_REF(SelectHero));
    } else if (exit_clicked || hit[KEY_ESCAPE]) {
        Scene_Set(SCENE_REF(MainMenu));
    }
}

void HeroList_Free(void **scene_ref) {
    SceneHeroList *scene = *((SceneHeroList **)scene_ref);

    Button_Destroy(&scene->create_button);
    Button_Destroy(&scene->delete_button);
    Button_Destroy(&scene->exit_button);
    Button_Destroy(&scene->ok_button);
    Button_Destroy(&scene->popup_no_button);
    Button_Destroy(&scene->popup_yes_button);
    Label_Destroy(&scene->heading_label);
    Label_Destroy(&scene->position_label);
    Label_Destroy(&scene->status_label);
    for (int i = 0; i < 3; i++) {
        Label_Destroy(&scene->popup_labels[i]);
    }
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        Label_Destroy(&scene->name_labels[slot]);
        Label_Destroy(&scene->class_labels[slot]);
    }
    Sprite_Destroy(&scene->popup_sprite);
    Sprite_Destroy(&scene->selection_sprite);
    Sprite_Destroy(&scene->background_sprite);
    free(scene->heroes);

    free(*scene_ref);
    *scene_ref = NULL;
}
