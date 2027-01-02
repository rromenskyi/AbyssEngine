#include "SceneHeroList.h"
#include "../common/Globals.h"
#include "../common/HeroLook.h"
#include "../common/HeroSync.h"
#include "../common/HeroVault.h"
#include "../common/ItemTable.h"
#include "../common/Logging.h"
#include "../drawing/Button.h"
#include "../drawing/Character.h"
#include "../drawing/Draw.h"
#include "../drawing/Label.h"
#include "../drawing/Sprite.h"
#include "../managers/AudioManager.h"
#include "../managers/InputManager.h"
#include "SceneDevices.h"
#include "SceneGame.h"
#include "SceneMainMenu.h"
#include "SceneSelectHero.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CENTER_X         400
#define FRAME_SHIFT      83 // The frame of the picture is on the left, this brings it to the middle
#define FRAME_X          33 // In the picture
#define FRAME_Y          12
#define FRAME_WIDTH      568
#define FRAME_HEIGHT     503
#define LIST_X           (37 + FRAME_SHIFT)
#define LIST_Y           86
#define LIST_COLUMNS     2
#define LIST_ROWS        4
#define LIST_SLOTS       (LIST_COLUMNS * LIST_ROWS)
#define SLOT_WIDTH       272
#define SLOT_HEIGHT      93
#define DOUBLE_CLICK_MS  500
#define NO_HERO          (-1)
#define FIGURE_X         52 // Where the hero stands in the slot
#define FIGURE_Y         81
#define TEXT_X           94 // Beside the hero
#define LINE_HEIGHT      20
#define BOX_X            95 // The letters begin a little later than their lines
#define BOX_OFFSET       1  // From the top of its line
#define BOX_SIZE         16
#define DIFFICULTY_X     318 // The buttons in the popup
#define DIFFICULTY_Y     179
#define DIFFICULTY_PITCH 56

enum ListKey { KEY_ENTER, KEY_ESCAPE, KEY_DELETE, KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_MAX };

static const SDL_Scancode key_scancodes[KEY_MAX] = {
    SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_DELETE, SDL_SCANCODE_LEFT,
    SDL_SCANCODE_RIGHT,  SDL_SCANCODE_UP,     SDL_SCANCODE_DOWN,
};

typedef enum Popup { POPUP_NONE, POPUP_DELETE, POPUP_CHOOSE, POPUP_DIFFICULTY } Popup;

typedef struct SceneHeroList {
    Sprite    *empty_sprite; // Without a frame
    Sprite    *background_sprite;
    Sprite    *selection_sprite;
    Sprite    *popup_sprite;
    Sprite    *box_sprite;
    Label     *heading_label;
    Label     *position_label;
    Label     *status_label;
    Label     *popup_labels[3];
    Label     *name_labels[LIST_SLOTS];
    Label     *class_labels[LIST_SLOTS];
    Label     *share_labels[LIST_SLOTS];
    char       share_texts[LIST_SLOTS][64];
    Button    *create_button;
    Button    *delete_button;
    Button    *devices_button;
    Button    *exit_button;
    Button    *ok_button;
    Button    *popup_no_button;
    Button    *popup_yes_button;
    Button    *popup_here_button;
    Button    *popup_other_button;
    Button    *difficulty_buttons[DIFFICULTY_COUNT];
    HeroSave   chosen; // Waits for a difficulty
    Label     *difficulty_labels[LIST_SLOTS];
    ItemTable *items;
    Character *figures[LIST_SLOTS];
    HeroSave  *heroes;
    bool      *is_split; // For each of them, whether there is another copy to choose from
    int        hero_count;
    int        selected;
    int        first_row;
    Popup      popup;
    uint32_t   changes; // See HeroSave_GetChanges
    bool       mouse_was_down;
    bool       keys_were_down[KEY_MAX];
    uint64_t   time;
    uint64_t   last_click_time;
    int        last_clicked;
} SceneHeroList;

static Scene *following_scene = SCENE_REF(Game);

DEFINE_SCENE_CALLBACKS(HeroList);

void HeroList_SetNext(Scene *scene) { following_scene = scene; }

