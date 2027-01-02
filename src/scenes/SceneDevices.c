#include "SceneDevices.h"
#include "../common/HeroSync.h"
#include "../common/HeroVault.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../drawing/Button.h"
#include "../drawing/Draw.h"
#include "../drawing/Label.h"
#include "../drawing/Sprite.h"
#include "../drawing/TextBox.h"
#include "../managers/InputManager.h"
#include "SceneHeroList.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CENTER_X      400
#define CODE_Y        93
#define ENTER_Y       172
#define DEVICES_Y     265
#define DEVICE_ROWS   4
#define ROW_HEIGHT    18
#define DELETED_Y     360
#define DELETED_ROWS  2
#define BUTTON_HEIGHT 37

typedef struct SceneDevices {
    Sprite  *background;
    Label   *title;
    Label   *code_title;
    Label   *code;
    Label   *enter_title;
    Label   *news;
    Label   *devices_title;
    Label   *devices[DEVICE_ROWS];
    Label   *deleted_title;
    TextBox *text_box;
    Button  *connect_button;
    Button  *back_button;
    Button  *lonely_back_button; // In the middle, as long as there is no other one beside it
    Button  *forget_button;
    Button  *restore_buttons[DELETED_ROWS];
    uint64_t deleted_ids[DELETED_ROWS];
    int      deleted_count;
    size_t   deleted_first; // Of all that can come back, the first one with a button
    Button  *more_button;
    bool     has_more;
    uint32_t changes; // See HeroSave_GetChanges
    bool     escape_was_down;
    bool     enter_was_down;
    char     texts[DEVICE_ROWS + 3][96]; // Of the labels that change, to make them only when they do
} SceneDevices;

DEFINE_SCENE_CALLBACKS(Devices);

static bool Devices__FilterCode(const char *text, char ch) {
    (void)text;
    return ch >= '0' && ch <= '9';
}

