#include "SceneMainMenu.h"
#include "../common/Globals.h"
#include "../common/HeroSave.h"
#include "../common/HeroSync.h"
#include "../common/Logging.h"
#include "../common/Updater.h"
#include "../drawing/Button.h"
#include "../drawing/Cursor.h"
#include "../managers/AudioManager.h"
#include "SceneGame.h"
#include "SceneHeroList.h"
#include "SceneMultiplayer.h"
#include "SceneSelectHero.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct SceneMainMenu {
    Sprite *background_sprite;
    Sprite *d2logo_black_left_sprite;
    Sprite *d2logo_black_right_sprite;
    Sprite *d2logo_fire_left_sprite;
    Sprite *d2logo_fire_right_sprite;
    Label  *copyright_label;
    Label  *build_label;
    Button *single_player_button;
    Button *multiplayer_button;
    Button *exit_button;
    Button *update_button; // NULL until there is something new
    Label  *update_label;
} SceneMainMenu;

#ifndef ABYSS_VERSION_TEXT
#define ABYSS_VERSION_TEXT "local build"
#endif // ABYSS_VERSION_TEXT

DEFINE_SCENE_CALLBACKS(MainMenu);

void *MainMenu_Create(void) {
    HeroSync_EndGame();
    Cursor_SetVisible(true);

    AudioManager_PlayMusic(MUSIC_TITLE, true);

    SceneMainMenu *result = malloc(sizeof(SceneMainMenu));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(SceneMainMenu));

    result->background_sprite         = Sprite_Create(GAME_SELECT_SCREEN, PALETTE_SKY);
    result->d2logo_black_left_sprite  = Sprite_Create(D2LOGO_BLACK_LEFT, PALETTE_UNITS);
    result->d2logo_black_right_sprite = Sprite_Create(D2LOGO_BLACK_RIGHT, PALETTE_UNITS);
    result->d2logo_fire_left_sprite   = Sprite_Create(D2LOGO_FIRE_LEFT, PALETTE_UNITS);
    result->d2logo_fire_right_sprite  = Sprite_Create(D2LOGO_FIRE_RIGHT, PALETTE_UNITS);

    Sprite_SetBlendMode(result->d2logo_black_left_sprite, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(result->d2logo_black_right_sprite, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(result->d2logo_fire_left_sprite, SDL_BLENDMODE_ADD);
    Sprite_SetBlendMode(result->d2logo_fire_right_sprite, SDL_BLENDMODE_ADD);

    result->copyright_label = Label_Create(FONTS_FONTFORMAL10, PALETTE_SKY);
    Label_SetText(
        result->copyright_label,
        "Abyss Engine is neither developed by, nor endorsed by Blizzard/Activision or its parent company Microsoft.");
    Label_SetColor(result->copyright_label, 0xFF, 0xFF, 0x8C, 0xFF);
    Label_SetAlignment(result->copyright_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);

    result->build_label = Label_Create(FONTS_FONT8, PALETTE_STATIC);
    Label_SetText(result->build_label, ABYSS_VERSION_TEXT);
    Label_SetColor(result->build_label, 0xFF, 0xFF, 0xFF, 0xFF);
    Label_SetAlignment(result->build_label, LABEL_ALIGN_END, LABEL_ALIGN_BEGIN);

    result->single_player_button = Button_Create(BUTTON_STYLE_WIDE, "SINGLE PLAYER", 264, 290);
    result->multiplayer_button   = Button_Create(BUTTON_STYLE_WIDE, "MULTIPLAYER", 264, 330);
    result->exit_button          = Button_Create(BUTTON_STYLE_WIDE, "EXIT DIABLO II", 264, 500);

    result->update_label = Label_Create(FONTS_FONTFORMAL10, PALETTE_SKY);
    Label_SetColor(result->update_label, 0xFF, 0xFF, 0x8C, 0xFF);
    Label_SetAlignment(result->update_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);
    return result;
}

static void MainMenu__UpdateUpdater(SceneMainMenu *mainmenu) {
    const UpdaterState state = Updater_GetState();
    if (state == UPDATER_STATE_NONE) {
        return;
    }
    if (mainmenu->update_button == NULL) {
        char text[32];
        snprintf(text, sizeof(text), "UPDATE TO BUILD %d", Updater_GetBuild());
        mainmenu->update_button = Button_Create(BUTTON_STYLE_WIDE, text, 264, 390);
    }
    // Nobody is in a game when the new build starts
    Button_SetEnabled(mainmenu->single_player_button, state != UPDATER_STATE_INSTALLING);
    Button_SetEnabled(mainmenu->multiplayer_button, state != UPDATER_STATE_INSTALLING);
    Button_SetEnabled(mainmenu->update_button, state != UPDATER_STATE_INSTALLING);
    Label_SetText(mainmenu->update_label, state == UPDATER_STATE_INSTALLING
                                              ? "Downloading. The game will start again..."
                                          : state == UPDATER_STATE_FAILED ? Updater_GetError()
                                                                          : "");
    if (Button_Update(mainmenu->update_button)) {
        Updater_Install();
    }
    if (state == UPDATER_STATE_READY) {
        running = false;
    }
}

void MainMenu_Render(void *scene_ref) {
    const SceneMainMenu *mainmenu = (SceneMainMenu *)scene_ref;

    Sprite_DrawMulti(mainmenu->background_sprite, 0, 0, 0, 4, 3);
    Sprite_DrawAnimated(mainmenu->d2logo_black_left_sprite, 400, 120);
    Sprite_DrawAnimated(mainmenu->d2logo_black_right_sprite, 400, 120);
    Sprite_DrawAnimated(mainmenu->d2logo_fire_left_sprite, 400, 120);
    Sprite_DrawAnimated(mainmenu->d2logo_fire_right_sprite, 400, 120);

    Label_Draw(mainmenu->copyright_label, 400, 590);
    Label_Draw(mainmenu->build_label, 797, 1);

    Button_Draw(mainmenu->single_player_button);
    Button_Draw(mainmenu->multiplayer_button);
    Button_Draw(mainmenu->exit_button);
    if (mainmenu->update_button != NULL) {
        Button_Draw(mainmenu->update_button);
        Label_Draw(mainmenu->update_label, 400, 440);
    }
}

void MainMenu_Update(void *scene_ref, uint64_t delta) {
    SceneMainMenu *mainmenu = (SceneMainMenu *)scene_ref;
    (void)(delta);
    MainMenu__UpdateUpdater(mainmenu);

    const bool alone = Button_Update(mainmenu->single_player_button);
    if (alone || Button_Update(mainmenu->multiplayer_button)) {
        HeroList_SetNext(alone ? SCENE_REF(Game) : SCENE_REF(Multiplayer));
        // Without any heroes there is nothing to choose from, so go straight to creating one
        size_t hero_count;
        free(HeroSave_List(&hero_count));
        Scene_Set(hero_count > 0 ? SCENE_REF(HeroList) : SCENE_REF(SelectHero));
    }

    if (Button_Update(mainmenu->exit_button)) {
        running = false;
    }
}

void MainMenu_Free(void **scene_ref) {
    SceneMainMenu *mainmenu = *((SceneMainMenu **)scene_ref);

    Button_Destroy(&mainmenu->single_player_button);
    Button_Destroy(&mainmenu->multiplayer_button);
    Button_Destroy(&mainmenu->exit_button);
    if (mainmenu->update_button != NULL) {
        Button_Destroy(&mainmenu->update_button);
    }
    Label_Destroy(&mainmenu->update_label);
    Label_Destroy(&mainmenu->build_label);
    Label_Destroy(&mainmenu->copyright_label);
    Sprite_Destroy(&mainmenu->d2logo_black_left_sprite);
    Sprite_Destroy(&mainmenu->d2logo_black_right_sprite);
    Sprite_Destroy(&mainmenu->d2logo_fire_left_sprite);
    Sprite_Destroy(&mainmenu->d2logo_fire_right_sprite);
    Sprite_Destroy(&mainmenu->background_sprite);

    free(*scene_ref);
    *scene_ref = NULL;
}