static Label *HeroList__CreateLabel(const char *font_path, label_align_t horizontal) {
    Label *label = Label_Create(font_path, PALETTE_UNITS);
    Label_SetAlignment(label, horizontal, LABEL_ALIGN_BEGIN);
    return label;
}

// Above the normal difficulty there is another line. Returns where the first one begins in the slot.
static int HeroList__GetTextTop(const HeroSave *hero) {
    const int lines = hero->difficulty == DIFFICULTY_NORMAL ? 3 : 4;
    return (SLOT_HEIGHT - (lines * LINE_HEIGHT)) / 2;
}

static int HeroList__GetBoxTop(const HeroSave *hero) {
    return HeroList__GetTextTop(hero) + ((hero->difficulty == DIFFICULTY_NORMAL ? 2 : 3) * LINE_HEIGHT) + BOX_OFFSET;
}

// Shows the hero with everything that is worn
static Character *HeroList__CreateFigure(const SceneHeroList *scene, const HeroSave *hero) {
    static Inventory inventory; // Large
    inventory = (Inventory){.count = 0};
    for (int i = 0; i < hero->item_count; i++) {
        const ItemKind *kind = ItemTable_Find(scene->items, hero->items[i].code);
        if (kind != NULL) {
            Inventory_Add(&inventory, kind, &hero->items[i]);
        }
    }
    const HeroLook look = HeroLook_Create(&inventory);
    return Character_CreateHero(hero->hero_class, &look, PALETTE_ACT_1);
}

static void HeroList__DestroyFigures(SceneHeroList *scene) {
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        if (scene->figures[slot] != NULL) {
            Character_Destroy(&scene->figures[slot]);
        }
    }
}

static void HeroList__UpdateFigures(SceneHeroList *scene) {
    HeroList__DestroyFigures(scene);
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        const int index = (scene->first_row * LIST_COLUMNS) + slot;
        if (index < scene->hero_count) {
            scene->figures[slot] = HeroList__CreateFigure(scene, &scene->heroes[index]);
        }
    }
}

// What the line with the box says
static void HeroList__UpdateShare(SceneHeroList *scene, int slot) {
    char        text[64] = "";
    const int   index    = (scene->first_row * LIST_COLUMNS) + slot;
    const char *player   = NULL;
    if (index < scene->hero_count) {
        const HeroSave *hero = &scene->heroes[index];
        player               = HeroSync_FindPlayer(hero->id);
        snprintf(text, sizeof(text), "%s", hero->shared ? "On all devices" : "Only here");
        if (player != NULL) {
            snprintf(text, sizeof(text), "Played on %.12s", player);
        } else if (hero->shared && scene->is_split[index]) {
            snprintf(text, sizeof(text), "Played on two devices");
        }
    }
    if (strcmp(text, scene->share_texts[slot]) != 0) {
        snprintf(scene->share_texts[slot], sizeof(scene->share_texts[slot]), "%s", text);
        Label_SetText(scene->share_labels[slot], text);
    }
}

static void HeroList__UpdateLabels(SceneHeroList *scene) {
    char      text[64];
    const int first = scene->first_row * LIST_COLUMNS;

    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        const int index = first + slot;
        if (index >= scene->hero_count) {
            Label_SetText(scene->name_labels[slot], "");
            Label_SetText(scene->class_labels[slot], "");
            Label_SetText(scene->difficulty_labels[slot], "");
            continue;
        }

        const HeroSave *hero = &scene->heroes[index];
        Label_SetText(scene->name_labels[slot], hero->name);
        Label_SetText(scene->difficulty_labels[slot],
                      hero->difficulty == DIFFICULTY_NORMAL ? "" : Difficulty_GetName(hero->difficulty));
        snprintf(text, sizeof(text), "Level %d %s", hero->level, HeroClass_GetName(hero->hero_class));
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
    const int before   = scene->first_row;
    scene->first_row   = row < 0 ? 0 : (row > last_row ? last_row : row);
    HeroList__UpdateLabels(scene);
    if (scene->first_row != before) {
        HeroList__UpdateFigures(scene);
    }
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
    char   name[HERO_NAME_MAX_LENGTH + 1] = "";
    if (scene->selected != NO_HERO && scene->selected < scene->hero_count) {
        snprintf(name, sizeof(name), "%s", scene->heroes[scene->selected].name);
    }
    free(scene->heroes);
    free(scene->is_split);
    scene->changes    = HeroSave_GetChanges();
    scene->heroes     = HeroSave_List(&count);
    scene->hero_count = (int)count;
    scene->is_split   = calloc(count + 1, sizeof(bool));
    FAIL_IF_NULL(scene->is_split);
    for (int i = 0; i < scene->hero_count; i++) {
        HeroSave other;
        scene->is_split[i] = HeroVault_GetOther(scene->heroes[i].id, &other);
        scene->selected    = strcmp(scene->heroes[i].name, name) == 0 ? i : scene->selected;
    }
    if (scene->selected >= scene->hero_count) {
        scene->selected = scene->hero_count - 1; // NO_HERO if the list is empty
    } else if (scene->selected == NO_HERO && scene->hero_count > 0) {
        scene->selected = 0; // The first one has arrived
    }

    Button_SetEnabled(scene->ok_button, scene->hero_count > 0);
    Button_SetEnabled(scene->delete_button, scene->hero_count > 0);
    HeroList__ScrollTo(scene, scene->first_row);
    HeroList__UpdateFigures(scene);
}