static Label *Devices__CreateLabel(const char *font, const char *text) {
    Label *result = Label_Create(font, PALETTE_UNITS);
    Label_SetAlignment(result, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetText(result, text);
    return result;
}

static void Devices__SetText(SceneDevices *scene, int index, Label *label, const char *text) {
    if (strcmp(scene->texts[index], text) != 0) {
        snprintf(scene->texts[index], sizeof(scene->texts[index]), "%s", text);
        Label_SetText(label, text);
    }
}

static void Devices__DestroyRestoreButtons(SceneDevices *scene) {
    for (int i = 0; i < scene->deleted_count; i++) {
        Button_Destroy(&scene->restore_buttons[i]);
    }
    scene->deleted_count = 0;
}

static void Devices__ListDeleted(SceneDevices *scene) {
    size_t    count;
    HeroSave *list = HeroVault_ListDeleted(&count);
    Devices__DestroyRestoreButtons(scene);
    size_t possible = 0;
    for (size_t i = 0; i < count; i++) {
        if (!HeroSave_Exists(list[i].name)) { // Otherwise somebody else has the name now
            list[possible++] = list[i];
        }
    }
    scene->has_more      = possible > DELETED_ROWS;
    scene->deleted_first = scene->deleted_first < possible ? scene->deleted_first : 0;
    for (size_t i = scene->deleted_first; i < possible && scene->deleted_count < DELETED_ROWS; i++) {
        char text[64];
        snprintf(text, sizeof(text), "%s, LEVEL %d", list[i].name, list[i].level);
        scene->deleted_ids[scene->deleted_count] = list[i].id;
        scene->restore_buttons[scene->deleted_count] =
            Button_Create(BUTTON_STYLE_WIDE, text, 264, DELETED_Y + 18 + (scene->deleted_count * BUTTON_HEIGHT));
        scene->deleted_count++;
    }
    free(list);
    Label_SetText(scene->deleted_title, scene->deleted_count > 0 ? "Bring back a deleted character" : "");
    scene->changes = HeroSave_GetChanges();
}

void *Devices_Create(void) {
    SceneDevices *result = calloc(1, sizeof(SceneDevices));
    FAIL_IF_NULL(result);
    HeroSync_StartPairing();
    result->escape_was_down = true;
    result->enter_was_down  = true;
    result->background      = Sprite_Create(NETWORK_SCREEN, PALETTE_SKY);
    result->title           = Devices__CreateLabel(FONTS_FONT42, "MY DEVICES");
    result->code_title  = Devices__CreateLabel(FONTS_FONT16, "Open this page on both devices. The code of this one is");
    result->code        = Devices__CreateLabel(FONTS_FONT42, "");
    result->enter_title = Devices__CreateLabel(FONTS_FONT16, "Type it on the other one, or the code of that one here");
    result->news        = Devices__CreateLabel(FONTS_FONT16, "");
    result->devices_title = Devices__CreateLabel(FONTS_FONT16, "");
    result->deleted_title = Devices__CreateLabel(FONTS_FONT16, "");
    for (int i = 0; i < DEVICE_ROWS; i++) {
        result->devices[i] = Devices__CreateLabel(FONTS_FONT16, "");
        Label_SetColor(result->devices[i], 0xD8, 0xC4, 0x80, 0xFF);
    }
    Label_SetColor(result->news, 0xFF, 0xC0, 0x60, 0xFF);
    result->connect_button     = Button_Create(BUTTON_STYLE_MEDIUM, "CONNECT", 426, ENTER_Y + 20);
    result->back_button        = Button_Create(BUTTON_STYLE_MEDIUM, "EXIT", 120, 537);
    result->more_button        = Button_Create(BUTTON_STYLE_SMALL, "MORE", 553, DELETED_Y + 18);
    result->lonely_back_button = Button_Create(BUTTON_STYLE_MEDIUM, "EXIT", 336, 537);
    result->forget_button      = Button_Create(BUTTON_STYLE_MEDIUM, "LEAVE", 552, 537);
    result->text_box           = TextBox_Create(246, ENTER_Y + 25, SYNC_CODE_LENGTH, Devices__FilterCode);
    Devices__ListDeleted(result);
    return result;
}

void Devices_Render(void *scene_ref) {
    const SceneDevices *scene = (SceneDevices *)scene_ref;
    Sprite_DrawMulti(scene->background, 0, 0, 0, 4, 3);
    Draw_Panel(&(SDL_Rect){120, 82, 560, 400});
    Label_Draw(scene->title, CENTER_X, 30);
    Label_Draw(scene->code_title, CENTER_X, CODE_Y);
    Label_Draw(scene->code, CENTER_X, CODE_Y + 22);
    Label_Draw(scene->enter_title, CENTER_X, ENTER_Y);
    TextBox_Draw(scene->text_box);
    Button_Draw(scene->connect_button);
    Label_Draw(scene->news, CENTER_X, ENTER_Y + 65);
    Label_Draw(scene->devices_title, CENTER_X, DEVICES_Y);
    for (int i = 0; i < DEVICE_ROWS; i++) {
        Label_Draw(scene->devices[i], CENTER_X, DEVICES_Y + ((i + 1) * ROW_HEIGHT));
    }
    Label_Draw(scene->deleted_title, CENTER_X, DELETED_Y);
    for (int i = 0; i < scene->deleted_count; i++) {
        Button_Draw(scene->restore_buttons[i]);
    }
    if (scene->has_more) {
        Button_Draw(scene->more_button);
    }
    Button_Draw(HeroSync_IsPaired() ? scene->back_button : scene->lonely_back_button);
    if (HeroSync_IsPaired()) {
        Button_Draw(scene->forget_button);
    }
}

static void Devices__UpdateTexts(SceneDevices *scene) {
    SyncDevice devices[SYNC_MAX_DEVICES];
    char       code[16];
    const int  count = HeroSync_GetDevices(devices);
    snprintf(code, sizeof(code), "%.3s %s", HeroSync_GetCode(),
             strlen(HeroSync_GetCode()) > 3 ? &HeroSync_GetCode()[3] : "");
    Devices__SetText(scene, 0, scene->code, code);
    Devices__SetText(scene, 1, scene->news,
                     HeroSync_MissesName() ? "Another character has the same name as one of this device"
                                           : HeroSync_GetNews());
    Devices__SetText(scene, 2, scene->devices_title,
                     count > 0 ? "Connected now"
                               : (HeroSync_IsPaired() ? "None of your other devices is here now" : ""));
    for (int i = 0; i < DEVICE_ROWS; i++) {
        char text[96] = "";
        if (i < count) {
            snprintf(text, sizeof(text), "%s: %s", devices[i].name,
                     devices[i].settled ? "has the same characters" : "not everything is there yet");
        }
        Devices__SetText(scene, 3 + i, scene->devices[i], text);
    }
}

void Devices_Update(void *scene_ref, uint64_t delta) {
    SceneDevices *scene       = (SceneDevices *)scene_ref;
    const bool    escape_down = InputManager_IsKeyPressed(SDL_SCANCODE_ESCAPE);
    const bool    enter_down  = InputManager_IsKeyPressed(SDL_SCANCODE_RETURN);
    const bool    escape_hit  = escape_down && !scene->escape_was_down;
    const bool    enter_hit   = enter_down && !scene->enter_was_down;
    scene->escape_was_down    = escape_down;
    scene->enter_was_down     = enter_down;
    TextBox_Update(scene->text_box, delta, true);
    if ((Button_Update(scene->connect_button) || enter_hit) &&
        strlen(TextBox_GetText(scene->text_box)) == SYNC_CODE_LENGTH) {
        HeroSync_EnterCode(TextBox_GetText(scene->text_box));
    }
    if (HeroSync_IsPaired() && Button_Update(scene->forget_button)) {
        HeroSync_Forget();
    }
    for (int i = 0; i < scene->deleted_count; i++) {
        if (Button_Update(scene->restore_buttons[i])) {
            HeroVault_Restore(scene->deleted_ids[i]);
        }
    }
    if (scene->has_more && Button_Update(scene->more_button)) {
        scene->deleted_first += DELETED_ROWS;
        Devices__ListDeleted(scene);
    }
    if (scene->changes != HeroSave_GetChanges()) {
        Devices__ListDeleted(scene);
    }
    Devices__UpdateTexts(scene);
    if (Button_Update(HeroSync_IsPaired() ? scene->back_button : scene->lonely_back_button) || escape_hit) {
        Scene_Set(SCENE_REF(HeroList));
    }
}

void Devices_Free(void **scene_ref) {
    SceneDevices *scene = *((SceneDevices **)scene_ref);
    HeroSync_StopPairing();
    Devices__DestroyRestoreButtons(scene);
    TextBox_Destroy(&scene->text_box);
    Button_Destroy(&scene->connect_button);
    Button_Destroy(&scene->back_button);
    Button_Destroy(&scene->lonely_back_button);
    Button_Destroy(&scene->forget_button);
    Button_Destroy(&scene->more_button);
    Label_Destroy(&scene->title);
    Label_Destroy(&scene->code_title);
    Label_Destroy(&scene->code);
    Label_Destroy(&scene->enter_title);
    Label_Destroy(&scene->news);
    Label_Destroy(&scene->devices_title);
    Label_Destroy(&scene->deleted_title);
    for (int i = 0; i < DEVICE_ROWS; i++) {
        Label_Destroy(&scene->devices[i]);
    }
    Sprite_Destroy(&scene->background);
    free(*scene_ref);
    *scene_ref = NULL;
}