static void HeroList__DeleteSelected(SceneHeroList *scene) {
    const HeroSave *hero = &scene->heroes[scene->selected];
    if (HeroVault_Delete(hero->name)) {
        LOG_INFO("Hero deleted: %s", hero->name);
        Label_SetText(scene->status_label, "");
    } else {
        LOG_ERROR("Could not delete hero '%s'", hero->name);
        Label_SetText(scene->status_label, "Could not delete the character");
    }
    HeroList__Reload(scene);
}

static void HeroList__Begin(const HeroSave *hero) {
    LOG_INFO("Hero chosen: %s, %s", hero->name, Difficulty_GetName(hero->difficulty));
    Game_SetHero(hero);
    Scene_Set(following_scene);
}

// Begins with what is stored now, because another device may have sent a newer one
static void HeroList__Play(SceneHeroList *scene) {
    if (scene->selected == NO_HERO) {
        return;
    }
    HeroSave    hero;
    HeroSave    other;
    char        text[96];
    const char *player = HeroSync_FindPlayer(scene->heroes[scene->selected].id);
    if (player != NULL) {
        snprintf(text, sizeof(text), "Somebody plays this character on %.31s", player);
        Label_SetText(scene->status_label, text);
        return;
    }
    if (!HeroSave_Load(scene->heroes[scene->selected].name, &hero)) {
        HeroList__Reload(scene);
        return;
    }
    if (HeroVault_GetOther(hero.id, &other)) {
        const HeroSave *copies[] = {&hero, &other};
        Label_SetText(scene->popup_labels[0], "Two copies. Go on with:");
        for (int i = 0; i < 2; i++) {
            char         date[32] = "";
            const time_t modified = (time_t)copies[i]->modified;
            strftime(date, sizeof(date), "%d.%m. %H:%M", localtime(&modified));
            snprintf(text, sizeof(text), "%s: level %d, %s", i == 0 ? "This one" : "The other", copies[i]->level, date);
            Label_SetText(scene->popup_labels[1 + i], text);
        }
        scene->popup = POPUP_CHOOSE;
        return;
    }
    if (HeroSave_IsOpen(&hero, DIFFICULTY_NIGHTMARE)) {
        scene->chosen = hero;
        scene->popup  = POPUP_DIFFICULTY;
        for (int i = 0; i < DIFFICULTY_COUNT; i++) {
            Button_SetEnabled(scene->difficulty_buttons[i], HeroSave_IsOpen(&hero, (Difficulty)i));
        }
        return;
    }
    HeroList__Begin(&hero);
}

static void HeroList__ToggleShare(SceneHeroList *scene, int index) {
    const bool shared = !scene->heroes[index].shared;
    if (!HeroSync_Share(scene->heroes[index].name, shared)) {
        Label_SetText(scene->status_label, "Could not change the character");
    } else if (shared && !HeroSync_IsPaired()) {
        Label_SetText(scene->status_label, "Connect your other devices, too");
    }
    HeroList__Reload(scene);
}

void *HeroList_Create(void) {
    HeroSync_EndGame();
    SceneHeroList *result = malloc(sizeof(SceneHeroList));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(SceneHeroList));
    memset(result->keys_were_down, true, sizeof(result->keys_were_down));
    result->last_clicked = NO_HERO;

    AudioManager_PlayMusic(MUSIC_TITLE, true); // Keeps playing unless we return from the game

    result->empty_sprite      = Sprite_Create(NETWORK_SCREEN, PALETTE_SKY);
    result->background_sprite = Sprite_Create(CHARACTER_SELECT_SCREEN, PALETTE_SKY);
    result->selection_sprite  = Sprite_Create(CHARACTER_SELECT_BOX, PALETTE_SKY);
    result->popup_sprite      = Sprite_Create(POPUP_OK_CANCEL, PALETTE_FECHAR);
    result->box_sprite        = Sprite_Create(CHECK_BOX, PALETTE_FECHAR);
    Sprite_SetBlendMode(result->selection_sprite, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(result->popup_sprite, SDL_BLENDMODE_BLEND);

    result->heading_label  = HeroList__CreateLabel(FONTS_FONT42, LABEL_ALIGN_CENTER);
    result->position_label = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_CENTER);
    result->status_label   = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_CENTER);
    for (int i = 0; i < 3; i++) {
        result->popup_labels[i] = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_CENTER);
    }
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        result->name_labels[slot]       = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_BEGIN);
        result->class_labels[slot]      = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_BEGIN);
        result->difficulty_labels[slot] = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_BEGIN);
        Label_SetColor(result->difficulty_labels[slot], 0xC0, 0x40, 0x30, 0xFF);
        result->share_labels[slot] = HeroList__CreateLabel(FONTS_FONT16, LABEL_ALIGN_BEGIN);
        Label_SetColor(result->name_labels[slot], 0xD8, 0xC4, 0x80, 0xFF);
    }

    result->create_button      = Button_Create(BUTTON_STYLE_TALL, "CREATE NEW\nCHARACTER", 33 + FRAME_SHIFT, 468);
    result->delete_button      = Button_Create(BUTTON_STYLE_TALL, "DELETE\nCHARACTER", 433 + FRAME_SHIFT, 468);
    result->devices_button     = Button_Create(BUTTON_STYLE_TALL, "MY\nDEVICES", 233 + FRAME_SHIFT, 468);
    result->exit_button        = Button_Create(BUTTON_STYLE_MEDIUM, "EXIT", 33 + FRAME_SHIFT, 537);
    result->ok_button          = Button_Create(BUTTON_STYLE_MEDIUM, "OK", 473 + FRAME_SHIFT, 537);
    result->popup_no_button    = Button_Create(BUTTON_STYLE_SMALL, "NO", 282, 308);
    result->popup_yes_button   = Button_Create(BUTTON_STYLE_SMALL, "YES", 422, 308);
    result->popup_here_button  = Button_Create(BUTTON_STYLE_SMALL, "THIS", 282, 308);
    result->popup_other_button = Button_Create(BUTTON_STYLE_SMALL, "OTHER", 422, 308);
    for (int i = 0; i < DIFFICULTY_COUNT; i++) {
        static const char *const names[DIFFICULTY_COUNT] = {"NORMAL", "NIGHTMARE", "HELL"};
        result->difficulty_buttons[i] =
            Button_Create(BUTTON_STYLE_TALL, names[i], DIFFICULTY_X, DIFFICULTY_Y + (i * DIFFICULTY_PITCH));
    }

    result->items = ItemTable_Create();
    HeroList__Reload(result);
    return result;
}

void HeroList_Render(void *scene_ref) {
    const SceneHeroList *scene = (SceneHeroList *)scene_ref;

    const SDL_Rect frame = {FRAME_X + FRAME_SHIFT, FRAME_Y, FRAME_WIDTH, FRAME_HEIGHT};
    Sprite_DrawMulti(scene->empty_sprite, 0, 0, 0, 4, 3);
    Draw_SetClip(&frame);
    Sprite_DrawMulti(scene->background_sprite, 0, FRAME_SHIFT, 0, 4, 3);
    Draw_SetClip(NULL);
    Label_Draw(scene->heading_label, CENTER_X, 23);

    const int selected_slot = scene->selected - (scene->first_row * LIST_COLUMNS);
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        const int x = LIST_X + ((slot % LIST_COLUMNS) * SLOT_WIDTH);
        const int y = LIST_Y + ((slot / LIST_COLUMNS) * SLOT_HEIGHT);
        if (scene->selected != NO_HERO && slot == selected_slot) {
            Sprite_DrawMulti(scene->selection_sprite, 0, x, y, 2, 1);
        }
        const int index = (scene->first_row * LIST_COLUMNS) + slot;
        if (index >= scene->hero_count) {
            continue;
        }
        const HeroSave *hero = &scene->heroes[index];
        const int       top  = y + HeroList__GetTextTop(hero);
        const int       box  = y + HeroList__GetBoxTop(hero);
        if (scene->figures[slot] != NULL) {
            Character_Draw(scene->figures[slot], x + FIGURE_X, y + FIGURE_Y);
        }
        Label_Draw(scene->name_labels[slot], x + TEXT_X, top);
        Label_Draw(scene->class_labels[slot], x + TEXT_X, top + LINE_HEIGHT);
        Label_Draw(scene->difficulty_labels[slot], x + TEXT_X, top + (2 * LINE_HEIGHT));
        Label_Draw(scene->share_labels[slot], x + BOX_X + BOX_SIZE + 6, box - 1);
        Sprite_Draw(scene->box_sprite, hero->shared ? 1 : 0, x + BOX_X,
                    box + BOX_SIZE); // Images stand on their position
    }

    Label_Draw(scene->position_label, CENTER_X, 455);
    Label_Draw(scene->status_label, CENTER_X, 578);
    Button_Draw(scene->create_button);
    Button_Draw(scene->delete_button);
    Button_Draw(scene->devices_button);
    Button_Draw(scene->exit_button);
    Button_Draw(scene->ok_button);

    if (scene->popup != POPUP_NONE) {
        Sprite_DrawMulti(scene->popup_sprite, 0, 268, 175, 2, 1);
        for (int i = 0; scene->popup == POPUP_DIFFICULTY && i < DIFFICULTY_COUNT; i++) {
            Button_Draw(scene->difficulty_buttons[i]);
        }
    }
    if (scene->popup == POPUP_DELETE || scene->popup == POPUP_CHOOSE) {
        for (int i = 0; i < 3; i++) {
            Label_Draw(scene->popup_labels[i], CENTER_X, 205 + (i * 20) + (i == 2 ? 10 : 0));
        }
        Button_Draw(scene->popup == POPUP_DELETE ? scene->popup_no_button : scene->popup_here_button);
        Button_Draw(scene->popup == POPUP_DELETE ? scene->popup_yes_button : scene->popup_other_button);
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

// Returns the index of the hero whose box is there
static int HeroList__FindBox(const SceneHeroList *scene, int x, int y) {
    const int index  = HeroList__HitTest(scene, x, y);
    const int slot_x = (x - LIST_X) % SLOT_WIDTH;
    const int slot_y = (y - LIST_Y) % SLOT_HEIGHT;
    // The text belongs to it, and a finger needs some room
    if (index == NO_HERO || slot_x < BOX_X - 8 || slot_y < HeroList__GetBoxTop(&scene->heroes[index]) - 4) {
        return NO_HERO;
    }
    return index;
}

static void HeroList__UpdatePopup(SceneHeroList *scene, bool escape) {
    bool confirmed = false;
    bool cancelled = escape;
    if (scene->popup == POPUP_DIFFICULTY) {
        for (int i = 0; i < DIFFICULTY_COUNT; i++) {
            if (Button_Update(scene->difficulty_buttons[i]) && HeroSave_IsOpen(&scene->chosen, (Difficulty)i)) {
                HeroSave_SetDifficulty(&scene->chosen, (Difficulty)i);
                HeroList__Begin(&scene->chosen);
                return;
            }
        }
        scene->popup = escape ? POPUP_NONE : POPUP_DIFFICULTY;
        return;
    }
    if (scene->popup == POPUP_DELETE) {
        confirmed  = Button_Update(scene->popup_yes_button);
        cancelled |= Button_Update(scene->popup_no_button);
        if (confirmed) {
            HeroList__DeleteSelected(scene);
        }
    } else {
        const bool other = Button_Update(scene->popup_other_button);
        confirmed        = Button_Update(scene->popup_here_button) || other;
        if (confirmed) {
            const bool chosen = HeroVault_Choose(scene->heroes[scene->selected].name, other);
            HeroList__Reload(scene);
            Label_SetText(scene->status_label, chosen ? "" : "Could not change the character");
        }
    }
    scene->popup = confirmed || cancelled ? POPUP_NONE : scene->popup;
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

    // Another device has sent something
    if (scene->changes != HeroSave_GetChanges()) {
        scene->popup = POPUP_NONE;
        HeroList__Reload(scene);
    }
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        if (scene->figures[slot] != NULL) {
            Character_Update(scene->figures[slot], delta);
        }
        HeroList__UpdateShare(scene, slot);
    }
    if (scene->popup != POPUP_NONE) {
        HeroList__UpdatePopup(scene, hit[KEY_ESCAPE]);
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

        const int box = pressed ? HeroList__FindBox(scene, mouse_x, mouse_y) : NO_HERO;
        if (box != NO_HERO) {
            HeroList__Select(scene, box);
            HeroList__ToggleShare(scene, box);
            scene->last_clicked = NO_HERO;
            return;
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
        HeroList__Play(scene);
        return;
    }

    const bool delete_clicked = Button_Update(scene->delete_button);
    if (scene->selected != NO_HERO && (delete_clicked || hit[KEY_DELETE])) {
        const bool shared = scene->heroes[scene->selected].shared;
        Label_SetText(scene->popup_labels[0], "Are you sure that you want to");
        Label_SetText(scene->popup_labels[1], shared ? "delete it on all devices?" : "delete this character?");
        Label_SetText(scene->popup_labels[2], scene->heroes[scene->selected].name);
        scene->popup        = POPUP_DELETE;
        scene->last_clicked = NO_HERO;
        return;
    }

    const bool create_clicked = Button_Update(scene->create_button);
    const bool exit_clicked   = Button_Update(scene->exit_button);
    if (create_clicked) {
        Scene_Set(SCENE_REF(SelectHero));
    } else if (Button_Update(scene->devices_button)) {
        Scene_Set(SCENE_REF(Devices));
    } else if (exit_clicked || hit[KEY_ESCAPE]) {
        Scene_Set(SCENE_REF(MainMenu));
    }
}

void HeroList_Free(void **scene_ref) {
    SceneHeroList *scene = *((SceneHeroList **)scene_ref);

    Button_Destroy(&scene->create_button);
    Button_Destroy(&scene->delete_button);
    Button_Destroy(&scene->devices_button);
    Button_Destroy(&scene->exit_button);
    Button_Destroy(&scene->ok_button);
    Button_Destroy(&scene->popup_no_button);
    Button_Destroy(&scene->popup_yes_button);
    Button_Destroy(&scene->popup_here_button);
    Button_Destroy(&scene->popup_other_button);
    for (int i = 0; i < DIFFICULTY_COUNT; i++) {
        Button_Destroy(&scene->difficulty_buttons[i]);
    }
    Label_Destroy(&scene->heading_label);
    Label_Destroy(&scene->position_label);
    Label_Destroy(&scene->status_label);
    for (int i = 0; i < 3; i++) {
        Label_Destroy(&scene->popup_labels[i]);
    }
    for (int slot = 0; slot < LIST_SLOTS; slot++) {
        Label_Destroy(&scene->name_labels[slot]);
        Label_Destroy(&scene->class_labels[slot]);
        Label_Destroy(&scene->difficulty_labels[slot]);
        Label_Destroy(&scene->share_labels[slot]);
    }
    Sprite_Destroy(&scene->popup_sprite);
    Sprite_Destroy(&scene->box_sprite);
    Sprite_Destroy(&scene->selection_sprite);
    Sprite_Destroy(&scene->background_sprite);
    Sprite_Destroy(&scene->empty_sprite);
    free(scene->heroes);
    free(scene->is_split);
    HeroList__DestroyFigures(scene);
    ItemTable_Destroy(&scene->items);

    free(*scene_ref);
    *scene_ref = NULL;
}
